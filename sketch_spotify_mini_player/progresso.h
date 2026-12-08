#pragma once
// Barra de progresso interpolada localmente entre os polls da API.
// A API só é consultada a cada 3 s; entre uma resposta e outra o progresso
// anda sozinho pelo relógio do ESP32, então a barra fica suave sem martelar
// o Spotify. C++ puro, testado em tests/test_progresso.cpp.
#include <stdint.h>

class ProgressoInterpolado {
 public:
  // Chamado a cada resposta 200 da API. `agora` = millis() no momento da resposta.
  void sincronizar(uint32_t progressoMs, uint32_t duracaoMs, bool tocando, uint32_t agora);
  // Nada tocando (204) ou faixa sem duração: zera tudo.
  void limpar();

  // Progresso estimado em `agora` (nunca passa da duração; parado se pausado).
  uint32_t atualMs(uint32_t agora) const;
  uint32_t duracaoMs() const { return duracao_; }
  bool tocando() const { return tocando_; }
  bool valido() const { return duracao_ > 0; }

  // Largura preenchida da barra (0..larguraPx) para desenhar na OLED.
  uint16_t pixelsPreenchidos(uint32_t agora, uint16_t larguraPx) const;
  // Milésimos (0..1000) do progresso, útil para debug/serial.
  uint16_t permil(uint32_t agora) const;

 private:
  uint32_t progresso_ = 0;
  uint32_t duracao_ = 0;
  uint32_t sincronizadoEm_ = 0;
  bool tocando_ = false;
};
