#pragma once
// Parser da resposta de GET /v1/me/player/currently-playing.
// A resposta tem 10–20 KB (available_markets, imagens, external_urls...), então
// deserializamos direto do stream HTTP com um filtro ArduinoJson que guarda só
// os ~10 campos usados (padrão do printer_face). Textos saem já transliterados
// para ASCII (a fonte padrão do GFX não tem acentos).
// C++ puro (sem Arduino.h): testado com fixtures JSON no formato real da API
// em tests/test_spotify_parser.cpp.
#include <ArduinoJson.h>
#include <stddef.h>
#include <stdint.h>

enum class TipoConteudo : uint8_t { MUSICA, EPISODIO, ANUNCIO, DESCONHECIDO };
enum class ResultadoParse : uint8_t { OK, JSON_INVALIDO, SEM_ITEM };

struct Faixa {
  char id[40] = {0};          // muda -> faixa nova (reinicia o scroll)
  char titulo[100] = {0};     // ASCII
  char artistas[100] = {0};   // até 3 artistas "A, B, C"; em podcast, o nome do show
  char album[100] = {0};      // em podcast, o publisher
  uint32_t progressoMs = 0;
  uint32_t duracaoMs = 0;
  bool tocando = false;
  TipoConteudo tipo = TipoConteudo::DESCONHECIDO;
};

// Filtro com só os campos usados (montado uma vez, reaproveitado).
const JsonDocument& spotifyFiltro();

// Extrai os campos de um documento já deserializado (com ou sem filtro).
// OK: faixa/episódio com item. SEM_ITEM: JSON válido mas `item` nulo (anúncio,
// tipo desconhecido) — `f.tipo`/`f.tocando` ainda são preenchidos.
ResultadoParse spotifyExtrair(JsonDocument& doc, Faixa& f);

// Atalho para buffer em memória (testes).
ResultadoParse spotifyParse(const char* json, size_t tamanho, Faixa& f);

// Deserializa direto de um stream (no ESP32: http.getStream(); no host: std::istream).
template <typename TStream>
ResultadoParse spotifyParseStream(TStream& stream, Faixa& f) {
  JsonDocument doc;
  DeserializationError e =
      deserializeJson(doc, stream, DeserializationOption::Filter(spotifyFiltro()));
  if (e) return ResultadoParse::JSON_INVALIDO;
  return spotifyExtrair(doc, f);
}
