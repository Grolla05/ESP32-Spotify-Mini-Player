#include <string.h>

#include "unity.h"
#include "utf8_ascii.h"

void setUp() {}
void tearDown() {}

static const char* conv(const char* s) {
  static char buf[128];
  utf8ParaAscii(s, buf, sizeof(buf));
  return buf;
}

void test_ascii_puro_passa_direto() { TEST_ASSERT_EQUAL_STRING("Hello, World! 123", conv("Hello, World! 123")); }
void test_acentos_portugues() {
  TEST_ASSERT_EQUAL_STRING("Aguas de Marco", conv("Águas de Março"));
  TEST_ASSERT_EQUAL_STRING("Joao Gilberto - Coracao Vagabundo", conv("João Gilberto - Coração Vagabundo"));
  TEST_ASSERT_EQUAL_STRING("aeiou AEIOU aeiou", conv("áéíóú ÀÊÎÕÜ âêîôû"));
}
void test_outros_idiomas_latinos() {
  TEST_ASSERT_EQUAL_STRING("Beyonce", conv("Beyoncé"));
  TEST_ASSERT_EQUAL_STRING("Strasse", conv("Straße"));
  TEST_ASSERT_EQUAL_STRING("Sigur Ros - AEgisif", conv("Sigur Rós - Ægisif"));
  TEST_ASSERT_EQUAL_STRING("Motley Crue", conv("Mötley Crüe"));
  TEST_ASSERT_EQUAL_STRING("Lodz Sl", conv("Łódź Śl"));
  TEST_ASSERT_EQUAL_STRING("Dvorak", conv("Dvořák"));
}
void test_pontuacao_tipografica() {
  TEST_ASSERT_EQUAL_STRING("\"Remix\" - Ao Vivo...", conv("“Remix” – Ao Vivo…"));
  TEST_ASSERT_EQUAL_STRING("Don't", conv("Don’t"));
}
void test_sem_equivalente_vira_interrogacao() {
  TEST_ASSERT_EQUAL_STRING("??", conv("東京"));
  TEST_ASSERT_EQUAL_STRING("Musica ?", conv("Musica 🎶"));   // emoji de 4 bytes = 1 '?'
}
void test_acento_combinante_descartado() { TEST_ASSERT_EQUAL_STRING("Cafe", conv("Cafe\xCC\x81")); }
void test_sequencia_invalida_nao_trava() {
  TEST_ASSERT_EQUAL_STRING("a?b", conv("a\xFF" "b"));
  TEST_ASSERT_EQUAL_STRING("a?", conv("a\xC3"));          // sequência cortada no fim
  TEST_ASSERT_EQUAL_STRING("?", conv("\xC0\xAF"));        // overlong: inválido, 1 caractere
}
void test_controles() { TEST_ASSERT_EQUAL_STRING("a b c", conv("a\tb\nc\x01")); }
void test_respeita_tamanho_sem_cortar_substituicao() {
  char buf[5];
  TEST_ASSERT_EQUAL(4, utf8ParaAscii("abcdef", buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_STRING("abcd", buf);
  char b2[4];
  utf8ParaAscii("ab…", b2, sizeof(b2));          // "..." não cabe inteiro
  TEST_ASSERT_EQUAL_STRING("ab", b2);
}
void test_entradas_nulas() {
  char buf[4] = "xyz";
  TEST_ASSERT_EQUAL(0, utf8ParaAscii(nullptr, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_STRING("", buf);
  TEST_ASSERT_EQUAL(0, utf8ParaAscii("abc", buf, 0));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ascii_puro_passa_direto);
  RUN_TEST(test_acentos_portugues);
  RUN_TEST(test_outros_idiomas_latinos);
  RUN_TEST(test_pontuacao_tipografica);
  RUN_TEST(test_sem_equivalente_vira_interrogacao);
  RUN_TEST(test_acento_combinante_descartado);
  RUN_TEST(test_sequencia_invalida_nao_trava);
  RUN_TEST(test_controles);
  RUN_TEST(test_respeita_tamanho_sem_cortar_substituicao);
  RUN_TEST(test_entradas_nulas);
  return UNITY_END();
}
