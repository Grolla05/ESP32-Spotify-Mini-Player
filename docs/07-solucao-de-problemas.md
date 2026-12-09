# 07 — Solução de problemas

| Sintoma | Causa provável | Solução |
| --- | --- | --- |
| Tela preta, Serial diz `OLED nao encontrada` | SDA/SCL trocados, OLED sem alimentação ou endereço 0x3D | Confira GPIO21 = SDA, GPIO22 = SCL, VCC no 3V3; se o módulo for 0x3D, mude `OLED_ENDERECO` |
| Fica em *Conectando Wi-Fi...* | Rede 5 GHz, senha errada ou sinal fraco | Use rede 2,4 GHz e confira `WIFI_SSID`/`WIFI_SENHA` |
| `INVALID_CLIENT: Invalid redirect URI` no navegador | Redirect URI do Dashboard diferente | Cadastre exatamente `http://127.0.0.1:8888/callback` |
| Script diz `Defina as variáveis de ambiente` | Variáveis não definidas nesta janela do terminal | Rode os `$env:...=` na mesma janela do PowerShell |
| Script diz `Address already in use` | Porta 8888 ocupada | Feche o outro programa que usa a 8888 |
| Tela *Token recusado: invalid_grant* | Refresh token revogado ou copiado errado | Rode `tools/spotify_auth.py` de novo e atualize o `secrets.h` |
| Tela *Token recusado: invalid_client* | Client ID ou Secret errados | Copie de novo do Dashboard |
| *Erro na API: HTTP -1* repetido | Falha de TLS (CA trocada) ou sem internet | Veja o Serial; se for TLS, atualize `certificados.h` com a CA atual (`openssl s_client -showcerts`) |
| *Erro na API: HTTP 403* | Conta não liberada no app em modo de desenvolvimento | No Dashboard → *User Management*, adicione o e-mail da sua conta |
| `429` no canto da tela | Rate limit do Spotify | Nada a fazer: o firmware espera o `Retry-After` sozinho |
| Sempre *Nada tocando* | Sessão privada ou dispositivo sem conexão | Desative a sessão privada; dê play de novo |
| Placa reinicia no meio do HTTPS (`Brownout detector`) | Fonte fraca | Use fonte de 1 A e cabo USB curto |
| Acentos aparecem como `?` | Caractere fora da tabela de transliteração | Adicione o code point em `utf8_ascii.cpp` (e um teste) |
