# 02 — Guia de montagem

## Peças

| Peça | Qtd | Observação |
| --- | :---: | --- |
| ESP32 DevKit (WROOM-32) | 1 | Qualquer DevKit de 30 ou 38 pinos |
| OLED SSD1306 128x64 I2C | 1 | Endereço 0x3C (o mais comum) |
| Resistor 4,7 kΩ | 2 | Opcional: pull-up de SDA/SCL (muitos módulos já trazem) |
| Capacitor cerâmico 100 nF | 1 | Opcional, recomendado: desacoplamento da OLED |
| Protoboard + jumpers | — | — |
| Cabo USB + fonte 5 V / 1 A | 1 | Wi-Fi + TLS tem picos acima de 300 mA |

## Passo a passo (siga o esquemático)

1. Encaixe o ESP32 na protoboard, deixando uma fileira livre de cada lado.
2. Ligue o **GND** do ESP32 no barramento azul (−) e o **3V3** no barramento vermelho (+).
3. OLED: **VCC** no barramento 3V3, **GND** no barramento GND.
4. OLED: **SDA** no **GPIO21** e **SCL** no **GPIO22**.
5. (Opcional) R1 4,7 kΩ entre SDA e 3V3; R2 4,7 kΩ entre SCL e 3V3.
6. (Recomendado) C1 100 nF entre VCC e GND da OLED, o mais perto possível dos pinos dela.
7. Ligue o cabo USB no ESP32.

## Ligações

| ESP32 | Componente |
| --- | --- |
| 3V3 | VCC da OLED, R1, R2, C1 (+) |
| GND | GND da OLED, C1 (−) |
| GPIO21 | SDA da OLED (e R1) |
| GPIO22 | SCL da OLED (e R2) |

## Checklist antes de ligar

- [ ] OLED no **3V3**, não no 5 V
- [ ] SDA e SCL não estão trocados (21 = SDA, 22 = SCL)
- [ ] Nenhum jumper encostando em pino vizinho
- [ ] `secrets.h` preenchido (Wi-Fi + credenciais do Spotify) antes de gravar
- [ ] Fonte de pelo menos 1 A (porta USB fraca causa reset no meio do HTTPS)
