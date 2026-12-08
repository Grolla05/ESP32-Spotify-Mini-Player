#include "utf8_ascii.h"

#include <string.h>

namespace {

// Latin-1 Supplement (U+00C0..U+00FF): índice = cp - 0xC0.
const char* const LATIN1[64] = {
    "A", "A", "A", "A", "A", "A", "AE", "C",   // C0-C7  ÀÁÂÃÄÅÆÇ
    "E", "E", "E", "E", "I", "I", "I",  "I",   // C8-CF  ÈÉÊËÌÍÎÏ
    "D", "N", "O", "O", "O", "O", "O",  "x",   // D0-D7  ÐÑÒÓÔÕÖ×
    "O", "U", "U", "U", "U", "Y", "TH", "ss",  // D8-DF  ØÙÚÛÜÝÞß
    "a", "a", "a", "a", "a", "a", "ae", "c",   // E0-E7  àáâãäåæç
    "e", "e", "e", "e", "i", "i", "i",  "i",   // E8-EF  èéêëìíîï
    "d", "n", "o", "o", "o", "o", "o",  "/",   // F0-F7  ðñòóôõö÷
    "o", "u", "u", "u", "u", "y", "th", "y",   // F8-FF  øùúûüýþÿ
};

struct Mapa {
  uint32_t cp;
  const char* ascii;
};

// Latin Extended-A e pontuação mais comuns em nomes de música.
const Mapa EXTRA[] = {
    {0x00A0, " "},   {0x00A1, "!"},  {0x00AB, "<<"}, {0x00B0, "o"},
    {0x00B4, "'"},   {0x00B7, "."},  {0x00BB, ">>"}, {0x00BF, "?"},
    {0x0106, "C"},   {0x0107, "c"},  {0x010C, "C"},  {0x010D, "c"},
    {0x0118, "E"},   {0x0119, "e"},  {0x011A, "E"},  {0x011B, "e"},
    {0x011E, "G"},   {0x011F, "g"},  {0x0130, "I"},  {0x0131, "i"},
    {0x0141, "L"},   {0x0142, "l"},  {0x0143, "N"},  {0x0144, "n"},
    {0x0147, "N"},   {0x0148, "n"},  {0x0150, "O"},  {0x0151, "o"},
    {0x0152, "OE"},  {0x0153, "oe"}, {0x0158, "R"},  {0x0159, "r"},
    {0x015A, "S"},   {0x015B, "s"},  {0x015E, "S"},  {0x015F, "s"},
    {0x0160, "S"},   {0x0161, "s"},  {0x0164, "T"},  {0x0165, "t"},
    {0x016E, "U"},   {0x016F, "u"},  {0x0170, "U"},  {0x0171, "u"},
    {0x0178, "Y"},   {0x0179, "Z"},  {0x017A, "z"},  {0x017B, "Z"},
    {0x017C, "z"},   {0x017D, "Z"},  {0x017E, "z"},
    {0x2010, "-"},   {0x2011, "-"},  {0x2012, "-"},  {0x2013, "-"},
    {0x2014, "-"},   {0x2018, "'"},  {0x2019, "'"},  {0x201A, ","},
    {0x201C, "\""},  {0x201D, "\""}, {0x201E, "\""}, {0x2022, "*"},
    {0x2026, "..."}, {0x2032, "'"},  {0x2033, "\""}, {0x20AC, "EUR"},
    {0x2122, "TM"},
};

// Decodifica um code point a partir de `s`. Retorna quantos bytes consumiu
// (>= 1). Em sequência inválida devolve cp = 0xFFFD e consome 1 byte.
size_t decodificar(const unsigned char* s, uint32_t& cp) {
  unsigned char c = s[0];
  size_t n;
  uint32_t minimo;
  if (c < 0x80) { cp = c; return 1; }
  if ((c & 0xE0) == 0xC0)      { n = 2; cp = c & 0x1F; minimo = 0x80; }
  else if ((c & 0xF0) == 0xE0) { n = 3; cp = c & 0x0F; minimo = 0x800; }
  else if ((c & 0xF8) == 0xF0) { n = 4; cp = c & 0x07; minimo = 0x10000; }
  else { cp = 0xFFFD; return 1; }
  for (size_t i = 1; i < n; i++) {
    if ((s[i] & 0xC0) != 0x80) { cp = 0xFFFD; return 1; }  // inclui '\0' no meio
    cp = (cp << 6) | (s[i] & 0x3F);
  }
  if (cp < minimo || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
  return n;
}

}  // namespace

const char* codepointParaAscii(uint32_t cp) {
  if (cp >= 0x20 && cp < 0x7F) return nullptr;  // já é ASCII: tratado fora
  if (cp >= 0xC0 && cp <= 0xFF) return LATIN1[cp - 0xC0];
  // Latin Extended-A com acento simples: Ā ā Ă ă Ą ą (0x100-0x105) etc.
  if (cp >= 0x0100 && cp <= 0x0105) return (cp & 1) ? "a" : "A";
  if (cp >= 0x0112 && cp <= 0x0117) return (cp & 1) ? "e" : "E";
  if (cp >= 0x0128 && cp <= 0x012F) return (cp & 1) ? "i" : "I";
  if (cp >= 0x014C && cp <= 0x014F) return (cp & 1) ? "o" : "O";
  if (cp >= 0x0168 && cp <= 0x016D) return (cp & 1) ? "u" : "U";
  for (const Mapa& m : EXTRA) {
    if (m.cp == cp) return m.ascii;
  }
  return nullptr;
}

size_t utf8ParaAscii(const char* entrada, char* saida, size_t tamanho) {
  if (saida == nullptr || tamanho == 0) return 0;
  size_t escritos = 0;
  if (entrada == nullptr) { saida[0] = '\0'; return 0; }

  const unsigned char* s = reinterpret_cast<const unsigned char*>(entrada);
  while (*s != '\0') {
    uint32_t cp;
    s += decodificar(s, cp);

    char unico[2] = {0, 0};
    const char* rep;
    if (cp >= 0x20 && cp < 0x7F) {
      unico[0] = static_cast<char>(cp);
      rep = unico;
    } else if (cp == '\t' || cp == '\n' || cp == '\r') {
      rep = " ";                       // OLED de uma linha: quebra vira espaço
    } else if (cp < 0x20 || cp == 0x7F) {
      continue;                        // outros controles: descarta
    } else if ((cp >= 0x0300 && cp <= 0x036F) || cp == 0xFE0F || cp == 0x200B ||
               cp == 0x200D || cp == 0xFEFF) {
      continue;                        // acentos combinantes e invisíveis
    } else {
      rep = codepointParaAscii(cp);
      if (rep == nullptr) rep = "?";
    }

    size_t len = strlen(rep);
    if (escritos + len >= tamanho) break;  // não corta uma substituição no meio
    memcpy(saida + escritos, rep, len);
    escritos += len;
  }
  saida[escritos] = '\0';
  return escritos;
}
