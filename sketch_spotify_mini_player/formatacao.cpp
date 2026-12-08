#include "formatacao.h"

#include <stdio.h>

size_t formatarTempo(uint32_t ms, char* saida, size_t tamanho) {
  if (saida == nullptr || tamanho == 0) return 0;
  uint32_t total = ms / 1000;
  unsigned h = total / 3600;
  unsigned m = (total / 60) % 60;
  unsigned s = total % 60;
  int n = (h > 0) ? snprintf(saida, tamanho, "%u:%02u:%02u", h, m, s)
                  : snprintf(saida, tamanho, "%u:%02u", m, s);
  if (n < 0 || static_cast<size_t>(n) >= tamanho) {
    saida[0] = '\0';
    return 0;
  }
  return static_cast<size_t>(n);
}
