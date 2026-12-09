# 09 — Contribuindo

## Fluxo

1. Crie uma branch a partir de `main` (`feat/...`, `fix/...`, `docs/...`).
2. Faça a mudança. Lógica nova vai para `.h/.cpp` puros com teste; o `.ino` só chama.
3. Rode `make -C tests` (ou `mingw32-make -C tests`) e `pytest -q tests/python` e deixe verde.
4. Abra um pull request: o [template](../.github/PULL_REQUEST_TEMPLATE.md) já vem com as seções **Resumo**, **Tipo**, **Como testar** e o checklist.
5. O CI precisa ficar verde (testes + compilação do firmware) antes do merge.

## Checklist do PR

- [ ] `make -C tests` e `pytest` passam
- [ ] Sketch compila (CI verde)
- [ ] Testado na placa real (descreva como)
- [ ] Esquemático `.asc` atualizado se mudou hardware (e `docs/prints/esquematico.png` regenerado)
- [ ] Telas da OLED mudaram? Atualize `tools/oled_preview.py` e regenere os PNGs
- [ ] README/docs atualizados
- [ ] `secrets.h` **não** versionado; nenhuma credencial em código ou teste
- [ ] Fotos em `circuit_images/` se aplicável

## Convenções

- Código, comentários e documentação em **pt-BR**.
- Sem `delay()` com rede ativa; agende com `millis()` (ou `vTaskDelay` dentro da tarefa de rede).
- Nunca use `setInsecure()`: valide o TLS com as CAs de `certificados.h`.
- Respeite a API: não diminua o intervalo de 3 s nem ignore o `Retry-After`.
- Não use `HEX`, `DEC`, `BIN` etc. como nome de variável: são macros do Arduino.
