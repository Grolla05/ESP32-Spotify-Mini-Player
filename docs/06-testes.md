# 06 — Testes

## O que é testado

**71 testes Unity** (C++, no PC, sem placa) e **21 testes pytest** (script de autorização).

| Arquivo | Testes | Cobre |
| --- | :---: | --- |
| `tests/test_spotify_parser.cpp` | 12 | Fixtures no formato real da API: música tocando (~8 KB), pausada, 4 artistas, podcast, anúncio sem `item`, JSON truncado, leitura por `std::istream` (como o stream HTTP), título gigante |
| `tests/test_token.cpp` | 16 | Renovação aos 55 min, token curto, overflow do `millis()`, `invalid_grant`, backoff com teto, HTML de erro, refresh rotacionado, Base64 (vetores da RFC 4648), `Basic`, url-encode |
| `tests/test_agendador.cpp` | 12 | 200/204/401/429, `Retry-After` 0 e enorme, backoff exponencial, erro de rede, `interpretarRetryAfter` |
| `tests/test_progresso.cpp` | 8 | Interpolação, pausa, limite na duração, ressincronização, overflow, pixels da barra |
| `tests/test_scroll.cpp` | 7 | Texto que cabe, pausa, velocidade, ciclo, invariante de deslocamento |
| `tests/test_utf8_ascii.cpp` | 10 | Acentos pt-BR e de outros idiomas, pontuação tipográfica, emoji, sequências inválidas, limite de buffer |
| `tests/test_formatacao.cpp` | 6 | `m:ss`, `h:mm:ss`, buffer pequeno |
| `tests/python/test_spotify_auth.py` | 21 | Credenciais por ambiente, URL de autorização, `state` anti-CSRF, troca do code (HTTP mockado), servidor de callback real em porta efêmera, `main` ponta a ponta |

Fica de fora (teste manual na placa): Wi-Fi, TLS real, OLED.

## Como rodar

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
pip install -r tests/python/requirements.txt
pytest -q tests/python
```

O `Makefile` compila cada `test_*.cpp` com todos os `.cpp` do sketch, usando `-Wall -Wextra -Werror`, e para no primeiro teste que falhar. O ArduinoJson do host está vendorizado em `tests/vendor/ArduinoJson.h`, na mesma versão do `sketch.yaml` (7.4.2).

## CI

[`.github/workflows/ci.yml`](../.github/workflows/ci.yml) roda em todo push e pull request:

1. **Testes unitários (host):** `make -C tests` + `pytest`.
2. **Compilar firmware (ESP32):** `arduino-cli compile --profile ci` com um `secrets.h` de exemplo.

## Como adicionar teste

1. Crie `tests/test_<modulo>.cpp` com `setUp`, `tearDown`, as funções `test_...` e um `main` com `RUN_TEST`.
2. Se precisar de JSON, coloque o arquivo em `tests/fixtures/` e leia com `lerFixture("nome.json")` (`tests/include/fixture.h`).
3. Rode `make -C tests`: o Makefile acha o arquivo novo sozinho.
