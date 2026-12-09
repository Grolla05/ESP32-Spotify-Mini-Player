# 05 — Build e ambiente

## 1. Criar o app no Spotify

1. Entre no [Spotify Developer Dashboard](https://developer.spotify.com/dashboard) e clique em **Create app**.
2. Em **Redirect URIs** coloque exatamente `http://127.0.0.1:8888/callback`. O Spotify não aceita mais `localhost`.
3. Marque **Web API** e salve. Em **Settings** copie o **Client ID** e o **Client Secret**.

## 2. Gerar o refresh token (PC)

Python 3.8+, só biblioteca padrão:

```powershell
$env:SPOTIFY_CLIENT_ID="seu-client-id"
$env:SPOTIFY_CLIENT_SECRET="seu-client-secret"
python tools/spotify_auth.py
```

O navegador abre na tela de consentimento (escopos `user-read-currently-playing` e `user-read-playback-state`). Depois de autorizar, o terminal imprime o `refresh_token`. Opções: `--no-browser` (só imprime a URL) e `--timeout 300`.

As credenciais ficam só nas variáveis de ambiente; o script nunca as grava em disco.

## 3. `secrets.h`

Copie `sketch_spotify_mini_player/secrets_example.h` para `secrets.h` (ignorado pelo Git, o repositório é público) e preencha:

| Macro | Valor |
| --- | --- |
| `WIFI_SSID` / `WIFI_SENHA` | Rede 2,4 GHz com internet |
| `SPOTIFY_CLIENT_ID` / `SPOTIFY_CLIENT_SECRET` | Do Dashboard |
| `SPOTIFY_REFRESH_TOKEN` | Impresso pelo script |

## 4. Arduino IDE

- Placa: **ESP32 Dev Module**, core **esp32 3.x** (o CI usa 3.1.1).
- Partição padrão (*Default 4MB with spiffs*): o firmware usa ~82% dos 1,25 MB de app.
- Bibliotecas (versões fixadas em [`sketch.yaml`](../sketch_spotify_mini_player/sketch.yaml)):

| Biblioteca | Versão |
| --- | --- |
| Adafruit GFX Library | 1.11.11 |
| Adafruit SSD1306 | 2.5.13 |
| Adafruit BusIO | 1.16.2 |
| ArduinoJson | 7.4.2 |

`WiFi`, `WiFiClientSecure`, `HTTPClient` e `Preferences` já vêm no core.

## 5. `arduino-cli`

```bash
arduino-cli compile --profile ci sketch_spotify_mini_player
```

O perfil `ci` instala o core e as bibliotecas nas versões exatas. Para gravar: `arduino-cli upload -p COM3 --profile ci sketch_spotify_mini_player`.

## 6. Monitor serial

115200 baud. Mensagens úteis: `[token] access_token renovado`, `[api] 429 rate limit, Retry-After=...`, `[api] erro de rede: ...`.
