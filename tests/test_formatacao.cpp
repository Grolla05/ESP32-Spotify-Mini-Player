#include "formatacao.h"
#include "unity.h"

void setUp() {}
void tearDown() {}

static const char* fmt(uint32_t ms) {
  static char buf[16];
  formatarTempo(ms, buf, sizeof(buf));
  return buf;
}

void test_zero() { TEST_ASSERT_EQUAL_STRING("0:00", fmt(0)); }
void test_trunca_milissegundos() { TEST_ASSERT_EQUAL_STRING("0:00", fmt(999)); TEST_ASSERT_EQUAL_STRING("0:01", fmt(1000)); }
void test_minutos_segundos() {
  TEST_ASSERT_EQUAL_STRING("1:23", fmt(83456));
  TEST_ASSERT_EQUAL_STRING("3:32", fmt(212560));
  TEST_ASSERT_EQUAL_STRING("59:59", fmt(3599999));
}
void test_hora_vira_h_mm_ss() {
  TEST_ASSERT_EQUAL_STRING("1:00:00", fmt(3600000));
  TEST_ASSERT_EQUAL_STRING("1:02:05", fmt(3725000));
}
void test_valor_maximo() { TEST_ASSERT_EQUAL_STRING("1193:02:47", fmt(0xFFFFFFFFu)); }
void test_buffer_pequeno() {
  char buf[4];
  TEST_ASSERT_EQUAL(0, formatarTempo(83456, buf, sizeof(buf)));  // "1:23" precisa de 5
  TEST_ASSERT_EQUAL_STRING("", buf);
  char ok[5];
  TEST_ASSERT_EQUAL(4, formatarTempo(83456, ok, sizeof(ok)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_zero);
  RUN_TEST(test_trunca_milissegundos);
  RUN_TEST(test_minutos_segundos);
  RUN_TEST(test_hora_vira_h_mm_ss);
  RUN_TEST(test_valor_maximo);
  RUN_TEST(test_buffer_pequeno);
  return UNITY_END();
}
