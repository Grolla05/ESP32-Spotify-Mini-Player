#include "agendador.h"

bool AgendadorPolling::devePollar(uint32_t agora) const {
  return primeiro_ || (agora - ultimo_) >= espera_;
}

uint32_t AgendadorPolling::esperaRestanteMs(uint32_t agora) const {
  if (devePollar(agora)) return 0;
  return espera_ - (agora - ultimo_);
}

uint32_t AgendadorPolling::proximoBackoff() {
  if (falhas_ < 255) falhas_++;
  uint32_t espera = cfg_.backoffMinMs;
  for (uint8_t i = 1; i < falhas_ && espera < cfg_.backoffMaxMs; i++) espera *= 2;
  return (espera > cfg_.backoffMaxMs) ? cfg_.backoffMaxMs : espera;
}

void AgendadorPolling::registrar(int statusHttp, int32_t retryAfterS, uint32_t agora) {
  primeiro_ = false;
  ultimo_ = agora;

  if (statusHttp == 200) {
    falhas_ = 0;
    estado_ = EstadoPoll::NORMAL;
    espera_ = cfg_.intervaloMs;
  } else if (statusHttp == 204) {
    falhas_ = 0;
    estado_ = EstadoPoll::OCIOSO;
    espera_ = cfg_.intervaloOciosoMs;
  } else if (statusHttp == 401) {
    // Token vencido: não é falha do servidor; tenta de novo assim que renovar.
    estado_ = EstadoPoll::NORMAL;
    espera_ = cfg_.intervaloMs;
  } else if (statusHttp == 429) {
    estado_ = EstadoPoll::RATE_LIMIT;
    if (retryAfterS >= 0) {
      uint32_t s = static_cast<uint32_t>(retryAfterS);
      if (s > cfg_.retryAfterMaxS) s = cfg_.retryAfterMaxS;
      if (s == 0) s = 1;                      // "Retry-After: 0" não vira martelada
      espera_ = s * 1000u;
      if (falhas_ < 255) falhas_++;
    } else {
      espera_ = proximoBackoff();
    }
  } else {
    estado_ = EstadoPoll::FALHA;              // 5xx, 403, 400, erro de rede (< 0)...
    espera_ = proximoBackoff();
  }
}

int32_t interpretarRetryAfter(const char* valor) {
  if (valor == nullptr) return -1;
  while (*valor == ' ' || *valor == '\t') valor++;
  if (*valor < '0' || *valor > '9') return -1;
  int64_t n = 0;
  while (*valor >= '0' && *valor <= '9') {
    n = n * 10 + (*valor - '0');
    if (n > 0x7FFFFFFF) return 0x7FFFFFFF;    // satura em vez de estourar
    valor++;
  }
  while (*valor == ' ' || *valor == '\t') valor++;
  if (*valor != '\0') return -1;               // lixo depois do número
  return static_cast<int32_t>(n);
}
