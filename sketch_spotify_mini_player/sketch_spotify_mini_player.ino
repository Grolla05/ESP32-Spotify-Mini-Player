/*
 * Spotify Mini-Player OLED (Now Playing) — ESP32 + OLED SSD1306 128x64
 * Autor: Felipe Grolla
 *
 * Mostra a música que está tocando na sua conta do Spotify (em qualquer
 * dispositivo): título com scroll, artistas, álbum, ícone play/pause e barra
 * de progresso suave (interpolada localmente entre os polls da API).
 *
 *   GPIO21 -> SDA da OLED          GPIO22 -> SCL da OLED
 *   3V3    -> VCC da OLED          GND    -> GND comum
 *
 * Fluxo de rede (tarefa FreeRTOS no core 0, para a animação não engasgar):
 *   1. POST accounts.spotify.com/api/token (refresh_token -> access_token, ~1 h)
 *   2. GET  api.spotify.com/v1/me/player/currently-playing a cada 3 s
 *      200 = tocando/pausado | 204 = nada tocando | 401 = token venceu
 *      429 = rate limit (espera o Retry-After) | outros = backoff exponencial
 *   3. Renova o token aos ~55 min.
 *
 * Lógica testável (C++ puro, sem Arduino.h, testada em tests/):
 *   spotify_parser.h -> filtro ArduinoJson + extração da faixa (stream de 10–20 KB)
 *   token.h          -> validade/renovação do access_token, Basic auth, corpo do POST
 *   agendador.h      -> intervalo de polling, 204, 429/Retry-After, backoff
 *   progresso.h      -> interpolação da barra entre polls
 *   scroll.h         -> letreiro horizontal de textos longos
 *   utf8_ascii.h     -> acentos -> ASCII (a fonte do GFX não tem acentos)
 *   formatacao.h     -> m:ss / h:mm:ss
 *
 * Credenciais: copie secrets_example.h para secrets.h e preencha.
 * O refresh_token é gerado uma vez no PC com tools/spotify_auth.py.
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

#include "secrets.h"
#include "certificados.h"
#include "spotify_parser.h"
#include "token.h"
#include "agendador.h"
#include "progresso.h"
#include "scroll.h"
#include "formatacao.h"

#define OLED_LARGURA   128
#define OLED_ALTURA     64
#define OLED_ENDERECO 0x3C

const uint8_t PIN_SDA = 21;
const uint8_t PIN_SCL = 22;

#define WIFI_RETRY_MS  10000UL
#define FRAME_MS          40UL   // ~25 fps para o scroll ficar suave
#define HTTP_TIMEOUT_MS 8000

const char* URL_TOKEN = "https://accounts.spotify.com/api/token";
const char* URL_TOCANDO =
    "https://api.spotify.com/v1/me/player/currently-playing?additional_types=episode";

Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);
Preferences prefs;

// ---------- estado compartilhado entre a tarefa de rede e o loop (UI) ----------
enum class Tela : uint8_t { CONECTANDO, AUTENTICANDO, TOKEN_INVALIDO, NADA_TOCANDO, FAIXA, ERRO };

struct Compartilhado {
  Tela tela = Tela::CONECTANDO;
  Faixa faixa;
  ProgressoInterpolado progresso;
  EstadoPoll poll = EstadoPoll::NORMAL;
  uint32_t esperaMs = 0;       // para mostrar "429: aguardando Xs"
  uint32_t trocouFaixaEm = 0;  // reinicia o scroll
  char erro[48] = {0};
};

Compartilhado estado;
SemaphoreHandle_t trava;

uint32_t ultimaTentativaWiFi = 0;
uint32_t ultimoFrame = 0;

// refresh_token em uso (o Spotify pode rotacionar; o novo fica salvo na flash)
char refreshToken[256] = SPOTIFY_REFRESH_TOKEN;

// ================================ REDE ================================

void garantirWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (ultimaTentativaWiFi != 0 && millis() - ultimaTentativaWiFi < WIFI_RETRY_MS) return;
  ultimaTentativaWiFi = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

// Carrega um refresh_token rotacionado salvo antes, desde que ele tenha vindo
// do MESMO token do secrets.h (se você gerou outro no PC, o do secrets.h vence).
void carregarRefreshToken() {
  prefs.begin("spotify", true);
  String origem = prefs.getString("origem", "");
  String salvo = prefs.getString("refresh", "");
  prefs.end();
  if (salvo.length() > 0 && salvo.length() < sizeof(refreshToken) &&
      origem == SPOTIFY_REFRESH_TOKEN) {
    strncpy(refreshToken, salvo.c_str(), sizeof(refreshToken) - 1);
    Serial.println(F("[token] usando refresh_token rotacionado salvo na flash"));
  }
}

void salvarRefreshToken(const char* novo) {
  strncpy(refreshToken, novo, sizeof(refreshToken) - 1);
  prefs.begin("spotify", false);
  prefs.putString("origem", SPOTIFY_REFRESH_TOKEN);
  prefs.putString("refresh", novo);
  prefs.end();
  Serial.println(F("[token] refresh_token rotacionado e salvo"));
}

void renovarToken(WiFiClientSecure& cliente, GerenciadorToken& token) {
  static char basic[200];
  static char corpo[400];
  montarCabecalhoBasic(SPOTIFY_CLIENT_ID, SPOTIFY_CLIENT_SECRET, basic, sizeof(basic));
  montarCorpoRefresh(refreshToken, corpo, sizeof(corpo));

  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.setReuse(false);
  if (!http.begin(cliente, URL_TOKEN)) {
    token.registrarFalha(millis());
    return;
  }
  http.addHeader("Authorization", basic);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  int codigo = http.POST(reinterpret_cast<uint8_t*>(corpo), strlen(corpo));

  if (codigo <= 0) {
    Serial.printf("[token] erro de rede: %s\n", http.errorToString(codigo).c_str());
    token.registrarFalha(millis());
  } else {
    String resposta = http.getString();   // resposta pequena (~400 B)
    char novoRefresh[256];
    ResultadoToken r = token.aplicarResposta(codigo, resposta.c_str(), resposta.length(),
                                             millis(), novoRefresh, sizeof(novoRefresh));
    if (r == ResultadoToken::OK) {
      Serial.println(F("[token] access_token renovado"));
      if (novoRefresh[0] != '\0' && strcmp(novoRefresh, refreshToken) != 0) {
        salvarRefreshToken(novoRefresh);
      }
    } else {
      Serial.printf("[token] falhou (HTTP %d): %s\n", codigo, token.ultimoErro());
    }
  }
  http.end();
}

void consultarTocando(WiFiClientSecure& cliente, GerenciadorToken& token,
                      AgendadorPolling& agendador) {
  static char bearer[560];
  snprintf(bearer, sizeof(bearer), "Bearer %s", token.accessToken());

  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.useHTTP10(true);   // sem chunked: o getStream() entrega o JSON puro ao ArduinoJson
  http.setReuse(false);
  if (!http.begin(cliente, URL_TOCANDO)) {
    agendador.registrar(-1, -1, millis());
    return;
  }
  const char* cabecalhos[] = {"Retry-After"};
  http.collectHeaders(cabecalhos, 1);
  http.addHeader("Authorization", bearer);
  int codigo = http.GET();
  int32_t retryAfter = interpretarRetryAfter(http.header("Retry-After").c_str());

  Faixa faixa;
  ResultadoParse parse = ResultadoParse::JSON_INVALIDO;
  if (codigo == 200) parse = spotifyParseStream(http.getStream(), faixa);
  http.end();

  uint32_t agora = millis();
  if (codigo == 200 && parse == ResultadoParse::JSON_INVALIDO) {
    Serial.println(F("[api] JSON invalido/truncado; tenta no proximo poll"));
  }
  agendador.registrar(codigo, retryAfter, agora);
  if (codigo == 401) token.invalidar();
  if (codigo == 429) Serial.printf("[api] 429 rate limit, Retry-After=%ld s\n", (long)retryAfter);
  if (codigo < 0) Serial.printf("[api] erro de rede: %s\n", HTTPClient::errorToString(codigo).c_str());

  xSemaphoreTake(trava, portMAX_DELAY);
  estado.poll = agendador.estado();
  estado.esperaMs = agendador.esperaRestanteMs(agora);
  if (codigo == 200 && parse != ResultadoParse::JSON_INVALIDO) {
    if (strcmp(faixa.id, estado.faixa.id) != 0 || strcmp(faixa.titulo, estado.faixa.titulo) != 0) {
      estado.trocouFaixaEm = agora;
    }
    estado.faixa = faixa;
    estado.progresso.sincronizar(faixa.progressoMs, faixa.duracaoMs, faixa.tocando, agora);
    estado.tela = Tela::FAIXA;
  } else if (codigo == 204) {
    estado.progresso.limpar();
    estado.faixa = Faixa();
    estado.tela = Tela::NADA_TOCANDO;
  } else if (codigo != 200 && codigo != 401 && codigo != 429 && estado.tela != Tela::FAIXA) {
    snprintf(estado.erro, sizeof(estado.erro), "HTTP %d", codigo);
    estado.tela = Tela::ERRO;
  }
  // 429 / erro com faixa na tela: mantém a última faixa (a barra segue interpolando).
  xSemaphoreGive(trava);
}

void definirTela(Tela t, const char* erro = nullptr) {
  xSemaphoreTake(trava, portMAX_DELAY);
  estado.tela = t;
  if (erro) strncpy(estado.erro, erro, sizeof(estado.erro) - 1);
  xSemaphoreGive(trava);
}

// Tarefa de rede: o TLS + 10–20 KB de JSON leva centenas de ms; fora do loop()
// a animação do scroll e da barra continua lisa.
void tarefaRede(void*) {
  // Um cliente TLS por host: assim uma conexão aberta com accounts.spotify.com
  // nunca é reaproveitada por engano para api.spotify.com.
  static WiFiClientSecure clienteContas;
  static WiFiClientSecure clienteApi;
  clienteContas.setCACert(SPOTIFY_ROOT_CA);
  clienteApi.setCACert(SPOTIFY_ROOT_CA);
  GerenciadorToken token;
  AgendadorPolling agendador;

  for (;;) {
    uint32_t agora = millis();
    if (WiFi.status() != WL_CONNECTED) {
      definirTela(Tela::CONECTANDO);
    } else if (token.erroPermanente()) {
      definirTela(Tela::TOKEN_INVALIDO, token.ultimoErro());
    } else if (token.precisaRenovar(agora)) {
      if (!token.valido(agora)) definirTela(Tela::AUTENTICANDO);
      renovarToken(clienteContas, token);
    } else if (token.valido(agora) && agendador.devePollar(agora)) {
      consultarTocando(clienteApi, token, agendador);
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// ================================ DESENHO ================================

// Texto de uma linha com letreiro. Fonte padrão: 6 px por caractere * tamanho.
void textoRolando(const char* texto, int16_t y, uint8_t tamanho, uint32_t msDesdeInicio) {
  static const ConfigScroll cfg{};
  uint32_t largura = strlen(texto) * 6u * tamanho;
  display.setTextSize(tamanho);
  if (!scrollNecessario(largura, OLED_LARGURA)) {
    display.setCursor(0, y);
    display.print(texto);
    return;
  }
  int32_t desl = scrollDeslocamento(largura, OLED_LARGURA, msDesdeInicio, cfg);
  int32_t periodo = scrollPeriodo(largura, cfg);
  display.setCursor(-desl, y);
  display.print(texto);
  if (periodo - desl < OLED_LARGURA) {        // a cópia de trás já entrou na tela
    display.setCursor(periodo - desl, y);
    display.print(texto);
  }
}

void iconePlayPause(int16_t x, int16_t y, bool tocando) {
  if (tocando) {
    display.fillTriangle(x, y, x, y + 6, x + 5, y + 3, WHITE);
  } else {
    display.fillRect(x, y, 2, 7, WHITE);
    display.fillRect(x + 4, y, 2, 7, WHITE);
  }
}

void telaMensagem(const char* l1, const char* l2 = nullptr, const char* l3 = nullptr) {
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Spotify Mini-Player"));
  display.drawFastHLine(0, 10, OLED_LARGURA, WHITE);
  display.setCursor(0, 20);
  display.println(l1);
  if (l2) display.println(l2);
  if (l3) display.println(l3);
}

void desenhar() {
  Compartilhado e;
  xSemaphoreTake(trava, portMAX_DELAY);
  e = estado;
  xSemaphoreGive(trava);

  uint32_t agora = millis();
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextWrap(false);

  switch (e.tela) {
    case Tela::CONECTANDO:
      telaMensagem("Conectando Wi-Fi...", WIFI_SSID);
      break;
    case Tela::AUTENTICANDO:
      telaMensagem("Autenticando no", "Spotify...");
      break;
    case Tela::TOKEN_INVALIDO:
      telaMensagem("Token recusado:", e.erro, "Rode spotify_auth.py");
      break;
    case Tela::NADA_TOCANDO:
      telaMensagem("Nada tocando agora.", "", "Da o play no app :)");
      break;
    case Tela::ERRO: {
      char espera[24];
      snprintf(espera, sizeof(espera), "nova tentativa %lus", (unsigned long)(e.esperaMs / 1000));
      telaMensagem("Erro na API:", e.erro, espera);
      break;
    }
    case Tela::FAIXA: {
      uint32_t t = agora - e.trocouFaixaEm;
      textoRolando(e.faixa.titulo, 0, 2, t);       // título grande (16 px)
      textoRolando(e.faixa.artistas, 20, 1, t);
      textoRolando(e.faixa.album, 31, 1, t);

      // ícone + barra de progresso interpolada
      iconePlayPause(0, 43, e.progresso.tocando());
      const int16_t barraX = 10, barraW = OLED_LARGURA - barraX;
      display.drawRect(barraX, 43, barraW, 7, WHITE);
      uint16_t cheio = e.progresso.pixelsPreenchidos(agora, barraW - 4);
      display.fillRect(barraX + 2, 45, cheio, 3, WHITE);

      char decorrido[12], total[12];
      formatarTempo(e.progresso.atualMs(agora), decorrido, sizeof(decorrido));
      formatarTempo(e.progresso.duracaoMs(), total, sizeof(total));
      display.setTextSize(1);
      display.setCursor(0, 56);
      display.print(decorrido);
      display.setCursor(OLED_LARGURA - strlen(total) * 6, 56);
      display.print(total);

      // indicador discreto de rate limit/falha no meio da linha de tempo
      if (e.poll == EstadoPoll::RATE_LIMIT || e.poll == EstadoPoll::FALHA) {
        display.setCursor(52, 56);
        display.print(e.poll == EstadoPoll::RATE_LIMIT ? F("429") : F("!"));
      }
      break;
    }
  }
  display.display();
}

// ================================ SETUP / LOOP ================================

void setup() {
  Serial.begin(115200);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO)) {
    Serial.println(F("OLED nao encontrada (confira fios e endereco)."));
    for (;;) delay(1000);
  }
  display.clearDisplay();
  display.display();

  carregarRefreshToken();
  trava = xSemaphoreCreateMutex();

  WiFi.mode(WIFI_STA);
  garantirWiFi();

  // TLS precisa de pilha folgada; core 0 deixa o loop() (core 1) livre para a UI.
  xTaskCreatePinnedToCore(tarefaRede, "spotify", 16384, nullptr, 1, nullptr, 0);
}

void loop() {
  garantirWiFi();
  if (millis() - ultimoFrame >= FRAME_MS) {
    ultimoFrame = millis();
    desenhar();
  }
}
