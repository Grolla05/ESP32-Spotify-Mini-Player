# 04 — Arquitetura do firmware

## Regra de ouro

Toda decisão (quando renovar, quando consultar, o que extrair do JSON, quanto a barra andou, quanto o texto rolou) fica em módulos **C++ puro, sem `Arduino.h`**, com o tempo entrando como parâmetro (`uint32_t agora`). O `.ino` só cuida de Wi-Fi, HTTPS e desenho. Assim a lógica roda e é testada no PC.

## Módulos

| Arquivo | Responsabilidade | Testes |
| --- | --- | :---: |
| `spotify_parser.h/.cpp` | Filtro ArduinoJson e extração de título, artistas (até 3), álbum, progresso, duração e tipo (música, podcast, anúncio). Lê de buffer ou de stream (`spotifyParseStream`) | 12 |
| `token.h/.cpp` | `GerenciadorToken`: validade do access token, renovação com margem de 5 min (~55 min), backoff de falha 5 s → 5 min, `invalid_grant`/`invalid_client` como erro permanente, refresh token rotacionado. Também Base64, cabeçalho `Basic` e corpo url-encoded | 16 |
| `agendador.h/.cpp` | `AgendadorPolling`: 3 s com música, 5 s com nada tocando, `Retry-After` do 429 (mín. 1 s, teto 1 h), backoff 5 s → 2 min em erros; `interpretarRetryAfter()` | 12 |
| `progresso.h/.cpp` | `ProgressoInterpolado`: progresso estimado entre polls, parado se pausado, nunca passa da duração, à prova do overflow do `millis()` | 8 |
| `scroll.h/.cpp` | Letreiro: pausa de 1,5 s, 30 px/s, respiro de 24 px e emenda com a segunda cópia | 7 |
| `utf8_ascii.h/.cpp` | Decodificador UTF-8 + tabela Latin-1/Latin Extended-A + pontuação tipográfica → ASCII; resto vira `?` | 10 |
| `formatacao.h/.cpp` | `m:ss` e `h:mm:ss` | 6 |
| `certificados.h` | CAs raiz do Spotify (DigiCert Global Root G2 e Starfield Root G2) | — |
| `sketch_spotify_mini_player.ino` | Wi-Fi, `HTTPClient`, tarefa de rede, `Preferences`, desenho na OLED | CI compila |

## Dois núcleos

```mermaid
flowchart LR
    subgraph core0[Core 0 - tarefaRede]
        A{Wi-Fi?} -->|não| C[tela Conectando]
        A -->|sim| B{token.precisaRenovar}
        B -->|sim| D[POST /api/token]
        B -->|não| E{agendador.devePollar}
        E -->|sim| F[GET currently-playing]
        F --> G[parser em stream]
        G --> H[(estado compartilhado + mutex)]
    end
    subgraph core1[Core 1 - loop]
        I[a cada 40 ms] --> J[copia estado sob mutex]
        J --> K[scroll + barra interpolada + tempos]
    end
    H -.-> J
```

O HTTPS (handshake TLS + 10–20 KB) leva centenas de milissegundos. Se rodasse no `loop()`, o scroll e a barra travariam a cada 3 s. Por isso a rede vive numa tarefa FreeRTOS no core 0 (pilha de 16 KB) e o `loop()` só desenha a ~25 fps.

## Rede e protocolo

**Renovação do token** — `POST https://accounts.spotify.com/api/token`, cabeçalho `Authorization: Basic base64(client_id:client_secret)`, corpo `grant_type=refresh_token&refresh_token=...`. Se a resposta trouxer um `refresh_token` novo, ele é salvo na flash (`Preferences`, namespace `spotify`), junto com o token de origem: se você gerar outro no PC, o do `secrets.h` volta a valer.

**O que está tocando** — `GET https://api.spotify.com/v1/me/player/currently-playing?additional_types=episode` com `Authorization: Bearer ...`.

| Código | Significado | Reação |
| --- | --- | --- |
| 200 | Tocando ou pausado | Parser em stream, sincroniza a barra, próximo poll em 3 s |
| 204 | Nada tocando | Tela *Nada tocando*, próximo poll em 5 s |
| 401 | Token venceu/revogado | Invalida o token; a tarefa renova e volta a consultar |
| 429 | Rate limit | Espera o `Retry-After`; sem cabeçalho, backoff |
| outros / < 0 | Erro do servidor ou de rede | Backoff exponencial 5 s → 2 min |

Detalhes que importam:

- `http.useHTTP10(true)`: sem *chunked transfer*, o `getStream()` entrega o JSON puro ao ArduinoJson.
- `setReuse(false)` e **um cliente TLS por host**: uma conexão aberta com `accounts` nunca é reaproveitada para `api`.
- Filtro ArduinoJson: guarda só `is_playing`, `progress_ms`, `currently_playing_type` e `item.{id, name, duration_ms, type, album.name, artists[].name, show.name, show.publisher}`; o resto (mercados, imagens, URLs) é descartado enquanto chega.

## Desenho

Fonte padrão do Adafruit GFX (6 px por caractere × tamanho), `setTextWrap(false)`. Texto que não cabe em 128 px é desenhado duas vezes: em `x = -deslocamento` e em `x = período - deslocamento`, o que dá a emenda contínua do letreiro. O scroll reinicia quando o `id` ou o título da faixa muda.
