#include "token.h"

#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>

namespace {

bool copiar(char* dst, size_t n, const char* src) {
  if (dst == nullptr || n == 0) return false;
  size_t len = strlen(src);
  if (len >= n) { dst[0] = '\0'; return false; }
  memcpy(dst, src, len + 1);
  return true;
}

}  // namespace

bool GerenciadorToken::valido(uint32_t agora) const {
  return temToken_ && (agora - obtidoEm_) < validadeMs_;
}

bool GerenciadorToken::precisaRenovar(uint32_t agora) const {
  if (permanente_) return false;
  if (falhas_ > 0 && (agora - falhaEm_) < esperaFalhaMs_) return false;
  if (!temToken_) return true;
  return (agora - obtidoEm_) >= renovarAposMs_;
}

uint32_t GerenciadorToken::msAteRenovar(uint32_t agora) const {
  if (!temToken_) return 0;
  uint32_t decorrido = agora - obtidoEm_;
  return (decorrido >= renovarAposMs_) ? 0 : renovarAposMs_ - decorrido;
}

void GerenciadorToken::invalidar() {
  temToken_ = false;
  token_[0] = '\0';
}

void GerenciadorToken::registrarErro(uint32_t agora, const char* erro) {
  copiar(erro_, sizeof(erro_), erro) || copiar(erro_, sizeof(erro_), "erro");
  if (falhas_ < 255) falhas_++;
  falhaEm_ = agora;
  uint32_t espera = BACKOFF_MIN_MS;
  for (uint8_t i = 1; i < falhas_ && espera < BACKOFF_MAX_MS; i++) espera *= 2;
  esperaFalhaMs_ = (espera > BACKOFF_MAX_MS) ? BACKOFF_MAX_MS : espera;
}

void GerenciadorToken::registrarFalha(uint32_t agora) { registrarErro(agora, "rede"); }

ResultadoToken GerenciadorToken::aplicarResposta(int statusHttp, const char* corpo, size_t tamanho,
                                                 uint32_t agora, char* novoRefresh,
                                                 size_t tamNovoRefresh) {
  if (novoRefresh != nullptr && tamNovoRefresh > 0) novoRefresh[0] = '\0';

  JsonDocument filtro;
  filtro["access_token"] = true;
  filtro["expires_in"] = true;
  filtro["refresh_token"] = true;
  filtro["error"] = true;

  JsonDocument doc;
  DeserializationError e =
      deserializeJson(doc, corpo, tamanho, DeserializationOption::Filter(filtro));
  if (e || !doc.is<JsonObject>()) {  // ex.: página HTML de erro do proxy
    char msg[24];
    snprintf(msg, sizeof(msg), "HTTP %d", statusHttp);
    registrarErro(agora, statusHttp == 200 ? "json invalido" : msg);
    return ResultadoToken::JSON_INVALIDO;
  }

  const char* erro = doc["error"] | static_cast<const char*>(nullptr);
  if (statusHttp != 200 || erro != nullptr) {
    registrarErro(agora, erro != nullptr ? erro : "HTTP");
    // invalid_grant = refresh_token revogado/errado; invalid_client = Client ID/Secret errados.
    if (erro != nullptr &&
        (strcmp(erro, "invalid_grant") == 0 || strcmp(erro, "invalid_client") == 0)) {
      permanente_ = true;
    }
    return ResultadoToken::ERRO_API;
  }

  const char* token = doc["access_token"] | "";
  uint32_t expira = doc["expires_in"] | 0u;
  if (token[0] == '\0' || expira == 0 || !copiar(token_, sizeof(token_), token)) {
    registrarErro(agora, "sem access_token");
    return ResultadoToken::SEM_TOKEN;
  }

  const char* rotacionado = doc["refresh_token"] | "";
  if (rotacionado[0] != '\0' && novoRefresh != nullptr) {
    copiar(novoRefresh, tamNovoRefresh, rotacionado);
  }

  temToken_ = true;
  obtidoEm_ = agora;
  validadeMs_ = expira * 1000u;
  // Margem de 5 min; tokens curtos (<= 10 min) renovam na metade da validade.
  uint32_t renovarS = (expira > 2 * MARGEM_S) ? expira - MARGEM_S : expira / 2;
  renovarAposMs_ = renovarS * 1000u;
  falhas_ = 0;
  esperaFalhaMs_ = 0;
  erro_[0] = '\0';
  return ResultadoToken::OK;
}

