# 01 — Visão geral

## Objetivo

Ver, sem pegar o celular, qual música está tocando na sua conta do Spotify: título, artistas, álbum, se está tocando ou pausada e quanto falta. Serve para qualquer dispositivo da conta (celular, PC, caixa de som, TV), porque o ESP32 pergunta direto para a **Web API do Spotify**.

## O que aparece na tela

| Linha (y em px) | Conteúdo |
| --- | --- |
| 0–15 | Título em fonte dupla, com scroll quando não cabe |
| 20 | Artistas (até 3, depois `, ..`); em podcast, o nome do show |
| 31 | Álbum; em podcast, o publisher |
| 43–49 | Ícone ▶/❚❚ e barra de progresso |
| 56 | Tempo decorrido à esquerda, duração à direita (`m:ss` ou `h:mm:ss`) |

Telas extras: *Conectando Wi-Fi*, *Autenticando*, *Nada tocando agora*, *Token recusado* (precisa rodar o script de novo) e *Erro na API* com contagem para a próxima tentativa. Durante um `429` aparece um `429` discreto no meio da linha de tempo, e a última música continua na tela.

## Como funciona em alto nível

1. **Uma vez, no PC:** o script `tools/spotify_auth.py` abre a tela de login do Spotify, recebe a autorização em `http://127.0.0.1:8888/callback` e imprime um **refresh token**, que vai para o `secrets.h`.
2. **No ESP32:** o refresh token é trocado por um **access token** que vale 1 hora; o ESP32 renova sozinho aos ~55 min.
3. A cada 3 s o ESP32 pergunta *o que está tocando?* e atualiza a tela. Entre uma pergunta e outra, a barra anda pelo relógio do próprio ESP32.

```mermaid
sequenceDiagram
    participant PC as PC (spotify_auth.py)
    participant SA as accounts.spotify.com
    participant ESP as ESP32
    participant API as api.spotify.com
    PC->>SA: login + consentimento (uma vez)
    SA-->>PC: code → refresh_token
    Note over PC,ESP: refresh_token copiado para secrets.h
    loop a cada ~55 min
        ESP->>SA: POST /api/token (refresh_token)
        SA-->>ESP: access_token (1 h)
    end
    loop a cada 3 s
        ESP->>API: GET /v1/me/player/currently-playing
        API-->>ESP: 200 JSON (10–20 KB) / 204 / 401 / 429
    end
```

## O que o projeto ensina

- **OAuth2** com refresh token, do jeito que apps reais fazem.
- **HTTPS com resposta grande** num microcontrolador: leitura em stream com filtro.
- **UI responsiva**: rede numa tarefa FreeRTOS no core 0, desenho no core 1.
- **Texto real**: UTF-8 com acentos numa fonte que só tem ASCII.
