# Cores Libretro do Fofita

**Atualização de builds integrados:** o ZIP de desenvolvimento contém apenas o FCEUmm (NES), compilado na CI. Os 14 sistemas estão registrados, mas os demais cores são instalados localmente. Ao extrair um novo build em outra pasta, copie as DLLs previamente verificadas da pasta `cores/` da instalação anterior diretamente para a nova `cores/`, sem substituir o FCEUmm fornecido. Preserve sua biblioteca `roms/`, preferências e saves; não apague a instalação anterior até verificar a atualização. O menu só mostra sistemas com core instalado e não ocultados pelo usuário. Em Configurações, use Restaurar consoles ocultos se necessário. No Windows, os caminhos locais são resolvidos a partir da pasta de Fofita.exe, inclusive quando aberto por um atalho.

A pasta contém somente cores cujas licenças e distribuições foram verificadas. Nunca inclua ROMs, arquivos de BIOS proprietários, senhas ou tokens do RetroAchievements.

## Cores configurados

| Sistema | DLL Windows esperada | Situação |
| --- | --- | --- |
| NES | `fceumm_libretro.dll` | Já presente no projeto |
| Game Boy | `gambatte_libretro.dll` | Precisa ser instalada e testada |
| Game Boy Color | `gambatte_libretro.dll` | Usa a mesma DLL do Game Boy |

### Gambatte — como instalar para testar no Windows

1. Obtenha a compilação **Libretro Windows x86_64** do Gambatte por um canal oficial do projeto Libretro/RetroArch, de acordo com as condições de licença.
2. Confira a origem e compatibilidade da DLL. Copie-a para `cores/gambatte_libretro.dll` ao lado do aplicativo.
3. Coloque ROMs de teste que você pode usar legalmente nas pastas `roms/gb` e `roms/gbc` (crie-as se estiverem ausentes).
4. Reinicie o Fofita após instalar a DLL e colocar as ROMs.
5. Teste abrir, executar, controlar e retornar ao menu nos dois sistemas.

Não renomeie `retroarch.exe` como core: o Fofita precisa da **DLL do core Libretro**, não do programa RetroArch.

### Considerações de licença

Gambatte usa **GPLv2** segundo a documentação oficial. Antes de distribuir a DLL junto do Fofita, documentar a versão exata, licença, origem do código-fonte correspondente e obrigações de distribuição. Essa etapa não é atendida automaticamente por apenas adicionar uma DLL.