size_t base64Codificar(const uint8_t* dados, size_t tamanho, char* saida, size_t tamSaida) {
  static const char ALFABETO[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t precisa = ((tamanho + 2) / 3) * 4;
  if (saida == nullptr || tamSaida <= precisa) {
    if (saida != nullptr && tamSaida > 0) saida[0] = '\0';
    return 0;
  }
  size_t o = 0;
  for (size_t i = 0; i < tamanho; i += 3) {
    uint32_t v = static_cast<uint32_t>(dados[i]) << 16;
    if (i + 1 < tamanho) v |= static_cast<uint32_t>(dados[i + 1]) << 8;
    if (i + 2 < tamanho) v |= dados[i + 2];
    saida[o++] = ALFABETO[(v >> 18) & 0x3F];
    saida[o++] = ALFABETO[(v >> 12) & 0x3F];
    saida[o++] = (i + 1 < tamanho) ? ALFABETO[(v >> 6) & 0x3F] : '=';
    saida[o++] = (i + 2 < tamanho) ? ALFABETO[v & 0x3F] : '=';
  }
  saida[o] = '\0';
  return o;
}

size_t montarCabecalhoBasic(const char* clientId, const char* clientSecret, char* saida,
                            size_t tamSaida) {
  char credenciais[200];
  int n = snprintf(credenciais, sizeof(credenciais), "%s:%s", clientId, clientSecret);
  if (n < 0 || static_cast<size_t>(n) >= sizeof(credenciais) || tamSaida < 7) {
    if (saida != nullptr && tamSaida > 0) saida[0] = '\0';
    return 0;
  }
  memcpy(saida, "Basic ", 6);
  size_t b = base64Codificar(reinterpret_cast<const uint8_t*>(credenciais),
                             static_cast<size_t>(n), saida + 6, tamSaida - 6);
  if (b == 0) { saida[0] = '\0'; return 0; }
  return 6 + b;
}

size_t urlEncode(const char* entrada, char* saida, size_t tamSaida) {
  static const char DIGITOS_HEX[] = "0123456789ABCDEF";
  if (saida == nullptr || tamSaida == 0) return 0;
  size_t o = 0;
  for (const unsigned char* p = reinterpret_cast<const unsigned char*>(entrada); *p; p++) {
    unsigned char c = *p;
    bool livre = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                 c == '-' || c == '_' || c == '.' || c == '~';
    size_t precisa = livre ? 1 : 3;
    if (o + precisa >= tamSaida) { saida[0] = '\0'; return 0; }
    if (livre) {
      saida[o++] = static_cast<char>(c);
    } else {
      saida[o++] = '%';
      saida[o++] = DIGITOS_HEX[c >> 4];
      saida[o++] = DIGITOS_HEX[c & 0x0F];
    }
  }
  saida[o] = '\0';
  return o;
}

size_t montarCorpoRefresh(const char* refreshToken, char* saida, size_t tamSaida) {
  static const char PREFIXO[] = "grant_type=refresh_token&refresh_token=";
  const size_t lenPrefixo = sizeof(PREFIXO) - 1;
  if (saida == nullptr || tamSaida <= lenPrefixo) {
    if (saida != nullptr && tamSaida > 0) saida[0] = '\0';
    return 0;
  }
  memcpy(saida, PREFIXO, lenPrefixo);
  size_t n = urlEncode(refreshToken, saida + lenPrefixo, tamSaida - lenPrefixo);
  if (n == 0 && refreshToken[0] != '\0') { saida[0] = '\0'; return 0; }
  return lenPrefixo + n;
}
