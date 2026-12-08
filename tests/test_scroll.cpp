#include "scroll.h"
#include "unity.h"

void setUp() {}
void tearDown() {}

static ConfigScroll cfg() {
  ConfigScroll c;
  c.velocidadePxS = 30;
  c.pausaMs = 1500;
  c.espacoPx = 24;
  return c;
}

void test_texto_que_cabe_nao_rola() {
  TEST_ASSERT_FALSE(scrollNecessario(120, 128));
  TEST_ASSERT_FALSE(scrollNecessario(128, 128));
  TEST_ASSERT_EQUAL_UINT32(0, scrollDeslocamento(120, 128, 99999, cfg()));
}
void test_pausa_no_inicio() {
  TEST_ASSERT_EQUAL_UINT32(0, scrollDeslocamento(200, 128, 0, cfg()));
  TEST_ASSERT_EQUAL_UINT32(0, scrollDeslocamento(200, 128, 1499, cfg()));
}
void test_anda_na_velocidade_configurada() {
  TEST_ASSERT_EQUAL_UINT32(0, scrollDeslocamento(200, 128, 1500, cfg()));
  TEST_ASSERT_EQUAL_UINT32(30, scrollDeslocamento(200, 128, 2500, cfg()));
  TEST_ASSERT_EQUAL_UINT32(60, scrollDeslocamento(200, 128, 3500, cfg()));
}
void test_ciclo_reinicia_apos_periodo() {
  // período = 200 + 24 = 224 px -> 7467 ms andando; ciclo = 8967 ms
  TEST_ASSERT_EQUAL_UINT32(224, scrollPeriodo(200, cfg()));
  TEST_ASSERT_EQUAL_UINT32(223, scrollDeslocamento(200, 128, 1500 + 7434, cfg()));
  TEST_ASSERT_EQUAL_UINT32(0, scrollDeslocamento(200, 128, 8967, cfg()));
  TEST_ASSERT_EQUAL_UINT32(30, scrollDeslocamento(200, 128, 8967 + 2500, cfg()));
}
void test_deslocamento_sempre_menor_que_periodo() {
  for (uint32_t t = 0; t < 30000; t += 7) {
    TEST_ASSERT_TRUE(scrollDeslocamento(300, 128, t, cfg()) < scrollPeriodo(300, cfg()));
  }
}
void test_velocidade_zero_nao_divide_por_zero() {
  ConfigScroll c = cfg();
  c.velocidadePxS = 0;
  TEST_ASSERT_EQUAL_UINT32(0, scrollDeslocamento(300, 128, 5000, c));
}
void test_sem_pausa() {
  ConfigScroll c = cfg();
  c.pausaMs = 0;
  TEST_ASSERT_EQUAL_UINT32(15, scrollDeslocamento(300, 128, 500, c));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_texto_que_cabe_nao_rola);
  RUN_TEST(test_pausa_no_inicio);
  RUN_TEST(test_anda_na_velocidade_configurada);
  RUN_TEST(test_ciclo_reinicia_apos_periodo);
  RUN_TEST(test_deslocamento_sempre_menor_que_periodo);
  RUN_TEST(test_velocidade_zero_nao_divide_por_zero);
  RUN_TEST(test_sem_pausa);
  return UNITY_END();
}
