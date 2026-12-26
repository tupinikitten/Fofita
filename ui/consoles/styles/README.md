# Pacotes pessoais de icones dos consoles

Em **Customizacao > Carrossel de consoles**, e possivel escolher um pacote de icones para a faixa superior.

Crie uma pasta com um nome de letras, numeros, `_` ou `-` (ate 32 caracteres), por exemplo `retro`:

```text
ui/consoles/styles/retro/
├── nes_icon.png
├── gb_icon.png
├── gbc_icon.png
└── psp_icon.png
```

Cada arquivo se chama `<id-do-console>_icon.png` e o ID precisa ser o definido pelo registro do console, por exemplo `nes`, `gb`, `gbc`, `gba`, `ps1`, `psp`, `nds`, `atari2600`. Para IDs adicionais, consulte `console_registry.c`.

**Nao e necessario incluir todos os consoles.** Um arquivo `nes_icon.png` ja basta para a Fofita reconhecer o pacote; qualquer console sem PNG proprio continua usando `ui/consoles/<id>_icon.png`, quando disponivel.

Recomendacao: PNG quadrado 512 x 512, com fundo transparente e margens semelhantes. A imagem e encaixada na caixa do console, sem distorcer. Para aplicar imagens adicionadas com o programa aberto, use **Atualizar pacotes** no submenu, depois selecione a pasta pelo nome.

Os pacotes de consoles sao independentes dos temas da sidebar em `ui/styles/`; os ajustes sao salvos em `fofita_menu.cfg`. Nao crie um novo console apenas adicionando um PNG: esta personalizacao altera somente a aparencia dos sistemas ja registrados, sem instalar cores nem mudar a emulacao.

A mesma tela tambem contem **Fundo do carrossel: Pilula / Somente icones** (pilula translucida com as teclas L1 e R1 nas pontas, padrao: Pilula) e **Consoles no topo: Mostrar / Ocultar**. Essa preferencia controla somente a visibilidade da faixa, nao o cadastro dos sistemas nem a integracao com o backend.

## Pacotes incluidos: linhas

Tres pacotes de icones de linha, com os 14 consoles registrados (`atari2600`, `nes`, `snes`, `gb`, `gbc`, `gba`, `n64`, `nds`, `sms`, `gamegear`, `genesis`, `ps1`, `psp`, `dreamcast`), todos recortados ate a borda do desenho e com traco engrossado para continuarem legiveis na caixa de 84 x 54 px do cabecalho:

| Pacote | Quando usar | Cores |
| --- | --- | --- |
| `linhas-colorful` | qualquer wallpaper | cor propria de cada console, com contorno fino (escuro nas cores claras, branco nas escuras) |
| `linhas-light` | wallpapers escuros | traco branco |
| `linhas-dark` | wallpapers claros | traco azul-escuro `#2b3558` |

Cores do `linhas-colorful`: atari2600 `#ad561b`, snes `#6d4b9c`, gb `#7a8d19`, genesis `#3f48cc`, gbc `#ecab16`, gba `#53589b`, nes `#e6e8dd`, n64 `#369d49`, nds `#d61716`; os demais ficam em tons neutros (dreamcast `#8e95ab`, psp `#c9cddb`, ps1 `#a7aab5`, sms `#6f7788`, gamegear `#b3ada0`).

Para usar: **Customizacao > Carrossel de consoles** e escolha o pacote (use **Atualizar pacotes** se o programa ja estava aberto). **Padrao** volta as artes oficiais de `ui/consoles/`. As artes sao da autoria da usuaria; os PNGs sao RGBA, no maximo 540 px no lado maior.

