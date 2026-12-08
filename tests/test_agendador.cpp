#include "agendador.h"
#include "unity.h"

void setUp() {}
void tearDown() {}

void test_primeiro_poll_imediato() {
  AgendadorPolling a;
  TEST_ASSERT_TRUE(a.devePollar(0));
  TEST_ASSERT_TRUE(a.devePollar(123456));
}
void test_200_espera_3s() {
  AgendadorPolling a;
  a.registrar(200, -1, 1000);
  TEST_ASSERT_FALSE(a.devePollar(3999));
  TEST_ASSERT_TRUE(a.devePollar(4000));
  TEST_ASSERT_EQUAL_UINT32(1000, a.esperaRestanteMs(3000));
  TEST_ASSERT_EQUAL(EstadoPoll::NORMAL, a.estado());
}
void test_204_nada_tocando_espera_mais() {
  AgendadorPolling a;
  a.registrar(204, -1, 0);
  TEST_ASSERT_FALSE(a.devePollar(4999));
  TEST_ASSERT_TRUE(a.devePollar(5000));
  TEST_ASSERT_EQUAL(EstadoPoll::OCIOSO, a.estado());
}
void test_429_respeita_retry_after() {
  AgendadorPolling a;
  a.registrar(429, 17, 1000);
  TEST_ASSERT_EQUAL(EstadoPoll::RATE_LIMIT, a.estado());
  TEST_ASSERT_FALSE(a.devePollar(17999));
  TEST_ASSERT_TRUE(a.devePollar(18000));
}
void test_429_retry_after_zero_vira_1s_e_teto_1h() {
  AgendadorPolling a;
  a.registrar(429, 0, 0);
  TEST_ASSERT_FALSE(a.devePollar(999));
  TEST_ASSERT_TRUE(a.devePollar(1000));
  a.registrar(429, 86400, 0);
  TEST_ASSERT_FALSE(a.devePollar(3599999));
  TEST_ASSERT_TRUE(a.devePollar(3600000));
}
void test_429_sem_cabecalho_usa_backoff() {
  AgendadorPolling a;
  a.registrar(429, -1, 0);
  TEST_ASSERT_EQUAL_UINT32(5000, a.esperaRestanteMs(0));
  a.registrar(429, -1, 0);
  TEST_ASSERT_EQUAL_UINT32(10000, a.esperaRestanteMs(0));
}
void test_backoff_exponencial_com_teto() {
  AgendadorPolling a;
  const uint32_t esperado[] = {5000, 10000, 20000, 40000, 80000, 120000, 120000};
  for (uint32_t e : esperado) {
    a.registrar(503, -1, 0);
    TEST_ASSERT_EQUAL_UINT32(e, a.esperaRestanteMs(0));
  }
  TEST_ASSERT_EQUAL(EstadoPoll::FALHA, a.estado());
  TEST_ASSERT_EQUAL_UINT8(7, a.falhasSeguidas());
}
void test_erro_de_rede_negativo_e_backoff() {
  AgendadorPolling a;
  a.registrar(-1, -1, 0);   // HTTPC_ERROR_CONNECTION_REFUSED
  TEST_ASSERT_EQUAL(EstadoPoll::FALHA, a.estado());
  TEST_ASSERT_EQUAL_UINT32(5000, a.esperaRestanteMs(0));
}
void test_sucesso_zera_backoff() {
  AgendadorPolling a;
  a.registrar(500, -1, 0);
  a.registrar(500, -1, 0);
  a.registrar(200, -1, 100000);
  TEST_ASSERT_EQUAL_UINT8(0, a.falhasSeguidas());
  a.registrar(500, -1, 200000);
  TEST_ASSERT_EQUAL_UINT32(5000, a.esperaRestanteMs(200000));
}
void test_401_volta_no_intervalo_normal() {
  AgendadorPolling a;
  a.registrar(401, -1, 0);
  TEST_ASSERT_EQUAL(EstadoPoll::NORMAL, a.estado());
  TEST_ASSERT_TRUE(a.devePollar(3000));
}
void test_overflow_millis() {
  AgendadorPolling a;
  a.registrar(200, -1, 0xFFFFFF00u);
  TEST_ASSERT_FALSE(a.devePollar(100));
  TEST_ASSERT_TRUE(a.devePollar(3000));
}
void test_interpretar_retry_after() {
  TEST_ASSERT_EQUAL_INT32(30, interpretarRetryAfter("30"));
  TEST_ASSERT_EQUAL_INT32(5, interpretarRetryAfter("  5 "));
  TEST_ASSERT_EQUAL_INT32(0, interpretarRetryAfter("0"));
  TEST_ASSERT_EQUAL_INT32(-1, interpretarRetryAfter(""));
  TEST_ASSERT_EQUAL_INT32(-1, interpretarRetryAfter(nullptr));
  TEST_ASSERT_EQUAL_INT32(-1, interpretarRetryAfter("-3"));
  TEST_ASSERT_EQUAL_INT32(-1, interpretarRetryAfter("12abc"));
  TEST_ASSERT_EQUAL_INT32(-1, interpretarRetryAfter("Wed, 21 Oct 2026 07:28:00 GMT"));
  TEST_ASSERT_EQUAL_INT32(0x7FFFFFFF, interpretarRetryAfter("99999999999999"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_primeiro_poll_imediato);
  RUN_TEST(test_200_espera_3s);
  RUN_TEST(test_204_nada_tocando_espera_mais);
  RUN_TEST(test_429_respeita_retry_after);
  RUN_TEST(test_429_retry_after_zero_vira_1s_e_teto_1h);
  RUN_TEST(test_429_sem_cabecalho_usa_backoff);
  RUN_TEST(test_backoff_exponencial_com_teto);
  RUN_TEST(test_erro_de_rede_negativo_e_backoff);
  RUN_TEST(test_sucesso_zera_backoff);
  RUN_TEST(test_401_volta_no_intervalo_normal);
  RUN_TEST(test_overflow_millis);
  RUN_TEST(test_interpretar_retry_after);
  return UNITY_END();
}
