#include <fstream>
#include <string>

#include "fixture.h"
#include "spotify_parser.h"
#include "unity.h"

void setUp() {}
void tearDown() {}

static ResultadoParse parse(const char* nome, Faixa& f) {
  std::string json = lerFixture(nome);
  TEST_ASSERT_TRUE_MESSAGE(json.size() > 0, nome);
  return spotifyParse(json.data(), json.size(), f);
}

void test_fixture_e_grande_como_a_api_real() {
  TEST_ASSERT_TRUE(lerFixture("tocando.json").size() > 8000);
}
void test_musica_tocando() {
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::OK, parse("tocando.json", f));
  TEST_ASSERT_EQUAL(TipoConteudo::MUSICA, f.tipo);
  TEST_ASSERT_TRUE(f.tocando);
  TEST_ASSERT_EQUAL_STRING("2ZdkQ2SyW6x2LqbA0XXFvK", f.id);
  TEST_ASSERT_EQUAL_STRING("Aguas de Marco", f.titulo);
  TEST_ASSERT_EQUAL_STRING("Elis Regina, Antonio Carlos Jobim", f.artistas);
  TEST_ASSERT_EQUAL_STRING("Elis & Tom", f.album);
  TEST_ASSERT_EQUAL_UINT32(83456, f.progressoMs);
  TEST_ASSERT_EQUAL_UINT32(212560, f.duracaoMs);
}
void test_musica_pausada() {
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::OK, parse("pausado.json", f));
  TEST_ASSERT_FALSE(f.tocando);
  TEST_ASSERT_EQUAL_UINT32(150000, f.progressoMs);
}
void test_varios_artistas_limita_a_3_e_translitera() {
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::OK, parse("varios_artistas.json", f));
  TEST_ASSERT_EQUAL_STRING("Anitta, Pedro Sampaio, MC Kevin o Chris, ..", f.artistas);
  TEST_ASSERT_EQUAL_STRING("Funk \"Remix\" - Ao Vivo... ?", f.titulo);
}
void test_episodio_de_podcast() {
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::OK, parse("episodio.json", f));
  TEST_ASSERT_EQUAL(TipoConteudo::EPISODIO, f.tipo);
  TEST_ASSERT_EQUAL_STRING("#412 - Fisica quantica explicada", f.titulo);
  TEST_ASSERT_EQUAL_STRING("Ciencia Sem Fim", f.artistas);
  TEST_ASSERT_EQUAL_UINT32(5400000, f.duracaoMs);
  TEST_ASSERT_EQUAL_UINT32(3725000, f.progressoMs);
}
void test_anuncio_sem_item() {
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::SEM_ITEM, parse("anuncio.json", f));
  TEST_ASSERT_EQUAL(TipoConteudo::ANUNCIO, f.tipo);
  TEST_ASSERT_TRUE(f.tocando);
  TEST_ASSERT_EQUAL_STRING("Anuncio", f.titulo);
  TEST_ASSERT_EQUAL_UINT32(0, f.duracaoMs);
  TEST_ASSERT_EQUAL_UINT32(0, f.progressoMs);
}
void test_json_truncado() {
  Faixa f;
  strcpy(f.titulo, "lixo antigo");
  TEST_ASSERT_EQUAL(ResultadoParse::JSON_INVALIDO, parse("truncado.json", f));
  TEST_ASSERT_EQUAL_STRING("", f.titulo);
}
void test_json_que_nao_e_objeto() {
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::JSON_INVALIDO, spotifyParse("[1,2]", 5, f));
}
void test_stream_igual_ao_buffer() {
  // No ESP32 o parser lê de http.getStream(); no host usamos std::istream.
  std::ifstream in("fixtures/tocando.json", std::ios::binary);
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::OK, spotifyParseStream(in, f));
  TEST_ASSERT_EQUAL_STRING("Aguas de Marco", f.titulo);
  TEST_ASSERT_EQUAL_UINT32(212560, f.duracaoMs);
}
void test_tipo_vindo_de_item_type() {
  const char* j = "{\"is_playing\":true,\"progress_ms\":5,\"item\":{\"id\":\"x\",\"name\":\"N\","
                  "\"duration_ms\":10,\"type\":\"track\",\"artists\":[{\"name\":\"A\"}],"
                  "\"album\":{\"name\":\"B\"}}}";
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::OK, spotifyParse(j, strlen(j), f));
  TEST_ASSERT_EQUAL(TipoConteudo::MUSICA, f.tipo);
  TEST_ASSERT_EQUAL_STRING("A", f.artistas);
}
void test_progresso_maior_que_duracao_e_limitado() {
  const char* j = "{\"is_playing\":true,\"progress_ms\":999,\"currently_playing_type\":\"track\","
                  "\"item\":{\"id\":\"x\",\"name\":\"N\",\"duration_ms\":500}}";
  Faixa f;
  spotifyParse(j, strlen(j), f);
  TEST_ASSERT_EQUAL_UINT32(500, f.progressoMs);
}
void test_titulo_enorme_nao_estoura_buffer() {
  std::string nome(500, 'x');
  std::string j = "{\"currently_playing_type\":\"track\",\"item\":{\"name\":\"" + nome + "\"}}";
  Faixa f;
  TEST_ASSERT_EQUAL(ResultadoParse::OK, spotifyParse(j.data(), j.size(), f));
  TEST_ASSERT_EQUAL(sizeof(f.titulo) - 1, strlen(f.titulo));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_fixture_e_grande_como_a_api_real);
  RUN_TEST(test_musica_tocando);
  RUN_TEST(test_musica_pausada);
  RUN_TEST(test_varios_artistas_limita_a_3_e_translitera);
  RUN_TEST(test_episodio_de_podcast);
  RUN_TEST(test_anuncio_sem_item);
  RUN_TEST(test_json_truncado);
  RUN_TEST(test_json_que_nao_e_objeto);
  RUN_TEST(test_stream_igual_ao_buffer);
  RUN_TEST(test_tipo_vindo_de_item_type);
  RUN_TEST(test_progresso_maior_que_duracao_e_limitado);
  RUN_TEST(test_titulo_enorme_nao_estoura_buffer);
  return UNITY_END();
}
