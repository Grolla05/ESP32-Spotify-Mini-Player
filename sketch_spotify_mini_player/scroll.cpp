#include "scroll.h"

bool scrollNecessario(uint32_t larguraTextoPx, uint32_t larguraVisivelPx) {
  return larguraTextoPx > larguraVisivelPx;
}

uint32_t scrollPeriodo(uint32_t larguraTextoPx, const ConfigScroll& cfg) {
  return larguraTextoPx + cfg.espacoPx;
}

uint32_t scrollDeslocamento(uint32_t larguraTextoPx, uint32_t larguraVisivelPx,
                            uint32_t msDesdeInicio, const ConfigScroll& cfg) {
  if (!scrollNecessario(larguraTextoPx, larguraVisivelPx) || cfg.velocidadePxS == 0) return 0;

  uint32_t periodoPx = scrollPeriodo(larguraTextoPx, cfg);
  // Tempo andando para percorrer um período inteiro (arredonda para cima).
  uint32_t andandoMs =
      static_cast<uint32_t>((static_cast<uint64_t>(periodoPx) * 1000u + cfg.velocidadePxS - 1) /
                            cfg.velocidadePxS);
  uint32_t ciclo = cfg.pausaMs + andandoMs;
  uint32_t t = msDesdeInicio % ciclo;
  if (t < cfg.pausaMs) return 0;

  uint64_t px = (static_cast<uint64_t>(t - cfg.pausaMs) * cfg.velocidadePxS) / 1000u;
  return (px >= periodoPx) ? 0 : static_cast<uint32_t>(px);
}
