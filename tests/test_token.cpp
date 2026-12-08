#include <string.h>

#include "token.h"
#include "unity.h"

void setUp() {}
void tearDown() {}

static const char* OK_JSON =
    "{\"access_token\":\"BQDabc123\",\"token_type\":\"Bearer\",\"expires_in\":3600,"
    "\"scope\":\"user-read-currently-playing user-read-playback-state\"}";

static ResultadoToken aplicar(GerenciadorToken& g, int status, const char* json, uint32_t agora,
                              char* novo = nullptr, size_t n = 0) {
  return g.aplicarResposta(status, json, strlen(json), agora, novo, n);
}

void test_sem_token_precisa_renovar() {
  GerenciadorToken g;
  TEST_ASSERT_FALSE(g.valido(0));
  TEST_ASSERT_TRUE(g.precisaRenovar(0));
}
void test_resposta_ok_guarda_token() {
  GerenciadorToken g;
  TEST_ASSERT_EQUAL(ResultadoToken::OK, aplicar(g, 200, OK_JSON, 1000));
  TEST_ASSERT_EQUAL_STRING("BQDabc123", g.accessToken());
  TEST_ASSERT_TRUE(g.valido(1000));
  TEST_ASSERT_FALSE(g.precisaRenovar(1000));
}
void test_renova_aos_55_min() {
  GerenciadorToken g;
  aplicar(g, 200, OK_JSON, 0);
  TEST_ASSERT_FALSE(g.precisaRenovar(55UL * 60 * 1000 - 1));
  TEST_ASSERT_TRUE(g.precisaRenovar(55UL * 60 * 1000));
  TEST_ASSERT_TRUE(g.valido(55UL * 60 * 1000));        // ainda vale até 60 min
  TEST_ASSERT_FALSE(g.valido(60UL * 60 * 1000));
  TEST_ASSERT_EQUAL_UINT32(1000, g.msAteRenovar(55UL * 60 * 1000 - 1000));
}
void test_token_curto_renova_na_metade() {
  GerenciadorToken g;
  aplicar(g, 200, "{\"access_token\":\"x\",\"expires_in\":120}", 0);
  TEST_ASSERT_FALSE(g.precisaRenovar(59999));
  TEST_ASSERT_TRUE(g.precisaRenovar(60000));
}
void test_overflow_millis() {
  GerenciadorToken g;
  aplicar(g, 200, OK_JSON, 0xFFFF0000u);
  TEST_ASSERT_TRUE(g.valido(1000));
  TEST_ASSERT_FALSE(g.precisaRenovar(1000));
}
void test_invalid_grant_e_permanente() {
  GerenciadorToken g;
  TEST_ASSERT_EQUAL(ResultadoToken::ERRO_API,
                    aplicar(g, 400, "{\"error\":\"invalid_grant\",\"error_description\":\"Refresh token revoked\"}", 0));
  TEST_ASSERT_TRUE(g.erroPermanente());
  TEST_ASSERT_EQUAL_STRING("invalid_grant", g.ultimoErro());
  TEST_ASSERT_FALSE(g.precisaRenovar(10UL * 60 * 1000));
}
void test_erro_temporario_faz_backoff() {
  GerenciadorToken g;
  aplicar(g, 503, "{\"error\":\"server_error\"}", 0);
  TEST_ASSERT_FALSE(g.erroPermanente());
  TEST_ASSERT_FALSE(g.precisaRenovar(4999));
  TEST_ASSERT_TRUE(g.precisaRenovar(5000));
  g.registrarFalha(5000);                       // rede caiu na 2ª tentativa
  TEST_ASSERT_FALSE(g.precisaRenovar(14999));
  TEST_ASSERT_TRUE(g.precisaRenovar(15000));
  TEST_ASSERT_EQUAL_UINT8(2, g.falhasSeguidas());
}
void test_backoff_tem_teto_de_5_min() {
  GerenciadorToken g;
  for (int i = 0; i < 20; i++) g.registrarFalha(0);
  TEST_ASSERT_FALSE(g.precisaRenovar(299999));
  TEST_ASSERT_TRUE(g.precisaRenovar(300000));
}
void test_sucesso_limpa_falhas() {
  GerenciadorToken g;
  g.registrarFalha(0);
  aplicar(g, 200, OK_JSON, 5000);
  TEST_ASSERT_EQUAL_UINT8(0, g.falhasSeguidas());
  TEST_ASSERT_EQUAL_STRING("", g.ultimoErro());
}
void test_json_invalido_e_sem_token() {
  GerenciadorToken g;
  TEST_ASSERT_EQUAL(ResultadoToken::JSON_INVALIDO, aplicar(g, 200, "{\"access_tok", 0));
  TEST_ASSERT_EQUAL(ResultadoToken::SEM_TOKEN, aplicar(g, 200, "{\"expires_in\":3600}", 0));
  TEST_ASSERT_EQUAL(ResultadoToken::SEM_TOKEN, aplicar(g, 200, "{\"access_token\":\"x\"}", 0));
  TEST_ASSERT_FALSE(g.valido(0));
}
void test_status_erro_sem_corpo_json() {
  GerenciadorToken g;
  TEST_ASSERT_EQUAL(ResultadoToken::JSON_INVALIDO, aplicar(g, 502, "<html>Bad Gateway</html>", 0));
  TEST_ASSERT_EQUAL_STRING("HTTP 502", g.ultimoErro());
}
void test_refresh_token_rotacionado() {
  GerenciadorToken g;
  char novo[256];
  aplicar(g, 200, "{\"access_token\":\"a\",\"expires_in\":3600,\"refresh_token\":\"AQnovo\"}", 0, novo, sizeof(novo));
  TEST_ASSERT_EQUAL_STRING("AQnovo", novo);
  aplicar(g, 200, OK_JSON, 0, novo, sizeof(novo));
  TEST_ASSERT_EQUAL_STRING("", novo);
}
void test_invalidar_apos_401() {
  GerenciadorToken g;
  aplicar(g, 200, OK_JSON, 0);
  g.invalidar();
  TEST_ASSERT_FALSE(g.valido(1));
  TEST_ASSERT_TRUE(g.precisaRenovar(1));
  TEST_ASSERT_EQUAL_STRING("", g.accessToken());
}
void test_base64_rfc4648() {
  char out[32];
  const char* casos[][2] = {{"", ""}, {"f", "Zg=="}, {"fo", "Zm8="}, {"foo", "Zm9v"},
                            {"foob", "Zm9vYg=="}, {"fooba", "Zm9vYmE="}, {"foobar", "Zm9vYmFy"}};
  for (auto& c : casos) {
    base64Codificar(reinterpret_cast<const uint8_t*>(c[0]), strlen(c[0]), out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING(c[1], out);
  }
  char pequeno[4];
  TEST_ASSERT_EQUAL(0, base64Codificar(reinterpret_cast<const uint8_t*>("foo"), 3, pequeno, sizeof(pequeno)));
}
void test_cabecalho_basic() {
  char out[128];
  TEST_ASSERT_TRUE(montarCabecalhoBasic("abc", "xyz", out, sizeof(out)) > 0);
  TEST_ASSERT_EQUAL_STRING("Basic YWJjOnh5eg==", out);
  char pequeno[10];
  TEST_ASSERT_EQUAL(0, montarCabecalhoBasic("abc", "xyz", pequeno, sizeof(pequeno)));
}
void test_corpo_refresh_url_encoded() {
  char out[128];
  montarCorpoRefresh("AQ-a_b.c~d", out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("grant_type=refresh_token&refresh_token=AQ-a_b.c~d", out);
  montarCorpoRefresh("a+b/c=", out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("grant_type=refresh_token&refresh_token=a%2Bb%2Fc%3D", out);
  char pequeno[45];
  TEST_ASSERT_EQUAL(0, montarCorpoRefresh("muito-longo-para-caber", pequeno, sizeof(pequeno)));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_sem_token_precisa_renovar);
  RUN_TEST(test_resposta_ok_guarda_token);
  RUN_TEST(test_renova_aos_55_min);
  RUN_TEST(test_token_curto_renova_na_metade);
  RUN_TEST(test_overflow_millis);
  RUN_TEST(test_invalid_grant_e_permanente);
  RUN_TEST(test_erro_temporario_faz_backoff);
  RUN_TEST(test_backoff_tem_teto_de_5_min);
  RUN_TEST(test_sucesso_limpa_falhas);
  RUN_TEST(test_json_invalido_e_sem_token);
  RUN_TEST(test_status_erro_sem_corpo_json);
  RUN_TEST(test_refresh_token_rotacionado);
  RUN_TEST(test_invalidar_apos_401);
  RUN_TEST(test_base64_rfc4648);
  RUN_TEST(test_cabecalho_basic);
  RUN_TEST(test_corpo_refresh_url_encoded);
  return UNITY_END();
}
