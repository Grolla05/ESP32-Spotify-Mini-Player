#pragma once
// Agendador do polling de `GET /v1/me/player/currently-playing`.
// - 200 (tocando/pausado): próximo poll em `intervaloMs` (3 s).
// - 204 (nada tocando): próximo poll em `intervaloOciosoMs` (mais folgado).
// - 429 (rate limit): respeita o cabeçalho Retry-After; sem ele, backoff exponencial.
// - 5xx / erro de rede (código < 0 do HTTPClient) / outros 4xx: backoff exponencial
//   (mín. `backoffMinMs`, dobra a cada falha, teto `backoffMaxMs`).
// - 401: o token venceu/foi revogado; o .ino invalida o token e o poll volta no intervalo normal.
// C++ puro, tempo como parâmetro (millis()). Testado em tests/test_agendador.cpp.
#include <stdint.h>

struct ConfigAgendador {
  uint32_t intervaloMs = 3000;
  uint32_t intervaloOciosoMs = 5000;
  uint32_t backoffMinMs = 5000;
  uint32_t backoffMaxMs = 120000;
  uint32_t retryAfterMaxS = 3600;   // nunca fica mais de 1 h parado por um Retry-After absurdo
};

enum class EstadoPoll : uint8_t { NORMAL, OCIOSO, RATE_LIMIT, FALHA };

class AgendadorPolling {
 public:
  explicit AgendadorPolling(const ConfigAgendador& cfg = ConfigAgendador()) : cfg_(cfg) {}

  // Verdadeiro se já pode fazer o próximo GET (o primeiro é imediato).
  bool devePollar(uint32_t agora) const;
  // Registra o resultado do GET. `retryAfterS` < 0 quando o cabeçalho não veio/é inválido.
  void registrar(int statusHttp, int32_t retryAfterS, uint32_t agora);
  // Quanto falta (ms) para o próximo GET; 0 se já pode.
  uint32_t esperaRestanteMs(uint32_t agora) const;

  EstadoPoll estado() const { return estado_; }
  uint8_t falhasSeguidas() const { return falhas_; }

 private:
  uint32_t proximoBackoff();

  ConfigAgendador cfg_;
  uint32_t ultimo_ = 0;
  uint32_t espera_ = 0;
  bool primeiro_ = true;
  uint8_t falhas_ = 0;
  EstadoPoll estado_ = EstadoPoll::NORMAL;
};

// Interpreta o valor do cabeçalho Retry-After (o Spotify manda segundos inteiros).
// Aceita espaços nas pontas. Retorna -1 se vazio, nulo, negativo ou não numérico
// (ex.: formato HTTP-date, que o Spotify não usa).
int32_t interpretarRetryAfter(const char* valor);
