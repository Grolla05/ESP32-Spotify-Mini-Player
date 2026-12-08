#pragma once
// Gerenciador do access_token do Spotify (OAuth2, grant refresh_token).
// - O refresh_token (gerado uma vez por tools/spotify_auth.py) não expira.
// - O access_token dura `expires_in` s (3600); renovamos com margem de 5 min (~55 min).
// - Falha na renovação: backoff 5 s, 10 s, 20 s... até 5 min.
// - `invalid_grant` (refresh_token revogado) é permanente: precisa rodar o script de novo.
// C++ puro (ArduinoJson é header-only), tempo como parâmetro. Testado em tests/test_token.cpp.
#include <stddef.h>
#include <stdint.h>

enum class ResultadoToken : uint8_t { OK, JSON_INVALIDO, SEM_TOKEN, ERRO_API };

class GerenciadorToken {
 public:
  static constexpr uint32_t MARGEM_S = 300;          // renova 5 min antes de vencer
  static constexpr uint32_t BACKOFF_MIN_MS = 5000;
  static constexpr uint32_t BACKOFF_MAX_MS = 300000;

  // Há token e ele ainda não venceu?
  bool valido(uint32_t agora) const;
  // Hora de pedir um token novo? (sem token, ou dentro da margem, e fora do backoff de falha)
  bool precisaRenovar(uint32_t agora) const;

  // Processa o corpo da resposta de POST /api/token.
  // Se vier um refresh_token novo (rotação), ele é copiado para `novoRefresh`
  // (se não for nulo) — o .ino salva na flash. Caso contrário `novoRefresh` vira "".
  ResultadoToken aplicarResposta(int statusHttp, const char* corpo, size_t tamanho, uint32_t agora,
                                 char* novoRefresh = nullptr, size_t tamNovoRefresh = 0);
  // Erro de rede (sem corpo): entra no backoff.
  void registrarFalha(uint32_t agora);
  // 401 na API: o token deixou de valer antes da hora.
  void invalidar();

  const char* accessToken() const { return token_; }
  const char* ultimoErro() const { return erro_; }
  bool erroPermanente() const { return permanente_; }
  uint8_t falhasSeguidas() const { return falhas_; }
  // ms até a renovação planejada (0 se já está na hora ou sem token).
  uint32_t msAteRenovar(uint32_t agora) const;

 private:
  void registrarErro(uint32_t agora, const char* erro);

  char token_[512] = {0};
  char erro_[48] = {0};
  uint32_t obtidoEm_ = 0;
  uint32_t validadeMs_ = 0;
  uint32_t renovarAposMs_ = 0;
  uint32_t falhaEm_ = 0;
  uint32_t esperaFalhaMs_ = 0;
  uint8_t falhas_ = 0;
  bool temToken_ = false;
  bool permanente_ = false;
};

// Base64 padrão (RFC 4648, com '='). Retorna o tamanho escrito ou 0 se não couber.
size_t base64Codificar(const uint8_t* dados, size_t tamanho, char* saida, size_t tamSaida);
// "Basic base64(client_id:client_secret)". Retorna 0 se não couber.
size_t montarCabecalhoBasic(const char* clientId, const char* clientSecret, char* saida,
                            size_t tamSaida);
// Percent-encoding de application/x-www-form-urlencoded (RFC 3986 unreserved passa direto).
size_t urlEncode(const char* entrada, char* saida, size_t tamSaida);
// "grant_type=refresh_token&refresh_token=<url-encoded>". Retorna 0 se não couber.
size_t montarCorpoRefresh(const char* refreshToken, char* saida, size_t tamSaida);
