#include "progresso.h"

void ProgressoInterpolado::sincronizar(uint32_t progressoMs, uint32_t duracaoMs,
                                       bool tocando, uint32_t agora) {
  duracao_ = duracaoMs;
  progresso_ = (progressoMs > duracaoMs) ? duracaoMs : progressoMs;
  tocando_ = tocando;
  sincronizadoEm_ = agora;
}

void ProgressoInterpolado::limpar() {
  progresso_ = duracao_ = sincronizadoEm_ = 0;
  tocando_ = false;
}

uint32_t ProgressoInterpolado::atualMs(uint32_t agora) const {
  if (!tocando_) return progresso_;
  uint32_t decorrido = agora - sincronizadoEm_;  // aritmética sem sinal: sobrevive ao overflow do millis()
  uint32_t restante = duracao_ - progresso_;
  return (decorrido >= restante) ? duracao_ : progresso_ + decorrido;
}

uint16_t ProgressoInterpolado::permil(uint32_t agora) const {
  if (duracao_ == 0) return 0;
  return static_cast<uint16_t>((static_cast<uint64_t>(atualMs(agora)) * 1000u) / duracao_);
}

uint16_t ProgressoInterpolado::pixelsPreenchidos(uint32_t agora, uint16_t larguraPx) const {
  if (duracao_ == 0) return 0;
  return static_cast<uint16_t>((static_cast<uint64_t>(atualMs(agora)) * larguraPx) / duracao_);
}
