#include "progresso.h"
#include "unity.h"

void setUp() {}
void tearDown() {}

void test_interpola_enquanto_toca() {
  ProgressoInterpolado p;
  p.sincronizar(10000, 200000, true, 5000);
  TEST_ASSERT_EQUAL_UINT32(10000, p.atualMs(5000));
  TEST_ASSERT_EQUAL_UINT32(11500, p.atualMs(6500));
  TEST_ASSERT_EQUAL_UINT32(13000, p.atualMs(8000));
}
void test_pausado_nao_anda() {
  ProgressoInterpolado p;
  p.sincronizar(10000, 200000, false, 5000);
  TEST_ASSERT_EQUAL_UINT32(10000, p.atualMs(60000));
  TEST_ASSERT_FALSE(p.tocando());
}
void test_nao_passa_da_duracao() {
  ProgressoInterpolado p;
  p.sincronizar(199000, 200000, true, 0);
  TEST_ASSERT_EQUAL_UINT32(200000, p.atualMs(5000));
  p.sincronizar(250000, 200000, true, 0);  // API devolveu progresso > duração
  TEST_ASSERT_EQUAL_UINT32(200000, p.atualMs(0));
}
void test_resincroniza_corrige_deriva() {
  ProgressoInterpolado p;
  p.sincronizar(0, 200000, true, 0);
  TEST_ASSERT_EQUAL_UINT32(3000, p.atualMs(3000));
  p.sincronizar(2900, 200000, true, 3000);   // usuário voltou um pouco
  TEST_ASSERT_EQUAL_UINT32(2900, p.atualMs(3000));
  TEST_ASSERT_EQUAL_UINT32(5900, p.atualMs(6000));
}
void test_overflow_millis() {
  ProgressoInterpolado p;
  p.sincronizar(1000, 200000, true, 0xFFFFF000u);
  TEST_ASSERT_EQUAL_UINT32(1000 + 0x1000 + 500, p.atualMs(500));
}
void test_pixels_da_barra() {
  ProgressoInterpolado p;
  p.sincronizar(100000, 200000, false, 0);
  TEST_ASSERT_EQUAL_UINT16(59, p.pixelsPreenchidos(0, 118));
  TEST_ASSERT_EQUAL_UINT16(500, p.permil(0));
  p.sincronizar(200000, 200000, false, 0);
  TEST_ASSERT_EQUAL_UINT16(118, p.pixelsPreenchidos(0, 118));
  p.sincronizar(0, 200000, false, 0);
  TEST_ASSERT_EQUAL_UINT16(0, p.pixelsPreenchidos(0, 118));
}
void test_episodio_longo_sem_overflow_na_conta() {
  ProgressoInterpolado p;
  p.sincronizar(3725000, 5400000, false, 0);
  TEST_ASSERT_EQUAL_UINT16(689, p.permil(0));
  TEST_ASSERT_EQUAL_UINT16(81, p.pixelsPreenchidos(0, 118));
}
void test_limpar_e_duracao_zero() {
  ProgressoInterpolado p;
  p.sincronizar(1000, 2000, true, 0);
  p.limpar();
  TEST_ASSERT_FALSE(p.valido());
  TEST_ASSERT_EQUAL_UINT16(0, p.pixelsPreenchidos(5000, 118));
  TEST_ASSERT_EQUAL_UINT16(0, p.permil(5000));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_interpola_enquanto_toca);
  RUN_TEST(test_pausado_nao_anda);
  RUN_TEST(test_nao_passa_da_duracao);
  RUN_TEST(test_resincroniza_corrige_deriva);
  RUN_TEST(test_overflow_millis);
  RUN_TEST(test_pixels_da_barra);
  RUN_TEST(test_episodio_longo_sem_overflow_na_conta);
  RUN_TEST(test_limpar_e_duracao_zero);
  return UNITY_END();
}