- [Documentação oficial Gambatte](https://docs.libretro.com/library/gambatte/)
- [Repositório da implementação Libretro](https://github.com/libretro/gambatte-libretro)

O painel exibe os consoles com pelo menos um core instalado, de acordo com suas preferências de visibilidade. O pacote inclui o core do NES. Para os demais cores, coloque as DLLs diretamente em `cores/`, ao lado do README, mesmo se o ZIP vier com uma pasta intermediária.

## B1.3 — GBA (preparação)

Caminho previsto: `cores/mgba_libretro.dll`; ROMs legais em `roms/gba`. Fonte: https://github.com/mgba-emu/mgba (MPL 2.0 principal); canal de binários: https://buildbot.libretro.com/nightly/windows/x86_64/latest/ . O canal de distribuição indicado pelo projeto é oficial (Libretro Buildbot); a versão/commit de compilação, confirmação independente dos bytes, dependências transitivas e análise antimalware continuam pendentes. Não incluir a DLL no Git nem executar antes da triagem. O cadastro não equivale a suporte validado. Cards digitais devem permitir uso sem molde físico; validação da UI pendente.

Roadmap aprovado: B1.3 GBA, B1.4 SNES, B1.5 N64, B1.6 DS; depois multiplayer local, comunicação entre consoles e netplay.

### B1.3 — evidência de inspeção do candidato mGBA (04/12/2026)

- Arquivo recebido: mgba_libretro.dll.zip; SHA-256 `6dda031e7ef12cd3fe1e25823894cbbf0f8f3f38e38ead35ab57a57dc25e9c61`.
- Única entrada: mgba_libretro.dll, 3045973 bytes; SHA-256 `4c05d105568e23fa55b3571ac7716364b7fb0d5017912e551d27b5eb24300992`.
- Inspeção local sem executar: PE32+ x86-64; imports diretos KERNEL32.dll, msvcrt.dll, ole32.dll, SHELL32.dll, SHLWAPI.dll. Exports retro_api_version, retro_get_system_info e retro_unload_game presentes. Não verifica comportamento, dependências dinâmicas nem valor de retorno da API.
- Origem declarada: buildbot Libretro nightly; commit, versão exata e vínculo independente entre artefato e código-fonte ainda não comprovados. MPL 2.0 principal; avisos e licenças de componentes pendentes. Sem scanner antimalware disponível no ambiente de inspeção. Não executar ou distribuir este candidato até concluir triagem. A falta do commit de compilação não invalida o canal oficial informado pela mantenedora; não exigir recompilação apenas por essa lacuna para testes locais, após triagem de segurança.
- CI do cadastro e endurecimento do loader concluídas com sucesso (47167142945 e 47207498492); CI mais recente 47384063538 aprovada, sem comprovar emulação GBA. Validação real de vídeo, áudio, entradas, SRAM, três estados, suspensão, retorno e regressões pendente.

### B1.3 — protocolo de teste local Windows

Usar o artefato de desenvolvimento da CI 47384063538 (ou sucessor aprovado). O ZIP original foi obtido pela mantenedora do link oficial https://buildbot.libretro.com/nightly/windows/x86_64/latest/mgba_libretro.dll.zip indicado no planejamento; o endereço nightly é mutável e não autentica retroativamente os bytes. Preservar o ZIP. Antes de copiar a DLL para cores/, verificar o SHA-256 registrado acima com Get-FileHash -Algorithm SHA256 e executar análise antimalware atualizada no Windows (Microsoft Defender, sem exclusões). Registrar data, versão das assinaturas e resultado; detecção ou erro de análise bloqueia execução. Não enviar amostra a terceiros sem autorização. Após resultado aceitável, instalar somente na cópia local de desenvolvimento, sem commit da DLL ou distribuição do pacote. Usar perfil/dados de teste e ROM legal em roms/gba/. Validar abertura, card digital sem molde, vídeo 240x160, áudio, entradas, SRAM após reinício, três slots, suspensão/retomada, troca de jogo e regressões NES/GB/GBC. Registrar resultados e falhas; não declarar emulação aprovada antes dos testes. Distribuição pública permanece bloqueada até revisão de licenças, avisos, dependências, procedência e segurança.

## B1.4 — SNES (preparação paralela, sem concluir B1.3)

Caminho previsto: cores/bsnes_libretro.dll; ROMs legais em roms/snes (.sfc, .smc). Canal oficial indicado: https://buildbot.libretro.com/nightly/windows/x86_64/latest/bsnes_libretro.dll.zip ; fonte: https://github.com/libretro/bsnes ; licença principal GPLv3, compatibilidade da distribuição e licenças transitivas pendentes. Arquivo recebido inspecionado sem execução em 04/12/2026: ZIP íntegro (unzip -t), SHA-256 c7f19c89c319a3396ff691655366d82e5bd24ec646d2742bbb0d0ed1b5738b08; DLL SHA-256 1148e1e2c6bea2c2449748bba86863a4453264b30e7292a0ba80da0bcc72956e; PE32+ x86-64, imports diretos KERNEL32.dll e msvcrt.dll; exports retro_api_version, retro_get_system_info, retro_load_game, retro_run, retro_serialize, retro_serialize_size e retro_unload_game presentes (objdump). Não confirma comportamento, versão da ABI ou dependências dinâmicas. Commit de origem e autenticação independente dos bytes pendentes. Não executar antes de análise antimalware; não publicar DLL. Aplicar protocolo local B1.3 adaptado ao SNES; testar resolução variável, áudio, controles, SRAM, três slots, suspensão, cards e regressões. Multiplayer não implementado.

## B1.5 — N64 (preparação, sem concluir B1.3/B1.4)

Caminho: cores/n64emu_libretro.dll; ROMs legais em roms/n64 (.z64, .n64, .v64). Não ampliar para arquivos arcade, iQue ou compactados nesta etapa. Fonte: https://github.com/mlcodewerks/n64emu ; canal indicado: https://buildbot.libretro.com/nightly/windows/x86_64/latest/n64emu_libretro.dll.zip . Arquivo recebido como DLL avulsa, sem ZIP original; SHA-256 calculado em 04/12/2026: fe10e08cc301e924d420b89005506c5b1e808b0588d003ee279c6f4543987ed0, 25653356 bytes. file/objdump: PE32+ x86-64, imports diretos KERNEL32.dll e msvcrt.dll; exports retro_api_version, retro_load_game, retro_run, retro_unload_game, retro_serialize, retro_serialize_size e retro_set_controller_port_device presentes. Sem execução, sem comprovação independente da versão ou dos bytes. LICENSE upstream BSD 3-Clause; README declara base de dados MiSTer GPL-3.0 compilada e componentes derivados de outros projetos. Revisar código/licenças do snapshot efetivo e implicações da distribuição; não assumir licença exclusivamente BSD. Antimalware pendente.

README upstream descreve renderizador SoftRDP, JIT e quatro portas/opções de acessórios. O frontend atual aceita apenas port 0, RETRO_DEVICE_JOYPAD e oito ações; analógico convertido em direcional. Antes do aceite, implementar e testar L/R, X/Y conforme sistema, eixo analógico nativo, mapeamento de C/Z e capacidades por core; revisar geometria, áudio, memória e persistência. Não habilitar rede, rumble ou multiplayer nesta mudança. Nenhuma DLL publicada.

## B1.6 — Nintendo DS (preparação)

Caminho: cores/melondsds_libretro.dll; ROMs legais em roms/nds (.nds somente nesta etapa). Fonte/release: https://github.com/JesseTG/melonds-ds/releases/tag/v1.4.0 . ZIP recebido melondsds_libretro-win32-x86_64-Release.zip, SHA-256 f03af0318fee91a83880f438b369a1368fea6b5c1524a09dde849ca8fa68603f, corresponde ao digest oficial previamente consultado. Reinspeção 04/12/2026: unzip -t sem erros, DLL 9670091 bytes, SHA-256 c7e6b58c667075a2a9868f2c3ba7a98e24200410a6da3051a7c555f1f0eef8ef; file/objdump PE32+ x86-64, imports IPHLPAPI.DLL, KERNEL32.dll, msvcrt.dll, WS2_32.dll; exports retro_api_version, retro_load_game, retro_run, retro_serialize, retro_set_controller_port_device, retro_unload_game presentes. ZIP contém melondsds-LICENSE.txt e melondsds_libretro.info (1.4.0, GPLv3+). Revisão integral de licenças transitivas e compatibilidade de distribuição pendente. Sem execução ou scanner antimalware.

O .info anuncia opções v2, layouts de tela, renderização OpenGL, microfone opcional, Wi-Fi, saves e savestates. O frontend atual não implementa callbacks de opções, renderização hardware nem touchscreen. Antes do aceite validar modo software e negociação real de callbacks, dimensões e proporção das duas telas, mapeamento de toque considerando área renderizada, controles X/Y/L/R, áudio, SRAM, três slots, suspensão e regressões. Não ampliar extensões para DSi ou subsistemas, não habilitar microfone/rede/JIT opcional deliberadamente; confirmar defaults do core antes de executar. Imports de rede não provam tráfego, tampouco garantem ausência de tráfego; testar isolamento e comportamento. Nenhuma BIOS proprietária ou DLL adicionada. Antimalware e testes reais pendentes.

## Cores cadastrados para Windows x64

Os arquivos DLL são instalados em `cores/`, diretamente ao lado deste README. Em **Menu rápido → Configuracoes do console**, selecione o emulador principal ou alternativo entre os instalados. A preferência é salva por console e vale na próxima abertura do jogo. A partida pausada pode ser retomada no core atual. Quando a preferência está ausente ou a DLL escolhida está indisponível, o Fofita procura na ordem principal, alternativo e legado. Cada implementação tem seus próprios saves e estados.

| Sistema | Pasta de ROMs | DLL principal | Alternativa |
| --- | --- | --- | --- |
| Atari 2600 | `roms/atari2600` | `stella_libretro.dll` | |
| NES | `roms/nes` | `fceumm_libretro.dll` | `nestopia_libretro.dll` |
| SNES | `roms/snes` | `snes9x_libretro.dll` | `snes9x2005_libretro.dll` |
| GB / GBC | `roms/gb` e `roms/gbc` | `gambatte_libretro.dll` | `sameboy_libretro.dll` |
| GBA | `roms/gba` | `mgba_libretro.dll` | `gpsp_libretro.dll` |
| Nintendo 64 | `roms/n64` | `mupen64plus_next_libretro.dll` | |
| Nintendo DS | `roms/nds` | `melondsds_libretro.dll` | |
| Master System | `roms/sms` | `genesis_plus_gx_libretro.dll` | |
| Game Gear | `roms/gamegear` | `genesis_plus_gx_libretro.dll` | |
| Mega Drive | `roms/genesis` | `genesis_plus_gx_libretro.dll` | `picodrive_libretro.dll` |
| PlayStation 1 | `roms/ps1` | `pcsx_rearmed_libretro.dll` | |
| PSP | `roms/psp` | `ppsspp_libretro.dll` | |
| Dreamcast | `roms/dreamcast` | `flycast_libretro.dll` | |

As instalações anteriores de bsnes e n64emu continuam reconhecidas como opções legadas para SNES e N64. As etapas acima desta seção documentam os candidatos daqueles testes. Para os novos candidatos, consulte o [catálogo Libretro](https://docs.libretro.com/guides/core-list/) e o [Buildbot Windows x64](https://buildbot.libretro.com/nightly/windows/x86_64/latest/). Genesis Plus GX, PicoDrive e as duas versões Snes9x têm restrições de uso comercial no [resumo de licenças](https://docs.libretro.com/development/licenses/). O frontend recebe quadros de software e aceita cores que negociem OpenGL de desktop. Modos Vulkan, Direct3D ou OpenGL ES dos cores ficam indisponíveis. Testes em Windows com Mupen64Plus-Next, PPSSPP e Flycast ainda precisam confirmar inicialização, vídeo, desempenho e requisitos de firmware ou assets.
