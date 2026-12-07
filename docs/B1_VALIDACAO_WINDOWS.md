# B1.3–B1.6 — roteiro de validação local Windows

Base de referência: dbaec05, CI 47544600472 aprovada. Usar pacote desta branch ou sucessor aprovado, não executável de outra branch. Nenhum dos quatro cores foi validado em execução real.

## 1. Pré-condições

- Consultar cores/README.md para origens, hashes SHA-256 registrados, licenças e lacunas. Nightly mutável não autentica bytes antigos.
- Preservar candidatos originais; comparar hashes de ZIP e DLL, quando disponíveis, via PowerShell Get-FileHash -Algorithm SHA256. Divergência exige investigação, não atualização silenciosa do hash.
- Analisar arquivos com antimalware atualizado, sem exclusões, e registrar resultado/data/versão das assinaturas. Detecção ou erro bloqueia execução. Não restaurar quarentena nem enviar amostras externas sem autorização.
- Testar em conta/perfil de teste sem dados pessoais e com cópia de segurança dos saves. Preferir ambiente isolado sem rede e sem privilégios administrativos para executar os cores; não desativar proteção. DLL nativa não é sandbox.
- Instalar um candidato por vez somente após triagem aceitável. Não versionar ou redistribuir DLL, BIOS ou ROM. Usar homebrew de origem/licença verificadas ou cópia legal de teste. BIOS opcionais obtidas legalmente ficam no system/ do perfil SDL, não na pasta da ROM.

## 2. Instalação

| Console | DLL em cores/ | Pasta | Extensões |
| --- | --- | --- | --- |
| GBA | mgba_libretro.dll | roms/gba | .gba |
| SNES | snes9x_libretro.dll | roms/snes | .sfc .smc |
| N64 | mupen64plus_next_libretro.dll | roms/n64 | .z64 .n64 .v64 |
| DS | melondsds_libretro.dll | roms/nds | .nds |

Extrair o pacote em pasta nova; não executar a DLL avulsa. Reiniciar Fofita após instalar. Conferir consoles ocultos, cards digitais sem molde e ausência de jogos fictícios provenientes dos LEIA-ME.

## 3. Matriz (registrar P = passou, F = falhou, N/A = comprovadamente não suportado, ? = pendente)

| Caso | GBA | SNES | N64 | DS |
| --- | --- | --- | --- | --- |
| Triagem e hash | ? | ? | ? | ? |
| Console e ROM reconhecidos | ? | ? | ? | ? |
| Primeiro quadro / áudio | ? | ? | ? | ? |
| Jogar e controles | ? | ? | ? | ? |
| Menu rápido Tab/Guide e B/Esc | ? | ? | ? | ? |
| Pausa sem avanço/áudio e retomada | ? | ? | ? | ? |
| SRAM após fechar e reiniciar, se suportada | ? | ? | ? | ? |
| Três slots, confirmação de sobrescrita e carga | ? | ? | ? | ? |
| Cancelar troca, fechar e abrir outro jogo | ? | ? | ? | ? |
| Dez ciclos de abrir/fechar, observar RAM | ? | ? | ? | ? |

Registrar commit, CI, hash da DLL, versão do core se conhecida, SO, controle, identificador não pessoal do teste, duração, resultado, erro sanitizado. Não publicar ROM, caminho pessoal ou screenshots privados. Medir FPS/RAM/latência sem inventar limite de aceite antes do baseline.

## 4. Casos específicos

- GBA: 240x160, A/B, L/R, Start/Select, SRAM. SNES: resolução variável, A/B/X/Y/L/R; multiplayer ainda não implementado.
- N64: stick esquerdo, D-pad independente, C no stick direito, Z em LT, A/B/L/R; conferir mapeamento efetivo e registrar limitações de teclado/acessórios.
- DS: software, rede desativada e microfone silencioso negociados; verificar comportamento offline em ambiente isolado. Mouse na tela inferior e rejeição de barras/foco externo. Testar todos os layouts anunciados, redimensionar, cancelar sem aplicar, confirmar e retomar, reiniciar e conferir preferência. Conferir três temas e navegação por teclado/gamepad. Não assumir que política de opções impede acesso do código nativo à rede. Se negociação obrigatória falhar, não desativar gate; registrar opções anunciadas e investigar compatibilidade.
- Regressões NES, GB/GBC com cores previamente triados: entrada, vídeo, áudio, SRAM e slots, dashboard e quatro itens originais do menu.

## 5. Aceite

Registrar evidências separadas para cada core. CI verde não prova execução real nem segurança. Falha crítica bloqueia aceite; capacidade não suportada exige evidência. Multiplayer, distribuição pública, merge e port Switch não são autorizados por este roteiro. Revisão de licenças, dependências, procedência e antimalware permanece obrigatória.
