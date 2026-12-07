# Fofita — Plano do Backend, Emulação e Segurança

> **Status em 02/12/2026:** B2.2 validada nos três slots; B3.1 implementada; B3.2/B3.3 com menu rápido, confirmação visual, temas integrados e miniaturas de savestate implementados em código Windows. Testes manuais de UI e compatibilidade Switch ainda pendentes.
> **Código de referência:** `feature/backend-foundation` (B2.2: `60ccdda`; início da B3.1: `0da3372`; B3.2/B3.3: commits posteriores). O status do build B3 deve ser verificado em GitHub Actions.
> **Origem do plano:** `feature/ui-views-linux-preview`, commit visual de referência `666f0aa` (19/11/2026).
> **Documento complementar:** [Plano do Frontend e Integração Git](https://github.com/tupinikitten/Fofita/blob/feature/ui-views-linux-preview/docs/PLANO_FRONTEND_E_INTEGRACAO_GIT.md).
> **Escopo deste arquivo:** requisitos e testes futuros; atualizar este plano não altera o executável nem constitui port para Switch.

## 1. Objetivo e limites

Evoluir o Fofita de um launcher com execução Libretro inicial para um frontend de emulação com mais sistemas, saves, savestates, cheats, configurações por core, overlays/frames, shaders e integração futura com RetroAchievements. A interface visual aprovada não deve ser reescrita por mudanças do backend.

**Situação do backend verificada na branch de referência (B2.2):**
- `game_session.c` já distingue `MENU`, `PLAYING`, `PAUSED` e outros estados; `game_session_set_paused()` existe, mas **a saída para o Dashboard ainda chama `game_session_stop()` e descarrega o core**.
- `libretro_core.c` executa cores Libretro no Windows; NES e GB/GBC têm caminhos definidos, com Gambatte compartilhado para GB/GBC quando a DLL está instalada.
- `save_manager.c` implementa SRAM persistente; nos testes informados, o salvamento interno parece funcionar, mas não equivale a uma validação completa de todos os cores.
- `state_store.c` mantém três slots por jogo/core, com verificações de compatibilidade e integridade, escrita protegida e backup `.bak`. O teste manual de salvar/carregar em três slots, sem sair da sessão, foi aprovado em 24/11/2026; persistência após reiniciar o aplicativo permanece como teste específico.
- `mini_frontend.c` usa F5 (salvar), F6 (próximo slot) e F8 (carregar). Esses atalhos são **provisórios**; ainda não existe seleção visual de slots nem menu rápido do jogo.
- Entrada e remapeamento básicos de teclado/gamepad existem, porém a combinação específica do futuro Switch ainda depende de validação na plataforma.
- Nenhum build Windows ou teste com SDL2 comprova funcionamento em Nintendo Switch; portabilidade e uso real de libnx/devkitPro são trabalho futuro.

## 2. Arquitetura por responsabilidades

```text
Interface (menu principal e menu rápido)
       |
       v
game_session / capacidades do jogo
       |
       +--> core_manager / plataforma (Windows ou Switch)
       |           |
       |           +--> libretro_core (callbacks, memória, áudio/vídeo)
       |
       +--> save_manager (SRAM, estados, backups)
       +--> cheat_manager (códigos e regras de compatibilidade)
       +--> game_video (composição, frames e filtros)
       +--> achievements_adapter (rcheevos rc_client)
                      |
                      +--> network_https (TLS, timeout, validação)
                      +--> credential_store (segredos por plataforma)
```

Separação obrigatória: o frontend **solicita ações** e exibe estados; o backend decide se uma capacidade está disponível e responde com sucesso/erro. Funcionalidades inexistentes no core devem ser desabilitadas sem travar o aplicativo.

## 3. Etapas de implementação

### B0 — Fundamentos e testes de regressão

- [ ] Criar `game_session.h/.c` com estados `MENU / STARTING / PLAYING / PAUSED / STOPPING / ERROR` e fluxo de retorno seguro.
- [ ] Introduzir uma estrutura consultável de capacidades: `can_save_state`, `can_cheat`, `has_sram`, `supports_disk`, `supports_achievements`, `supports_shaders` etc. Não confundir função existente com suporte real do core.
- [ ] Colocar logs e erros do Libretro atrás de funções próprias; evitar dados sensíveis nos logs futuros.
- [ ] Separar adaptador Windows (`LoadLibrary`) do caminho de carregamento para Switch/homebrew; verificar mecanismo de execução de cores na plataforma de destino antes de prometer suporte.
- [ ] Repetir testes: abrir Fofita, jogar NES, controles, áudio, retorno ao menu e execução repetida sem vazamento.

**Aceite:** mesmo comportamento do build aprovado; estrutura pronta para módulos novos, sem mudanças visuais.

### B1 — Ciclo de vida dos cores e expansão de consoles

- [ ] Implementar funções essenciais e opcionais do ciclo Libretro, descoberta das capacidades, informações de sistema e ambiente; consultar a API oficial antes de ativar cada callback.
- [ ] Implementar diretórios controlados de `system/BIOS`, `saves`, `states` e `cache`, com caminhos portáveis e validação de acesso.
- [ ] Respeitar o formato de conteúdo exigido pelo core (ROM em memória **ou caminho**, inclusive cores com `need_fullpath`); evitar carregar imagens grandes de disco inteiras em RAM.
- [ ] Expandir por lotes, exclusivamente dentro dos 14 sistemas da matriz B1 abaixo. Arcade está fora do escopo.
- [ ] Para cada sistema, registrar: core selecionado, extensões, BIOS necessárias, formato de conteúdo, limite de memória e desempenho medido.
- [ ] Auditar licença e distribuição de cada core e dependência; não incluir ROMs comerciais nem BIOS de terceiros sem autorização.

**Aceite:** cada console aparece como jogável apenas quando o core e os requisitos mínimos realmente estiverem disponíveis; testes com conteúdo livre/legal.

#### B1 — Escopo de sistemas e cores (decisão de 07/12/2026)

Matriz fornecida pela mantenedora. Os nomes principal/alternativo representam o planejamento, não a disponibilidade atual ou aprovação de licenças. Arcade não integra o escopo.

| Sistema | Core principal planejado | Alternativo planejado | Core cadastrado no backend |
| --- | --- | --- | --- |
| Atari 2600 | Stella | — | — |
| NES | FCEUmm | Nestopia UE | FCEUmm |
| SNES | Snes9x | Snes9x 2005 | bsnes |
| Game Boy | Gambatte | SameBoy | Gambatte |
| Game Boy Color | Gambatte | SameBoy | Gambatte |
| Game Boy Advance | mGBA | gpSP | mGBA |
| Nintendo 64 | Mupen64Plus-Next | Futuramente | n64emu |
| Nintendo DS | melonDS DS | Futuramente | melonDS DS |
| Master System | Genesis Plus GX | Futuramente | — |
| Game Gear | Genesis Plus GX | Futuramente | — |
| Mega Drive | Genesis Plus GX | PicoDrive | — |
| PlayStation 1 | PCSX ReARMed | Futuramente | — |
| PSP | PPSSPP | Futuramente | — |
| Dreamcast | Flycast | Futuramente | — |

Sete dos 14 sistemas têm caminho de core cadastrado. Os outros sete ainda precisam de integração. SNES e N64 têm divergências entre a matriz planejada e a implementação atual; não substituir automaticamente bsnes ou n64emu nem decidir sobre sua permanência sem revisão da mantenedora. Antes de adicionar cada core, verificar procedência, licença, requisitos, compatibilidade Windows/ARM64 e segurança.

**Resultados manuais informados pela mantenedora, build e86af20 / CI 47661186349:**
- SNES e GBA: áudio/vídeo aparentemente normais após correção AV.
- DS: áudio, vídeo e teclado aparentemente normais. Toque, layouts, SRAM, savestates e ciclos de sessão não confirmados neste relato.
- N64: atraso de áudio/vídeo persistente em cutscenes de Ocarina of Time. Avaliação definitiva de desempenho adiada para hardware Switch por decisão da mantenedora; não bloquear expansão dos outros sistemas por esse problema. Diagnóstico compartilhado pode ajudar a distinguir gargalo do frontend e do core. Não declarar N64 validado.
- Regressões e persistência dos saves ainda precisam de confirmação.

**Ativação/desativação:** preservar a configuração existente de ocultar/restaurar consoles em ui_menu.c (preferência por ID, filtro de cabeçalho, detecção de DLL). Ocultar console não equivale necessariamente a desinstalar, apagar ROM/saves ou desativar um core individual. Ao integrar alternativas, definir seleção e habilitação por core sem perder a preferência por sistema; impedir descarregamento de sessão ativa sem fechamento seguro. Testar persistência, restauração e ausência de regressões. Não carregar cores não selecionados apenas por estarem instalados.

### B2 — Salvamentos normais e savestates

- [ ] Persistir SRAM/memória de salvamento (`retro_get_memory_data` / `retro_get_memory_size`, quando aplicável), separadamente dos savestates.
- [ ] Adicionar `save_manager.h/.c` com caminhos por sistema, jogo, core e slot; gravação por arquivo temporário + renomeação, validação de tamanho e backup.
- [ ] Usar `retro_serialize_size`, `retro_serialize` e `retro_unserialize` somente quando o core permitir; expor incompatibilidade de estado/versão de core em vez de carregar às cegas.
- [ ] Testar: salvar, desligar, reiniciar, carregar, sair em segurança, falha de escrita e arquivo corrompido.
- [ ] Definir política de autosave opcional, sem assumir que todos os cores suportam serialização.

**Aceite:** um jogo de teste retoma corretamente a SRAM e três slots de estado podem ser gravados/abertos sem corromper arquivos anteriores.

### B3 — Jogo suspenso no Dashboard, menu rápido, slots visuais, controles e cheats

**Objetivo aprovado para planejamento (29/11/2026):** comportar-se como um launcher com **um jogo em andamento**, que possa ser pausado ao voltar ao Dashboard, retomado do mesmo instante ou fechado explicitamente. Manter SRAM e os três savestates como mecanismos distintos. Preservar o dashboard/carrossel e os estilos aprovados; a integração visual é coordenada com o frontend.

**Semântica obrigatória:**
- **Suspender:** manter DLL/core, ROM e estado em memória; interromper `retro_run` e áudio durante o Dashboard. **Não criar savestate automático** e **não chamar `retro_unload_game`/descarregar DLL**.
- **Retomar:** voltar ao mesmo jogo/instância sem `retro_load_game`, sem reiniciar o personagem ou zerar o slot atual; limpar pulsos de entrada e impedir áudio antigo ou comando preso.
- **Fechar jogo:** ação explícita (e confirmada quando puder descartar progresso), gravar SRAM com segurança, descarregar jogo/core, soltar recursos e liberar a sessão. Não apagar savestates existentes.
- **Savestate:** arquivo persistente manual, separado da suspensão e do save normal; os três slots continuam independentes por jogo/core. Ao encerrar o Fofita ou reiniciar o Switch, uma sessão só suspensa **não** poderá ser retomada em memória.

> **Implementação inicial em andamento:** código de suspensão/retomada adicionado ao Windows com identidade de sessão e pausa do áudio; depende de CI e teste manual. O fechamento provisório no Dashboard usa Delete no teclado ou Y no gamepad duas vezes em até seis segundos (Esc/B cancela). Isso não substitui o menu visual final da B3.2/B3.3.

#### B3.1 — Suspensão e retomada do jogo pelo Dashboard (backend primeiro)

- [ ] Separar **visibilidade de tela** (Dashboard / em jogo / menu rápido) de **estado do core** (playing / paused / closed). O estado `PAUSED` existente não pode implicar fechamento.
- [ ] Trocar a saída atual de `mini_frontend.c` que chama `game_session_stop()` por fluxo de suspensão que usa `game_session_set_paused(true)` ou contrato equivalente; `game_session_run_frame()` não deve executar frames enquanto pausado.
- [ ] Manter uma identidade de sessão consultável (core, caminho/ID da ROM e console) e um único jogo ativo/suspenso; não permitir iniciar outro core por cima da sessão existente.
- [ ] Pausar ou esvaziar a fila de áudio com segurança ao suspender, preservar/recuperar a textura do último frame ou redesenhar na retomada, e zerar entradas transitórias para evitar botões presos.
- [ ] Na retomada do mesmo jogo, reconfigurar a apresentação e áudio de forma reversível, reiniciar o polling de entrada e alterar o estado para `PLAYING` sem novo carregamento.
- [ ] Tratar falha ao pausar/retomar e fechamento da janela; sem perder controle do ciclo de vida nem deixar DLL ou arquivos abertos.

**Aceite B3.1:** entrar em Pokémon, caminhar, voltar ao Dashboard, navegar pelo carrossel e retornar ao mesmo Pokémon **na posição exata**, com jogo congelado enquanto o Dashboard está aberto, controles e som normais após retomar.

#### B3.2 — Continuar, fechar e trocar jogo pelo Dashboard

- [ ] Ao focar o cartucho/card suspenso, expor ações **Continuar jogando** e **Fechar jogo**; indicar visualmente `Em pausa`. O backend fornece a identidade da sessão, e não o contrário.
- [ ] **Fechar jogo** deve solicitar confirmação se houver risco de perder progresso não salvo; executar checkpoint de SRAM antes de descarregar; preservar arquivos `.srm`, `.fst` e `.bak` existentes.
- [ ] Se outro jogo for escolhido, pedir para fechar a sessão suspensa antes de iniciar o novo; **Cancelar** conserva a sessão original; não fazer troca silenciosa nem sobrescrever um slot.
- [ ] Se o jogo for fechado, a próxima abertura é um novo boot; retomar do ponto anterior só por SRAM do jogo ou savestate salvo explicitamente.
- [ ] Ao sair do aplicativo com um jogo suspenso, fechar o core com a mesma rotina segura de SRAM e liberação de recursos.

**Política inicial:** **apenas um jogo suspenso por vez**, especialmente para limitar RAM no Switch; múltiplas sessões e troca instantânea entre vários cores ficam fora da B3.

**Aceite B3.2:** continuar não recarrega ROM; fechar libera a sessão e mantém SRAM; abrir outro jogo exige decisão explícita; cancelar a troca mantém o primeiro jogo retomável.

#### B3.3 — Menu rápido e gerenciamento visual dos três slots (contrato backend + frontend)

- [ ] Prover lista de slots `1, 2, 3` diretamente, com informações consultáveis **vazio / salvo / incompatível / corrompido / erro**, sem depender de F6 cíclico para escolher qual carregar.
- [ ] Expor API de operações por **slot explícito** (ex.: `game_session_save_state(slot)`, `game_session_load_state(slot)` ou variantes compatíveis), sem exigir alterar um slot global compartilhado pela UI.
- [ ] Permitir que a UI ofereça **Salvar estado** e **Carregar estado** em telas diferentes; não habilitar **Carregar** para slot vazio/incompatível; pedir confirmação antes de sobrescrever um slot salvo.
- [ ] Oferecer metadados seguros quando disponíveis: data/hora a partir do arquivo e, futuramente, miniatura opcional. A miniatura não é pré-requisito para B3; não incluir dados de ROM em logs ou Git.
- [ ] Preservar verificações atuais de tamanho, fingerprint de core/ROM, checksum, escrita temporária e backup `.bak`; não carregar estados de jogo/core trocado ou arquivo inválido.
- [ ] Menu rápido durante o jogo: **Continuar**, **Salvar estado**, **Carregar estado**, **Controles/opções**, **Voltar ao Dashboard**; **Reiniciar jogo** pode ser adicionado com confirmação de perda de progresso.
- [ ] O menu rápido pausa o core e silencia áudio enquanto está aberto, mas **não equivale a encerrar**. Depois de salvar/carregar/continuar, restaurar os controles e o estado anterior. Mensagens de erro devem ser visíveis e específicas.
- [ ] F5/F6/F8 podem permanecer **temporariamente no Windows** para testes, mas a navegação principal no Switch deve funcionar inteiramente pelo controle e botões visuais.

**Controles propostos, não definidos como implementação:** no Windows, atalho dedicado e configurável para o menu rápido; no Switch, cogitar **ZL + ZR** como combinação configurável, após testes de colisão com os jogos e compatibilidade com libnx. O botão **HOME físico pertence ao sistema operacional do Switch**; suspender o aplicativo pelo HOME não abre automaticamente o Dashboard do Fofita nem garante persistência depois de encerrar o processo.

**Aceite B3.3:** no jogo, selecionar visualmente qualquer um dos três slots sem sequência de F6, salvar em um slot, carregar outro e receber indicação confiável de vazio, falha ou sucesso; nenhuma operação destrutiva ocorre sem confirmação.

#### B3.4 — Controles, integração e regressão (Windows antes de Switch)

- [ ] Definir os eventos/contratos entre `game_session`, `libretro_core`, `state_store`, `mini_frontend`, `ui_menu` e futuro `ui_quick_menu`; UI não deve chamar `retro_run` nem funções de serialização diretamente.
- [ ] Manter separação entre entrada do menu e do jogo; verificar teclas e gamepad remapeados, pulso rápido, foco, desconexão de controle e comandos reservados. Evoluir para múltiplos jogadores sem quebrar mapeamentos existentes.
- [ ] Provar ausência de frames/áudio de jogo durante pausa, ausência de vazamento de DLL/áudio/texturas em ciclos repetidos e estabilidade ao redimensionar ou sair do aplicativo suspenso.
- [ ] Revalidar SRAM de Pokémon/GB/GBC e jogo NES compatível, três slots `.fst`, persistência após **reiniciar aplicativo**, arquivos inválidos e cancelamento de fechamento/troca.
- [ ] Criar testes unitários de transições e testes integrados/manuais no Windows. Quando houver port Switch, testar em **hardware real**, inclusive portátil/dock, memória, sleep/resume pelo HOME e saída do aplicativo; CI Windows não substitui esses testes.
- [ ] Cheats permanecem um item **posterior** desta linha: criar `cheat_manager.h/.c` apenas para cores compatíveis e esconder opções indisponíveis. Quando RetroAchievements Hardcore for implementado, aplicar no backend os bloqueios de cheats/savestates e refletir isso no menu.

**Aceite B3.4:** todos os cenários de suspensão/retomada/fechamento passam no Windows sem regressões do dashboard, SRAM ou savestates; a experiência Switch somente será considerada validada após compilação específica e teste no console.

**Nota de arquitetura:** a mudança deve ser incremental; o contrato de pausa já existente é um ponto de partida, mas **não** equivale à implementação completa de suspensão no Dashboard. Nunca confundir `em_menu` (modo visual), `GAME_SESSION_PAUSED` (estado lógico) e `game_session_stop()` (liberação definitiva).

### B4 — Vídeo, escala, filtros, frames, overlays e shaders (futuro)

**Integração planejada:** o frontend expõe essas preferências em **Configurações > Vídeo do jogo** (subseção do menu Configurações), conforme F4 do [Plano do Frontend](https://github.com/tupinikitten/Fofita/blob/feature/ui-views-linux-preview/docs/PLANO_FRONTEND_E_INTEGRACAO_GIT.md). **Não desenvolver agora** nem modificar o dashboard aprovado durante B1/B2. Esta etapa deve começar quando a emulação e os salvamentos estiverem estáveis.

- [ ] Separar `game_video.h/.c` para apresentação do frame, aspect ratio, **integer scaling**, letterbox e composição.
- [ ] Corrigir a causa de borrado do vídeo nos portáteis GB/GBC: oferecer amostragem **nearest-neighbor (pixels nítidos)** ou **linear/bilinear (suave)**; não confundir interpolação do renderer com processamento interno do core.
- [ ] Oferecer escala inteira quando couber e ajuste livre com preservação da proporção; centralizar e preencher sobras com barras quando necessário.
- [ ] Manter a configuração inicial do NES e demais sistemas inalterada até validação explícita; filtros e perfis não devem ser aplicados silenciosamente.
- [ ] Implementar frames PNG e overlays simples (camadas decorativas sem alterar memória/execução do jogo) em subetapa posterior.
- [ ] Só depois estudar shaders/presets LCD clean, LCD authentic, grade LCD, CRT e correção de cores; distinguir filtro SDL2 de verdadeiro pipeline GPU e avaliar API compatível com Windows e futuramente Switch.
- [ ] Separar correção de cor/paletas (GB/GBC) e ghosting/mistura de quadros, sempre opcionais e conforme suporte do core.
- [ ] Expor capacidades e fallback seguros, sempre com opção **Sem filtro / Shader desligado**, e permitir restaurar padrões.
- [ ] Definir persistência global, por sistema ou por jogo com o frontend antes de implementar; medir tempo de frame, RAM e desempenho portátil/dock em hardware real.

**Aceite:** melhoria de nitidez é verificável em GB/GBC, preferências podem ser revertidas e efeitos não interferem no áudio, na taxa de quadros nem no visual já aprovado do NES.

## 4. RetroAchievements e segurança desde o desenho da arquitetura

Esta etapa pode ser implementada **depois** de B0–B3, mas os contratos e limites de segurança devem ser reservados desde agora.

### B5.1 — Escolha técnica e API correta

- Preferir a biblioteca C oficial **rcheevos**, especialmente a API `rc_client` para integração de emuladores. Travar em uma versão/release revisada; verificar licença, atualizações e integridade das dependências.
- **Atenção:** `rcheevos` não implementa HTTP/HTTPS. O Fofita precisa fornecer uma rotina de rede e entregar respostas/callbacks ao cliente.
- Não confundir **Web API** pública, **Connect API** de emuladores e o guia de aplicações *standalone*. Não embarcar uma API key geral do projeto dentro do executável.
- Seguir o login de `rc_client` com credenciais fornecidas pela pessoa e token de sessão/lembrança retornado pela integração. Não inventar OAuth2 disponível para essa finalidade.
- Implementar hash/identificação do jogo, mapa de leitura de memória por core/sistema, início/fim de sessão, eventos e notificações; falhas de conexão nunca devem impedir jogar offline.

### B5.2 — Transporte HTTPS e resistência a falhas

Criar `network_https.h/.c` como interface única de rede, independente do renderer e do menu.

**Requisitos de segurança mínimos:**
1. **Somente HTTPS** para autenticação e chamadas com tokens; validar certificado, cadeia de confiança e hostname. Não desabilitar verificação TLS, nem aceitar redirecionamento para HTTP.
2. Timeouts explícitos; cancelamento no logout/fechamento, retries limitados com backoff (não reenviar indefinidamente requisições sensíveis), limites de tamanho de resposta e tratamento de códigos HTTP.
3. `User-Agent` identificando Fofita, versão e plataforma conforme a documentação de `rc_client`.
4. Nunca registrar senha, token, cabeçalho de autorização ou URL com parâmetros secretos; sanitizar mensagens de erro, telemetria e logs de CI.
5. Tratar respostas externas como dados não confiáveis: validar tamanho, schema, limites de strings e URLs de imagens antes de carregar ou exibir.
6. Não bloquear o loop do jogo com chamadas de rede: execução assíncrona, callbacks com ciclo de vida definido e passagem segura para a thread principal.
7. Respeitar rate limits, cache com expiração e política de falha offline.

**Credenciais:** usar o gerenciador seguro do Windows quando disponível e avaliar mecanismo de armazenamento seguro na plataforma Switch/libnx antes de oferecer “lembrar de mim”. Se não houver proteção persistente adequada no ambiente homebrew, preferir **sessão em memória** e exigir novo login. Nunca salvar senha/token em `fofita_menu.cfg`, JSON de UI, screenshots, Git ou artifact.

**Ameaças previstas:** Wi-Fi hostil/MITM, arquivo de configuração roubado, logs vazando segredos, redirecionamento de domínio, respostas grandes/corrompidas, interrupção da conexão, sessão vencida e falha de energia durante escrita.

### B5.3 — Privacidade e regras de conquistas

- Login e conexão devem ser **opt-in**, com botão de desconexão e sessão claramente identificada.
- Mostrar de forma clara o que é enviado: identificação da conta, jogo em uso, eventos e status exigidos pelo serviço. Especificar retenção de cache local e mecanismo de limpeza.
- Não enviar arquivos de ROM, saves nem dados pessoais desnecessários.
- Exibir Softcore/Hardcore e restrições de cheats/savestates; não registrar conquistas indevidas e testar com modos seguros antes de ativar Hardcore.
- Considerar termos de uso, política de privacidade e atualização do cliente caso a API mude.

**Aceite de segurança antes do lançamento:** login/token testados com certificado inválido, falta de rede, timeout, token revogado, logout e troca de usuário; inspeção do repositório, binários e logs para ausência de segredos; teste de reconexão sem perda de progresso local.

## 5. Sequência sugerida de entregas

| Ordem | Entrega | Dependência | Teste mínimo |
| --- | --- | --- | --- |
| 1 | B0: sessão e capacidades | Build atual | NES + retorno ao menu |
| 2 | B1: abstração de core | B0 | NES e um novo sistema funcionando |
| 3 | B2: SRAM/savestates | B1 | reinício, slots e erros de I/O |
| 4 | B3.1: suspender/retomar no Dashboard | B2 + sessão existente | jogo mantém instante e áudio silencia |
| 5 | B3.2: continuar/fechar/trocar jogo | B3.1 + contrato com Dashboard | confirmação e liberação segura |
| 6 | B3.3: menu rápido e slots visuais | B2.2 + frontend | seleção direta, salvar/carregar, erros claros |
| 7 | B3.4: regressão/controles e Switch futuro | B3.1–B3.3 | Windows estável e testes de hardware separados |
| 8 | B4: vídeo/overlays | B1 | desempenho e fallback |
| 9 | B5: RetroAchievements + HTTPS | B0–B3 + rede multiplataforma | suíte de segurança e offline |

A sequência poderá mudar conforme compatibilidade dos cores; cada capacidade deve ser implementada incrementalmente, não como um pacote gigante.

## 6. Integração Git e proteção do build aprovado

- **Ponto de partida:** commit `666f0aa` — build Windows aprovado do menu; não sobrescrever essa referência.
- **Backend:** branch de trabalho `feature/backend-foundation`; contém a B2.2 (`60ccdda`) e este plano atualizado de B3. Mudanças prioritariamente em `game_session.*`, `libretro_core.*`, `input.*` e contratos com o menu.
- **Frontend:** branch `feature/ui-next` criada do mesmo ponto. Contratos em headers estáveis; evitar edições simultâneas em `mini_frontend.c` e `video_audio.c`.
- **Integração:** criar branch `integration/next` a partir da mesma base e integrar as frentes por PRs pequenos, depois de verificações de CI e testes manuais.
- **Release:** atualizar `main` somente depois de smoke tests da integração no Windows e, quando existir, build/teste Switch. Sem force push, sem apagar histórico e sem alterar o executável-base para implementar documentação.

Detalhes operacionais, comandos Git, conflitos e critérios conjuntos estão no [Plano do Frontend e Integração Git](https://github.com/tupinikitten/Fofita/blob/feature/ui-views-linux-preview/docs/PLANO_FRONTEND_E_INTEGRACAO_GIT.md).

### 6.1 — Revisão de divergências entre frontend e backend (etapa futura)

**Decisão de 07/12/2026:** realizar este levantamento após a conclusão da fase de desenvolvimento do backend em andamento, antes de integrar as frentes. O possível desatualizamento do frontend ainda não foi confirmado. Não iniciar a comparação nem o merge nesta etapa atual.

- [ ] Inventariar as branches existentes, respectivos commits de ponta, bases comuns e builds aprovados; considerar `feature/backend-foundation`, `feature/visual-engine`, `feature/ui-next`, `feature/ui-views-linux-preview` e `main`, confirmando os nomes e a situação no momento da revisão.
- [ ] Identificar qual branch contém a interface mais completa e atualizada; distinguir funcionalidades exclusivas, duplicadas, desatualizadas e alterações que precisam ser preservadas.
- [ ] Comparar código, assets, contratos e testes, especialmente `mini_frontend.c`, `video_audio.c`, `ui_menu.c`, menu rápido, carrossel, configurações e Visual Engine. Verificar conflitos potenciais e dependências entre as frentes.
- [ ] Documentar uma matriz de funcionalidades por branch, referências de commits, lacunas, conflitos, propostas de resolução e sequência de integração com testes e critérios de aceite.
- [ ] Submeter o diagnóstico e o plano à mantenedora antes de qualquer merge, cherry-pick, exclusão de branch ou alteração na main. Preservar os builds aprovados e as políticas de segurança.

**Aceite:** diagnóstico revisado pela mantenedora, com escolha explícita da base de integração e plano de regressões. Esta anotação não autoriza integração nem presume que alguma branch esteja obsoleta.

## 7. Referências oficiais para a implementação

- [Integração rcheevos/rc_client](https://github.com/RetroAchievements/rcheevos/wiki/rc_client-integration)
- [Biblioteca rcheevos (README)](https://github.com/RetroAchievements/rcheevos)
- [Documentação RetroAchievements — distinção Web API / integração](https://api-docs.retroachievements.org/)
- [Cabeçalho oficial Libretro](https://github.com/libretro/libretro-common/blob/master/include/libretro.h)
- [libnx, ambiente homebrew para Switch](https://github.com/switchbrew/libnx)

> **Este documento descreve trabalho futuro.** Nenhuma credencial, conexão externa ou funcionalidade de conquistas foi adicionada ao executável apenas por criar este plano.

### Registro de implementação B3.1 — código Windows

- Ao pressionar Esc/Espaço em jogo ou Back+Start no gamepad, o Fofita deve pausar a sessão em memória, não descarregar o core. A seleção do mesmo cartucho/card no Dashboard retoma o processo.
- A seleção de outro jogo com sessão pausada é bloqueada; o jogo anterior só pode ser fechado por ação explícita. Fechamento provisório: Delete/Y duas vezes no Dashboard com confirmação e opção de cancelar por Esc/B; a UI definitiva virá na B3.2.
- A confirmação dos controles, da retenção da textura e do silêncio de áudio exige teste manual Windows, especialmente após redimensionamento e ciclos sucessivos de suspensão.
- Os savestates F5/F6/F8 e a SRAM não foram modificados por esta mudança. A persistência da suspensão termina ao fechar o processo; não se deve confundi-la com savestate.
- **Status de entrega:** implementação no código, validação automática pelo GitHub Actions e aprovação manual ainda necessárias; não é um build Switch.

### B3 — Primeira entrega implementada (01/12/2026)

**Branch:** `feature/backend-foundation`. O Dashboard aprovado não foi refeito; apenas é desenhado um diálogo sobre ele quando uma ação precisa de confirmação.

| Acao | Teclado (Windows) | Gamepad SDL |
| --- | --- | --- |
| Abrir/fechar menu rapido enquanto joga | Tab | Y |
| Menu rapido: navegar | Setas | D-pad ou analogico esquerdo |
| Menu rapido: confirmar | Enter ou X | A |
| Menu rapido: voltar | Esc | B |
| Suspender jogo no Dashboard | Esc ou Espaco (fora do menu rapido) | Back+Start |
| Continuar jogo suspenso | Selecionar o mesmo cartucho, Enter | Selecionar, A |
| Trocar jogo | Selecionar outro cartucho, Enter | Selecionar, A |
| Fechar jogo suspenso | Delete no Dashboard | Y no Dashboard |

**Fluxo de troca:** ao selecionar outro cartucho com jogo suspenso, exibir confirmação **Cancelar / Fechar e abrir**. Padrão seguro: Cancelar. Confirmar fecha o core antigo (checkpoint SRAM), inicia o escolhido e preserva os savestates salvos. Cancelar mantém o primeiro jogo em memória. A confirmação de fechamento isolado segue o mesmo princípio.

**Menu rapido visual:** durante o jogo Tab/Y pausa a emulação e o áudio. O menu sobrepõe o último quadro, lista Continuar, Salvar estado, Carregar estado e Voltar ao Dashboard. Nos itens de estado, a lista mostra diretamente slots 1/2/3 com indicador de Vazio, Salvo, Corrompido, Incompatível, Erro de leitura ou Indisponível, sem ciclo F6. A leitura de estado valida o arquivo antes de apresentar Salvo; carregar nunca deve ocorrer se o arquivo falhar. Sobrescrever um slot salvo requer confirmação. F5/F6/F8 permanecem provisoriamente para compatibilidade. Imagens/miniaturas dos slots ficam para refinamento posterior.

**Instancia unica (Windows):** usar mutex nomeado em vez de permitir dois executáveis Fofita na mesma sessão de usuário. Executar uma segunda cópia apresenta aviso e encerra a duplicata, sem criar segunda janela SDL. O port Switch terá seu próprio ciclo de vida.

**A verificar no Windows:** compilação do novo overlay; layout e escala em 720p/1080p; gamepad A/B/Y; pausas sem avanço de quadros; texto de avisos; SRAM após fechar/trocar; seleção e integridade de todos os slots; controle de foco e ausência de instâncias duplicadas. **Não considerar a nova interface validada até os testes no Windows.** Não é build Switch.

### B3 — Visual de slots e temas (02/12/2026)

- O Menu Rápido **consulta o preset ativo real** de Aparência, respeitando inclusive o contraste automático. `Light` (ícones claros) utiliza painel escuro; `Dark` usa painel claro; `Colorful` usa painel claro com destaque rosa. A janela de confirmação `Jogo em andamento` compartilha a mesma paleta.
- Na confirmação de troca ou encerramento, as **duas opções visíveis** são `Cancelar` e `Fechar`. Ao confirmar `Fechar` no caso de troca, o frontend encerra o jogo suspenso (com o checkpoint SRAM existente) e inicia o jogo previamente selecionado; cancelar não o encerra.
- A seleção de savestates exibe **três cartões lado a lado**, com miniatura real do último quadro Libretro salvo, o número do slot e estado `Salvo / Vazio / Incompatível / Corrompido / Erro / Indisponível`. A operação de carregamento continua verificando as integridades do `.fst`.
- Quando o salvamento `.fst` for bem-sucedido pelo Menu Rápido **ou pelo F5**, a imagem do quadro atual é gravada como arquivo auxiliar `<slot>.fst.bmp` com dimensões 216×122, contendo o jogo sem overlay e com proporção preservada. O arquivo fica no **mesmo diretório protegido da ROM/core**, fora do repositório. É um preview opcional e **não faz parte** do estado de emulação.
- O arquivo de miniatura é escrito primeiro em nome temporário e substituído por renomeação. Caso a captura falhe **após** atualizar o estado, a miniatura antiga é removida para evitar mostrar posição desatualizada; **o savestate continua válido**.
- Slots criados antes desta etapa e sem arquivo BMP mantêm o estado salvo normalmente, exibindo `Sem miniatura`. A miniatura passa a existir depois de um novo salvamento. Se o `.fst` estiver corrompido/incompatível, nenhuma miniatura deve ser exibida mesmo que exista um BMP antigo.
- O espelho do último quadro é mantido em memória enquanto o jogo está ativo, com limite de resolução e tamanho, e não inclui o conteúdo desenhado por cima do jogo. Cores sem quadro disponível mantêm apenas o `.fst`.

**Critérios adicionais para teste Windows:** executar Light/Dark/Colorful (manual e contraste automático); salvar os três slots com posições diferentes; reabrir Fofita e conferir as miniaturas; salvar com F5; sobrescrever um slot com confirmação e verificar que a imagem mudou; abrir um estado antigo sem miniatura; interromper/falhar uma gravação de imagem sem perder o `.fst`; conferir que `Cancelar` mantém o jogo suspenso e que `Fechar` encerra e troca corretamente. O sucesso da compilação não substitui esses testes em jogo real.
