#include "spotify_parser.h"

#include <string.h>

#include "utf8_ascii.h"

namespace {

void copiarId(char* dst, size_t n, const char* src) {
  strncpy(dst, src, n - 1);
  dst[n - 1] = '\0';
}

}  // namespace

const JsonDocument& spotifyFiltro() {
  static JsonDocument f;
  if (f.isNull()) {
    f["is_playing"] = true;
    f["progress_ms"] = true;
    f["currently_playing_type"] = true;
    JsonObject item = f["item"].to<JsonObject>();
    item["id"] = true;
    item["name"] = true;
    item["duration_ms"] = true;
    item["type"] = true;
    item["album"]["name"] = true;
    item["artists"][0]["name"] = true;   // [0] no filtro vale para todos os elementos
    item["show"]["name"] = true;
    item["show"]["publisher"] = true;
  }
  return f;
}

ResultadoParse spotifyExtrair(JsonDocument& doc, Faixa& f) {
  f = Faixa();
  if (!doc.is<JsonObject>()) return ResultadoParse::JSON_INVALIDO;

  f.tocando = doc["is_playing"] | false;
  f.progressoMs = doc["progress_ms"] | 0u;

  const char* tipo = doc["currently_playing_type"] | "";
  if (strcmp(tipo, "track") == 0) f.tipo = TipoConteudo::MUSICA;
  else if (strcmp(tipo, "episode") == 0) f.tipo = TipoConteudo::EPISODIO;
  else if (strcmp(tipo, "ad") == 0) f.tipo = TipoConteudo::ANUNCIO;

  JsonObject item = doc["item"];
  if (item.isNull()) {
    f.progressoMs = 0;
    if (f.tipo == TipoConteudo::ANUNCIO) utf8ParaAscii("Anuncio", f.titulo, sizeof(f.titulo));
    return ResultadoParse::SEM_ITEM;
  }

  copiarId(f.id, sizeof(f.id), item["id"] | "");
  utf8ParaAscii(item["name"] | "", f.titulo, sizeof(f.titulo));
  f.duracaoMs = item["duration_ms"] | 0u;
  if (f.progressoMs > f.duracaoMs) f.progressoMs = f.duracaoMs;

  // Às vezes `currently_playing_type` falta, mas `item.type` existe.
  const char* tipoItem = item["type"] | "";
  if (f.tipo == TipoConteudo::DESCONHECIDO) {
    if (strcmp(tipoItem, "track") == 0) f.tipo = TipoConteudo::MUSICA;
    else if (strcmp(tipoItem, "episode") == 0) f.tipo = TipoConteudo::EPISODIO;
  }

  if (f.tipo == TipoConteudo::EPISODIO) {
    utf8ParaAscii(item["show"]["name"] | "", f.artistas, sizeof(f.artistas));
    utf8ParaAscii(item["show"]["publisher"] | "", f.album, sizeof(f.album));
  } else {
    // Junta até 3 artistas em UTF-8 e translitera tudo de uma vez.
    char juntos[160] = {0};
    size_t usados = 0;
    uint8_t n = 0;
    JsonArray lista = item["artists"];
    for (JsonObject a : lista) {
      const char* nome = a["name"] | "";
      if (nome[0] == '\0') continue;
      if (n == 3) {
        if (usados + 4 < sizeof(juntos)) { memcpy(juntos + usados, ", ..", 4); usados += 4; }
        break;
      }
      size_t len = strlen(nome);
      size_t sep = (n > 0) ? 2 : 0;
      if (usados + sep + len >= sizeof(juntos)) break;
      if (sep) { memcpy(juntos + usados, ", ", 2); usados += 2; }
      memcpy(juntos + usados, nome, len);
      usados += len;
      n++;
    }
    juntos[usados] = '\0';
    utf8ParaAscii(juntos, f.artistas, sizeof(f.artistas));
    utf8ParaAscii(item["album"]["name"] | "", f.album, sizeof(f.album));
  }
  return ResultadoParse::OK;
}

ResultadoParse spotifyParse(const char* json, size_t tamanho, Faixa& f) {
  JsonDocument doc;
  DeserializationError e =
      deserializeJson(doc, json, tamanho, DeserializationOption::Filter(spotifyFiltro()));
  if (e) {
    f = Faixa();
    return ResultadoParse::JSON_INVALIDO;
  }
  return spotifyExtrair(doc, f);
}
