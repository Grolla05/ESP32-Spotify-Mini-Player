<div align="center">

# 🎵 ESP32 Spotify Mini-Player

**O que está tocando no seu Spotify, numa telinha OLED de 0,96" em cima da mesa.**

[![CI](https://github.com/Grolla05/ESP32-Spotify-Mini-Player/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Spotify-Mini-Player/actions/workflows/ci.yml)
![C++](https://img.shields.io/badge/linguagem-C%2B%2B%20%2F%20Arduino-orange)
![Python](https://img.shields.io/badge/script-Python%203-yellow)
![ESP32](https://img.shields.io/badge/placa-ESP32%20DevKit-blue)
![Core](https://img.shields.io/badge/core-esp32%203.1.1-lightgrey)

[**🔌 Esquemático**](Esquemático/spotify_mini_player.asc) · [**💾 Firmware**](sketch_spotify_mini_player/) · [**🔑 Script de autorização**](tools/spotify_auth.py) · [**🧪 Testes**](tests/)

</div>

---

## 👋 Bem-vindo

O **Spotify Mini-Player** é um "Now Playing" de mesa: um ESP32 consulta a **Web API do Spotify** a cada 3 segundos e mostra numa OLED 128x64 o título da música (com scroll quando é comprido), os artistas, o álbum, um ícone de play/pause e uma barra de progresso que anda lisinha. Funciona com qualquer dispositivo tocando na sua conta: celular, PC, Alexa, TV.

Por trás da telinha estão três temas que aparecem em qualquer produto IoT de verdade: **OAuth2 com refresh token**, **HTTPS com payload grande** (a resposta da API tem 10–20 KB e o ESP32 lê em stream, com filtro) e **UI responsiva** enquanto a rede trabalha numa tarefa FreeRTOS separada.

## 📸 Fotos

> As fotos da montagem ficam em [circuit_images/](circuit_images/) assim que o circuito for montado.

Layout da tela:

```
┌────────────────────────────┐
│ Aguas de Marco    ◄ scroll │  título (fonte 2x)
│                            │
│ Elis Regina, Antonio C...  │  artistas (até 3)
│ Elis & Tom                 │  álbum / podcast
│ ▶ [██████████░░░░░░░░░░░]  │  play/pause + progresso
│ 1:23                  3:32 │  tempo decorrido / total
└────────────────────────────┘
```

## ✨ Destaques

- **Login uma vez só**: o script [`tools/spotify_auth.py`](tools/spotify_auth.py) faz o fluxo *Authorization Code* no PC e gera o `refresh_token`; o ESP32 troca por `access_token` sozinho e **renova aos ~55 min**
- **Barra de progresso interpolada**: entre um poll e outro o tempo anda pelo relógio do ESP32, então a barra é suave sem martelar a API
- **Scroll horizontal** de título, artista e álbum longos, com pausa no começo e emenda invisível
- **Acentos convertidos para ASCII** ("Águas de Março" → "Aguas de Marco"), porque a fonte padrão do Adafruit GFX não tem acentos
- **Educado com a API**: trata `204` (nada tocando), `401` (token venceu), `429` com `Retry-After` e backoff exponencial em erros
- **TLS validado** com os certificados raiz do Spotify (sem `setInsecure()`)
- Suporte a **podcasts** (mostra o nome do show) e anúncios
- Rede numa **tarefa FreeRTOS no core 0**: a animação no core 1 não engasga durante o HTTPS

## 🧰 Hardware

| Componente | Qtd | Função |
|---|:---:|---|
| ESP32 DevKit (WROOM-32) | 1 | Wi-Fi, HTTPS, lógica e desenho |
| OLED SSD1306 128x64 I2C (0x3C) | 1 | Tela do player |
| Resistor 4,7 kΩ | 2 | Pull-up de SDA/SCL (opcional: muitos módulos já trazem) |
| Capacitor 100 nF | 1 | Desacoplamento da OLED (opcional, recomendado) |
| Cabo USB + fonte 5 V / 1 A | 1 | Alimentação |

## 🔌 Ligações

| ESP32 | OLED |
|---|---|
| 3V3 | VCC |
| GND | GND |
| GPIO21 | SDA |
| GPIO22 | SCL |

O esquemático completo, com módulos separados e passo a passo de montagem, está em [`Esquemático/spotify_mini_player.asc`](Esquemático/spotify_mini_player.asc) (abre e simula no **LTspice**; os símbolos `.asy` e o `modelos_simulacao.lib` estão na mesma pasta).

## 🚀 Começar

**1. Crie o app no Spotify**

1. Entre no [Spotify Developer Dashboard](https://developer.spotify.com/dashboard) e clique em **Create app**.
2. Em **Redirect URIs** coloque exatamente `http://127.0.0.1:8888/callback` (o Spotify não aceita mais `localhost`).
3. Marque **Web API** e salve. Em **Settings** copie o **Client ID** e o **Client Secret**.

**2. Gere o refresh token no PC** (Python 3.8+, sem dependências):

```powershell
$env:SPOTIFY_CLIENT_ID="seu-client-id"
$env:SPOTIFY_CLIENT_SECRET="seu-client-secret"
python tools/spotify_auth.py
```

O navegador abre na tela de consentimento (escopos `user-read-currently-playing` e `user-read-playback-state`); depois de autorizar, o terminal imprime o `refresh_token`. As credenciais ficam só nas variáveis de ambiente, nunca no código.

**3. Grave o firmware**

1. Copie `sketch_spotify_mini_player/secrets_example.h` para `secrets.h` (ele é ignorado pelo Git) e preencha Wi-Fi, Client ID, Client Secret e refresh token.
2. No Arduino IDE: placa **ESP32 Dev Module** (core esp32 **3.x**) e as bibliotecas **Adafruit SSD1306**, **Adafruit GFX** e **ArduinoJson 7** (versões fixadas em [`sketch.yaml`](sketch_spotify_mini_player/sketch.yaml)).
3. Compile, grave e dê play em qualquer dispositivo da sua conta.

Pelo terminal, com `arduino-cli`:

```powershell
arduino-cli compile --profile ci sketch_spotify_mini_player
```

## 🧠 Como funciona

```
 ┌───────────── core 0: tarefaRede ─────────────┐     ┌──── core 1: loop() ────┐
 │ token.precisaRenovar()? ─► POST /api/token   │     │ a cada 40 ms:          │
 │ agendador.devePollar()? ─► GET currently-... │ ──► │  copia o estado (mutex)│
 │   200 → parser em stream (filtro ArduinoJson)│     │  scroll + barra        │
 │   204 → "nada tocando"   401 → renova token  │     │  interpolada + tempos  │
 │   429 → espera Retry-After   erro → backoff  │     └────────────────────────┘
 └──────────────────────────────────────────────┘
```

Toda a lógica de decisão está em módulos **C++ puro, sem `Arduino.h`**, com o tempo entrando como parâmetro. O `.ino` só cuida de Wi-Fi, HTTPS e desenho:

| Módulo | Responsabilidade |
|---|---|
| [`spotify_parser`](sketch_spotify_mini_player/spotify_parser.h) | Filtro ArduinoJson e extração de título, artistas, álbum, progresso e tipo (música/podcast/anúncio) direto do stream |
| [`token`](sketch_spotify_mini_player/token.h) | Validade do `access_token`, renovação aos ~55 min, backoff de falha, `invalid_grant`, Basic auth e corpo do POST |
| [`agendador`](sketch_spotify_mini_player/agendador.h) | Intervalo de 3 s, 204 mais folgado, `Retry-After` do 429 e backoff exponencial (5 s → 2 min) |
| [`progresso`](sketch_spotify_mini_player/progresso.h) | Interpolação da barra entre polls, à prova de overflow do `millis()` |
| [`scroll`](sketch_spotify_mini_player/scroll.h) | Letreiro horizontal com pausa e emenda |
| [`utf8_ascii`](sketch_spotify_mini_player/utf8_ascii.h) | Decodificação UTF-8 e transliteração de acentos/pontuação tipográfica |
| [`formatacao`](sketch_spotify_mini_player/formatacao.h) | `m:ss` e `h:mm:ss` (podcasts longos) |

## 🧪 Testes

A lógica é testada no PC, sem placa: **71 testes Unity** em C++ (com fixtures no formato real da resposta da API em [`tests/fixtures/`](tests/fixtures/)) e **21 testes pytest** para o script de autorização (HTTP do Spotify mockado, servidor de callback real em porta efêmera).

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
pip install -r tests/python/requirements.txt
pytest -q tests/python
```

O CI ([GitHub Actions](.github/workflows/ci.yml)) roda as duas suítes e compila o firmware para ESP32 com `arduino-cli` em todo push e pull request.

## 🗺️ Status

- [x] Firmware, script de autorização, testes automatizados, esquemático e documentação
- [ ] Criar o app no Spotify Developer Dashboard e gerar o refresh token
- [ ] Montagem do circuito com base no esquemático LTspice
- [ ] Teste manual na placa (incluindo queda de Wi-Fi e 1 h ligado para conferir a renovação do token e o heap)

## 👤 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Projeto #17 do roadmap ESP32 Projects · Spotify é marca da Spotify AB; projeto pessoal sem afiliação.

</div>
