#pragma once
// Scroll horizontal ("letreiro") para textos maiores que a tela.
// Ciclo: parado no início por `pausaMs` -> anda `velocidadePxS` px/s até o texto
// sair inteiro + `espacoPx` de respiro -> volta ao início (a cópia que vem atrás
// já está na posição 0, então a emenda é invisível).
// C++ puro, testado em tests/test_scroll.cpp.
#include <stdint.h>

struct ConfigScroll {
  uint16_t velocidadePxS = 30;
  uint16_t pausaMs = 1500;
  uint16_t espacoPx = 24;
};

// Deslocamento horizontal (px) para desenhar o texto em x = -deslocamento.
// Se o texto cabe na área visível, retorna 0 sempre.
// `msDesdeInicio`: tempo desde que o texto apareceu (reinicie ao trocar de faixa).
uint32_t scrollDeslocamento(uint32_t larguraTextoPx, uint32_t larguraVisivelPx,
                            uint32_t msDesdeInicio, const ConfigScroll& cfg);

// Período (px) entre o início de uma cópia e o da próxima: larguraTexto + espaço.
// O .ino desenha a 2ª cópia em x = periodo - deslocamento.
uint32_t scrollPeriodo(uint32_t larguraTextoPx, const ConfigScroll& cfg);

// Verdadeiro se o texto precisa de scroll (não cabe na área visível).
bool scrollNecessario(uint32_t larguraTextoPx, uint32_t larguraVisivelPx);
