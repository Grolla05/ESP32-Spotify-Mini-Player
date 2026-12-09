# 03 — Hardware e esquemático

O esquemático está em [`Esquemático/spotify_mini_player.asc`](../Esquemático/spotify_mini_player.asc), com os símbolos `ESP32_SPOTIFY.asy` e `OLED_I2C.asy` e os modelos `modelos_simulacao.lib` na mesma pasta.

![Esquemático](prints/esquematico.png)

Rótulos iguais (`SDA`, `SCL`, `V33`, `+5V`) são o mesmo fio; o triângulo é o GND comum.

## Módulo 1 — Alimentação

`V1` (5 V) existe só para a simulação. Na bancada, o ESP32 é alimentado pelo USB. Use uma fonte de **1 A**: o rádio Wi-Fi durante o handshake TLS puxa picos acima de 300 mA, e uma porta USB fraca derruba a tensão e reinicia a placa (*brownout*).

## Módulo 2 — ESP32 DevKit

O símbolo mostra só os pinos usados: `VIN`, `3V3`, `GND`, `GPIO21` (SDA) e `GPIO22` (SCL). O regulador da própria placa gera os 3,3 V que alimentam a OLED. Nenhum outro GPIO é usado, então não há preocupação com pinos de *strapping* (0, 2, 12, 15) nem com o ADC2.

## Módulo 3 — OLED I2C

- **SSD1306 128x64**, endereço **0x3C**, barramento I2C a 400 kHz.
- **R1/R2 (4,7 kΩ)**: pull-ups do I2C. O barramento I2C só puxa as linhas para baixo; alguém precisa levá-las para cima. A maioria dos módulos já traz pull-ups de ~10 kΩ, por isso são opcionais. Com os dois em paralelo (10 kΩ ∥ 4,7 kΩ ≈ 3,2 kΩ) a corrente de nível baixo fica em 3,3 V / 3,2 kΩ ≈ 1 mA, bem abaixo dos 3 mA do padrão I2C.
- **C1 (100 nF)**: desacoplamento. A OLED gera internamente a alta tensão dos pixels com uma bomba de carga, que puxa corrente em pulsos; o capacitor colado no VCC entrega esses pulsos sem sujar o 3V3 do ESP32.

## Simular no LTspice

1. Abra o `.asc` no LTspice (os `.asy` e o `.lib` precisam estar na mesma pasta).
2. A diretiva `.op` já está no desenho: clique em **Run**.
3. O que observar: `V33` = 3,3 V; `SDA` e `SCL` em ~3,3 V (linhas em repouso puxadas pelos pull-ups); corrente de `V1` ≈ 100 mA (modelo médio do ESP32 com Wi-Fi).

Os modelos são simplificados e servem só para o esquema "fechar" e simular; não representam o comportamento real do I2C.

## Conferir o desenho sem o LTspice

```bash
python tools/asc_render.py "Esquemático/spotify_mini_player.asc" -o docs/prints/esquematico.png
```

O script desenha o esquemático em PNG e aponta fios diagonais, pontas soltas, textos sobrepostos e pontos fora da grade.
