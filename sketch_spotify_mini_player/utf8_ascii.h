#pragma once
// Transliteração UTF-8 -> ASCII para a fonte padrão do Adafruit GFX,
// que não tem acentos. "Águas de Março" vira "Aguas de Marco".
// C++ puro (sem Arduino.h): testado no host em tests/test_utf8_ascii.cpp.
#include <stddef.h>
#include <stdint.h>

// Converte `entrada` (UTF-8, terminada em '\0') para ASCII imprimível em `saida`.
// - Letras latinas acentuadas viram a letra base (ç->c, ß->ss, æ->ae...).
// - Aspas/travessões/reticências tipográficas viram o equivalente ASCII.
// - Qualquer outro caractere (CJK, emoji, sequência inválida) vira '?'.
// - Nunca escreve além de `tamanho` bytes e sempre termina com '\0'.
// Retorna o número de caracteres escritos (sem contar o '\0').
size_t utf8ParaAscii(const char* entrada, char* saida, size_t tamanho);

// Mapeia um code point Unicode para ASCII. Retorna a string equivalente
// (1 a 3 caracteres) ou nullptr se não houver equivalente conhecido.
const char* codepointParaAscii(uint32_t cp);
