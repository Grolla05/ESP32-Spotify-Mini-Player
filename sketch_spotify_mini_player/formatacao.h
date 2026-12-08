#pragma once
// Formatação de tempo para a OLED. C++ puro, testado em tests/test_formatacao.cpp.
#include <stddef.h>
#include <stdint.h>

// ms -> "m:ss" (ex.: 83000 -> "1:23"); a partir de 1 h vira "h:mm:ss"
// (podcasts longos). Trunca os milissegundos (igual ao app do Spotify).
// Retorna o número de caracteres escritos (sem '\0'); 0 se o buffer não couber.
size_t formatarTempo(uint32_t ms, char* saida, size_t tamanho);
