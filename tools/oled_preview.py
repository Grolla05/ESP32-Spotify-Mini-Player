#!/usr/bin/env python3
"""Gera PNGs ILUSTRATIVOS das telas da OLED (128x64) para a documentação.

Reproduz o layout de `desenhar()` do firmware (mesmas posições em pixels),
usando a fonte bitmap do Pillow (6 px de largura, como a fonte padrão do GFX).
Não é um print da placa: a fonte e alguns detalhes diferem um pouco.

Uso:  python tools/oled_preview.py   (gera docs/prints/oled_*.png)
"""
import os

from PIL import Image, ImageDraw, ImageFont

W, H = 128, 64
ZOOM = 5
BORDA = 24
COR_PIXEL = (120, 220, 255)   # OLED azul-ciano
COR_FUNDO = (8, 10, 16)
SAIDA = os.path.join(os.path.dirname(__file__), "..", "docs", "prints")
FONTE = ImageFont.load_default_imagefont()


def texto(img, x, y, s, tam=1):
    """Escreve `s` em (x, y); tam=2 dobra os pixels como setTextSize(2)."""
    if tam == 1:
        ImageDraw.Draw(img).text((x, y - 2), s, fill=1, font=FONTE)
        return
    larg = len(s) * 6
    tmp = Image.new("1", (larg, 11), 0)
    ImageDraw.Draw(tmp).text((0, 0), s, fill=1, font=FONTE)
    tmp = tmp.resize((larg * 2, 22), Image.NEAREST)
    img.paste(tmp, (x, y - 3), tmp)


def tela_faixa(titulo, artistas, album, decorrido, total, fracao, tocando, desloc=0, aviso=None):
    img = Image.new("1", (W, H), 0)
    d = ImageDraw.Draw(img)
    texto(img, -desloc, 0, titulo, 2)
    if desloc:                                   # 2ª cópia do letreiro
        texto(img, len(titulo) * 12 + 24 - desloc, 0, titulo, 2)
    texto(img, 0, 20, artistas)
    texto(img, 0, 31, album)
    if tocando:
        d.polygon([(0, 43), (0, 49), (5, 46)], fill=1)
    else:
        d.rectangle([0, 43, 1, 49], fill=1)
        d.rectangle([4, 43, 5, 49], fill=1)
    d.rectangle([10, 43, 127, 49], outline=1)
    cheio = int(114 * fracao)
    if cheio:
        d.rectangle([12, 45, 12 + cheio - 1, 47], fill=1)
    texto(img, 0, 56, decorrido)
    texto(img, W - len(total) * 6, 56, total)
    if aviso:
        texto(img, 52, 56, aviso)
    return img


def tela_mensagem(*linhas):
    img = Image.new("1", (W, H), 0)
    d = ImageDraw.Draw(img)
    texto(img, 0, 0, "Spotify Mini-Player")
    d.line([0, 10, W - 1, 10], fill=1)
    for i, l in enumerate(linhas):
        texto(img, 0, 20 + i * 10, l)
    return img


def salvar(img, nome):
    grande = img.resize((W * ZOOM, H * ZOOM), Image.NEAREST)
    rgb = Image.new("RGB", grande.size, COR_FUNDO)
    rgb.paste(Image.new("RGB", grande.size, COR_PIXEL), (0, 0), grande)
    quadro = Image.new("RGB", (rgb.width + 2 * BORDA, rgb.height + 2 * BORDA), (30, 30, 34))
    quadro.paste(rgb, (BORDA, BORDA))
    os.makedirs(SAIDA, exist_ok=True)
    caminho = os.path.join(SAIDA, nome)
    quadro.save(caminho)
    print(caminho)


if __name__ == "__main__":
    salvar(tela_faixa("Aguas de Marco", "Elis Regina, Antonio Carlos Jobim", "Elis & Tom",
                      "1:23", "3:32", 83 / 212, True, desloc=40), "oled_tocando.png")
    salvar(tela_faixa("#412 - Fisica quantica explicada", "Ciencia Sem Fim", "Ciencia Sem Fim",
                      "1:02:05", "1:30:00", 3725 / 5400, False), "oled_podcast_pausado.png")
    salvar(tela_mensagem("Nada tocando agora.", "", "Da o play no app :)"), "oled_nada_tocando.png")
