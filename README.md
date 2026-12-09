<div align="center">

<img src="docs/prints/esquematico.png" alt="Esquemático do Spotify Mini-Player" width="720">

# Spotify Mini-Player OLED

**O que está tocando no seu Spotify, numa telinha OLED em cima da mesa: ESP32 com OAuth2, HTTPS em stream e FreeRTOS.**

[![CI](https://github.com/Grolla05/ESP32-Spotify-Mini-Player/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Spotify-Mini-Player/actions/workflows/ci.yml)
![ESP32](https://img.shields.io/badge/placa-ESP32-red)
![Arduino](https://img.shields.io/badge/framework-Arduino%20(C%2B%2B)-teal)
![LTspice](https://img.shields.io/badge/esquem%C3%A1tico-LTspice-blue)
[![Licença MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-green)](LICENSE)

[**🔌 Esquemático**](Esquemático/spotify_mini_player.asc) · [**📖 Documentação**](docs/README.md) · [**🛠️ Guia de montagem**](docs/02-guia-de-montagem.md)

</div>

---

## 👋 Bem-vindo

O **Spotify Mini-Player** é um "Now Playing" de mesa: um ESP32 consulta a Web API do Spotify a cada 3 segundos e mostra numa OLED 128x64 o título da música, os artistas, o álbum, play/pause e uma barra de progresso que anda lisinha. Funciona com qualquer dispositivo tocando na sua conta. Ele explora o Wi-Fi com **HTTPS validado**, os **dois núcleos** do ESP32 (rede num, animação no outro) e é o projeto #17 do roadmap **ESP32 Projects**.

## 📸 Telas

| Esquemático (LTspice) | Tocando (título com scroll) |
| :---: | :---: |
| ![Esquemático](docs/prints/esquematico.png) | ![Tela tocando](docs/prints/oled_tocando.png) |
| **Podcast pausado** | **Nada tocando** |
| ![Podcast pausado](docs/prints/oled_podcast_pausado.png) | ![Nada tocando](docs/prints/oled_nada_tocando.png) |

> Todos os prints estão em [docs/prints/](docs/prints/). As telas da OLED são ilustrações geradas por [`tools/oled_preview.py`](tools/oled_preview.py) com o mesmo layout do firmware. Fotos da montagem real ficam em [circuit_images/](circuit_images/) (pendente).

## ✨ Destaques

- **Login uma vez só**: [`tools/spotify_auth.py`](tools/spotify_auth.py) faz o OAuth2 *Authorization Code* no PC; o ESP32 troca o `refresh_token` por `access_token` e renova aos ~55 min
- Resposta de 10–20 KB lida direto do `http.getStream()` com **filtro ArduinoJson**, para caber na RAM
- **Barra de progresso interpolada** entre os polls e **scroll horizontal** de títulos longos
- Acentos viram ASCII (`Águas de Março` → `Aguas de Marco`), porque a fonte do GFX não tem acentos
- Educado com a API: `204` nada tocando, `401` renova o token, `429` respeita o `Retry-After`, erros com backoff
- **92 testes automatizados** (71 Unity + 21 pytest) e CI que compila o firmware a cada push

## 🚀 Começar

**Montar:** são só quatro fios entre o ESP32 e a OLED; o passo a passo está em [docs/02-guia-de-montagem.md](docs/02-guia-de-montagem.md).

**Gravar:** crie o app no Spotify e gere o refresh token com `python tools/spotify_auth.py` ([como](docs/05-build-e-ambiente.md#1-criar-o-app-no-spotify)). Depois copie `sketch_spotify_mini_player/secrets_example.h` para `secrets.h`, abra `sketch_spotify_mini_player/sketch_spotify_mini_player.ino` no Arduino IDE (placa *ESP32 Dev Module*, core 3.x) e envie. Bibliotecas e versões em [docs/05-build-e-ambiente.md](docs/05-build-e-ambiente.md).

**Testar no PC:** `make -C tests` (Linux/CI) ou `mingw32-make -C tests` (Windows/MSYS2), e `pytest -q tests/python`.

## 📚 Documentação

Toda a parte técnica está em [**docs/**](docs/README.md): [visão geral](docs/01-visao-geral.md), [guia de montagem](docs/02-guia-de-montagem.md), [hardware e esquemático](docs/03-hardware-e-esquematico.md), [arquitetura do firmware](docs/04-arquitetura.md), [build e ambiente](docs/05-build-e-ambiente.md), [testes](docs/06-testes.md), [solução de problemas](docs/07-solucao-de-problemas.md) e [como contribuir](docs/09-contribuindo.md).

## 👥 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Parte do portfólio **ESP32 Projects** · Spotify é marca da Spotify AB; projeto pessoal sem afiliação · [Licença MIT](LICENSE)

</div>
