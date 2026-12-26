# Auditoria de segurança — feature/backend-foundation

Início: 01/12/2026. Referência: correções e relatório da feature/visual-engine (snapshot 03b710108401f0d9356f08704e54a503bed158fe). Escopo independente; nenhuma integração funcional autorizada nesta etapa. A aprovação da Visual Engine não se transfere automaticamente.

| Controle | Estado inicial |
|---|---|
| Rotina incremental e princípios de segurança | Aplicados nesta etapa |
| Actions fixadas por SHA | Aplicadas; CI Windows #256 aprovada, sem auditoria externa |
| SHA-256 e procedência do pacote | Etapa de integridade aprovada no build Windows #256; validação externa pendente |
| Inventário dos 67 legados, origens e imports PE | Pendente |
| SEG-01/08: loaders e dependências | Revisão de diferenças pendente |
| SEG-04/05: ROMs, ABI, ciclo de vida | Revisão pendente |
| SEG-06: decodificação e limites de imagens | Revisão pendente |
| SEG-07: persistência atômica | Revisão pendente; preservar recursos específicos |
| Codecs mínimos, cores de fonte fixada | Pendente; não remover arquivos antes de validar substituições |
| SBOM, schema, OSV, licenças e análise antimalware | Pendente |

Preservar e ampliar testes de SRAM, savestates (integridade, limites, falhas), remapeamento e ciclo Libretro, incluindo GB/GBC. Não substituir implementação do backend por versões antigas do visual.

Não publicar nem integrar à main enquanto pendências de segurança/licença forem relevantes. CI verde não é parecer antimalware. Nenhum binário legado removido nesta etapa. Correções posteriores em commits pequenos com evidências.

### Revisao incremental — 02/12/2026 — endurecimento da B3

**Escopo desta revisão:** `thumbnail_bmp.c/.h`, `state_thumbnail.c`, `mini_frontend.c`, `instance_guard_policy.c/.h`, novos testes negativos, workflow Windows, script de gate e documentação. Preservadas a compatibilidade dos arquivos `.fst` e `.srm` e a separação das miniaturas `.bmp`.

| Item | Evidência / decisão | Limite atual |
|---|---|---|
| SEG-06, entrada não confiável | Antes de `SDL_LoadBMP_RW`, validar assinatura BM, comprimento declarado, dimensões exatas 216x122, DIB, offsets, profundidade e compressão permitidas e bytes mínimos de pixels. Decodificação no mesmo `SDL_RWops` para evitar troca de pathname entre pré-validação e decode. | Não representa auditoria de todos os decodificadores da aplicação; outros loaders seguem pendentes. |
| Fail-Safe Defaults, mutex | Se `CreateMutexA` falhar ou detectar instância existente, rejeitar novo processo. `instance_guard_decide()` fornece política unitariamente testável. | Testes usam política simulada; comportamento visual e falhas reais de WinAPI exigem teste no Windows. |
| SEG-07, disponibilidade dos saves | Falhas da miniatura não removem `.fst` nem SRAM; sidecar separado, com escrita temporária e substituição. | Testes de quedas de energia, ACL, corrupção de disco e atomicidade real de todos os volumes ainda pendentes. |
| Regressão negativa | Testes B3 para largura/altura arbitrárias, formatos comprimidos, header inválido, offset fora de limites, truncamento, BMP ausente, ausência de quadro e retomada de captura; testes de instância duplicada e falha de guarda. | Não há fuzzing com sanitizadores ou cobertura global de ameaças neste commit. |
| Controle do build | Gate obrigatório `.github/scripts/review-gate.sh`, ações por SHA, histórico curto para diff, bloqueio quando um commit de código não atualizar a auditoria, testes B3 antes do upload e marcador de status no ZIP. | Rastreabilidade de revisão não prova sua qualidade, autenticidade ou aprovação externa. |

**Status da revisão nesta etapa:** correções e testes incorporados ao código; a verificação efetiva depende do GitHub Actions do commit. Não declaramos auditoria de segurança concluída, certificação antimalware ou autorização de distribuição pública. Permanecem os controles pendentes no quadro de abertura deste documento, incluindo inventário de binários legados, loaders/ABIs, SBOM, origens/licenças e testes físicos Switch.

### Revisao incremental — 02/12/2026 — fechamento de lacuna do gate de auditoria

**Mudanças:** o gate passa a inspecionar **todos os commits desde o baseline auditado `762dbe4`**, não apenas o último `HEAD^`. Cada commit novo com alteração C/H ou de workflow/script deve conter no próprio diff a seção `### Revisao incremental` na auditoria. O checkout passa a obter o histórico completo, e cada `uses:` de GitHub Actions precisa conter SHA hexadecimal de 40 caracteres. O gate não permite contornar um commit sem revisão adicionando depois um commit apenas de documentação.

**Teste esperado:** nesta branch o GitHub Actions deve executar o gate antes da compilação; histórico ausente, ação mutável ou commit de código sem revisão bloqueiam o pacote. **Limitações:** histórico reescrito fora de baseline gera falha para análise humana; a existência do registro não substitui a avaliação do conteúdo da revisão. Não foram adicionadas dependências nem novos binários de terceiros neste ajuste.

### Revisao incremental — 02/12/2026 — ferramenta Git ausente no runner

**Evidência da CI:** a execução Windows #252 (`47020622847`) foi bloqueada na etapa de revisão antes da compilação porque o ambiente `msys2` ainda não disponibilizava `git` no PATH. O Git instalado no host Windows não estava visível a partir do shell MSYS2 do job.

**Correção:** declarar explicitamente o pacote `git` da distribuição MSYS2 no `msys2/setup-msys2` do workflow, para que o gate use uma versão administrada no ambiente de build. Origem: repositórios oficiais de pacotes MSYS2; a versão e o conjunto de pacotes serão registrados no `BUILD-PACKAGES.txt` do artefato. O gate deve continuar recusando histórico indisponível, em vez de tratar ausência de Git como revisão aprovada.

**Teste exigido:** nova CI deve passar pelo script `review-gate.sh` e pelos testes negativos antes do upload. O restante da auditoria permanece pendente; não houve alteração funcional em ROMs, SRAM, savestates ou miniaturas neste commit.

### Revisao incremental — 02/12/2026 — compatibilidade de entrada SDL no teste B3

**Escopo:** ajuste restrito ao executável de teste `tests/test_thumbnail_security.c`: usar assinatura `main(int argc, char **argv)`, deixando a convenção de entrada SDL2/MinGW consistente com os testes existentes `test_input_rules` e `test_input_latch`. Nenhum código de produção ou formato de arquivo mudou. A CI deve confirmar a compilação/execução Windows com esse contrato; o resultado não substitui as pendências de auditoria listadas acima.

### Revisao incremental — 02/12/2026 — comparação de tipos no teste BMP

**Evidência:** execução #254 (`47020854748`) concluiu a compilação principal, sessões, mutex, SRAM e savestates; o teste novo de BMP foi rejeitado na compilação com `-Werror=sign-compare`, porque `ftell()` devolve `long` e o limite de arquivo é `unsigned`. **Correção:** após assegurar `file_length >= 54`, comparar usando `(uint64_t)file_length`; sem cast de valores negativos para unsigned. O código de decodificação e os saves não foram alterados. A CI seguinte deverá executar o teste de BMP realmente, e não apenas compilá-lo.

## Resultado da revisão incremental B3 — CI #256 (02/12/2026, horário de Recife)

**Evidência verificável:** [GitHub Actions #256](https://github.com/tupinikitten/Fofita/actions/runs/47021078897), commit `756584322e5f4469293f3092d8f26f24f7c7d496`, status `completed/success`, artefato `Fofita-Windows` publicado. A execução passou pelas etapas de política de revisão, compilação, política fail-closed para instância única, regressão de sessões, SRAM, três slots, carregamento Libretro, entrada, remapeamento, teste de miniaturas inválidas/corrompidas/truncadas e geração de pacote com procedência, inventário de pacotes e checagem de SHA-256. Todas as etapas do job concluíram com sucesso.

**Falhas encontradas durante implantação do gate e tratadas antes da aprovação:** execução #252 bloqueada por `git` ausente no ambiente MSYS2 (pacote `git` declarado); execução #254 bloqueada por comparação de tipos com `-Werror` no novo teste BMP (corrigido). Nenhum desses builds com falha produziu uma versão aprovada. A execução #256 incorporou as correções e passou integralmente.

**Limite do resultado:** passou o conjunto de testes automáticos existente e os novos testes direcionados; **não** significa auditoria completa da cadeia de suprimentos, licenças, antimalware, fuzzing ou validação do Switch físico. A mudança de verificação por commit foi incorporada nesta branch e ainda exige revisão humana da substância dos registros. Esta é uma versão de desenvolvimento, sem autorização de distribuição pública. Testes manuais da UI e da gravação dos previews continuam pendentes.

### Revisao incremental — 03/12/2026 — regressão de miniaturas pretas

**Sintoma observado no build #256:** os slots 1 e 2 indicam `Salvo`, mas as áreas de preview ficam uniformemente pretas. O estado `.fst` em si não está demonstrado como inválido. **Hipótese técnica:** frame RGB do Libretro convertido para ARGB8888 com canal alfa zero é composto por `SDL_BlitScaled` como transparente, preservando apenas o preenchimento escuro do preview. O relato e o exame estático não isolam o core usado; validar em jogo real.

**Correção limitada:** em `state_thumbnail_capture`, desativar blending da superfície de origem e definir alfa 255 nos pixels do BMP produzido antes de persistir. Não modificar `.fst`, SRAM, serialização ou protocolo do core. Manter preflight BMP, escrita temporária e fallbacks de miniatura. **Teste negativo adicionado:** fonte ARGB com RGB não preto e alpha=0; salvar, reabrir a imagem e afirmar RGB/alpha do pixel central, inclusive após sobrescrita. O teste anterior só confirmava dimensões, então não detectava cartões pretos.

**Limites:** capturas `.bmp` antigas já gravadas pretas não são restauradas por esta mudança; é necessário salvar novamente os slots para regenerar o preview. Ainda pendem inspeção visual real (NES/GB/GBC), captura com pixel formats 1555/565/XRGB8888, imagens antigas e análise de alocação/codec, além da auditoria completa já listada. Este registro é revisão de código, não aprovação de distribuição pública.

### Revisao incremental — 03/12/2026 — AUD-PERF, AUD-PRIV, AUD-GATE

**Escopo:** novo job de qualidade antes do build, script Python sem dependências externas, cinco testes de política, relatórios e métrica do executável. Não muda ROMs, emulação, shaders, interface ou saves.

- **AUD-PERF:** contar arquivos e bytes de mídia, impedir uma mídia individual versionada acima de 64 MiB, registrar tempo de compilação e tamanho de `Fofita.exe`. FPS, pico de RAM, carga real e latência Switch ficam como `not_measured`; limites numéricos de runtime pendentes de baseline aprovado. Testes de limites do backend existentes permanecem na CI.
- **AUD-PRIV:** scanner heurístico para padrões de credenciais em arquivos-texto e nomes sensíveis, sem expor segredos nos resultados; testes de detecção e não-detecção. Não garante ausência de vazamentos em logs, binários, tráfego de rede ou arquivos de dados. Revisão manual de dados pessoais e permissões ainda pendente.
- **AUD-GATE:** conferência dos commits posteriores a `aea457d` e exigência dos três marcadores no mesmo commit funcional; a job `windows` exige sucesso de `quality-gate`, com relatório separado. Não cria regras de proteção da `main` nem autoriza integração/lançamento.

**Estado:** alteração enviada; CI e relatório ainda precisam de confirmação. Auditorias de dependências, CVE, licenças, antimalware e validação manual continuam pendentes.

### Revisao incremental — 03/12/2026 — sondas dinâmicas e proteção de integração

- **AUD-PERF:** sondas de SRAM e savestates executam os próprios binários de teste 3 vezes em runner Linux; registram mediana/tempos observados, sem impor limites arbitrários. FPS, RAM de pico, desempenho no Switch e latência da UI continuam não medidos e requerem hardware/baselines aprovados. A coleta não altera arquivos de save reais.
- **AUD-PRIV:** cada teste executa sob diretórios de perfil fictícios `HOME`, `APPDATA`, `LOCALAPPDATA`, `XDG_*` e um marcador sintético. Scanner da saída stdout/stderr bloqueia a CI se esse marcador ou caminho artificial for exposto; testes negativos provam o bloqueio. É uma verificação de vazamento em **saída dos caminhos testados**, não análise completa de logs persistidos, rede ou dados em disco. Os marcadores são descartados, sem informações pessoais.
- **AUD-GATE:** o workflow Quality-Report passa a conter sondas dinâmicas e testes negativos. `docs/PROTECAO_MAIN.md` e template de PR definem aprovação externa, checks e bloqueios. A conexão GitHub não tem permissões administrativas: **não ativou** rulesets/branch protection e não deve simular tal proteção. CI verde de feature branch não dá permissão para merge ou release.

**Riscos residuais:** testes Linux não refletem Windows/console; falta cobertura de fluxo de dados do frontend e analisadores dinâmicos de rede, baseline de desempenho, auditoria antimalware/licenças; preservar todas as pendências anteriores.

### Revisao incremental — 03/12/2026 — B1.3 cadastro GBA

Escopo: associação de caminho constante do mGBA ao cadastro GBA existente e testes de registro; sem incorporar DLL, alterar loader, assets, saves, CI ou rede. Extensão .gba existente, comparação case-insensitive; teste negativo .gba.exe e ausência de associação dos três sistemas seguintes. A presença de arquivo é o critério legado de disponibilidade, não verificação de ABI/procedência; não executar binário não auditado. Fonte oficial e licença principal MPL 2.0 registradas no README dos cores. Versão/commit exato, hash independente, imports transitivos, licença de componentes e antimalware pendentes; distribuição bloqueada.

- AUD-PERF: apenas caminho constante e testes de registro; FPS, RAM, latência e desempenho Switch não medidos.
- AUD-PRIV: nenhum novo dado, log, permissão, rede ou alteração de persistência; manter sondas existentes.
- AUD-GATE: revisão no mesmo commit funcional, preservar quality-gate e CI Windows; testes novos ainda não executados nesta revisão. Teste real GBA, SRAM, três slots, pausa/retomada, áudio, controles, cards digitais e regressões permanecem pendentes. Nenhum novo binário publicado.

### Revisao incremental — 03/12/2026 — B1.3 endurecimento do loader Libretro

CI anterior (cadastro GBA, aed4c7e): execução 47167142945 concluída com sucesso; sem DLL mGBA no pacote e sem emulação real. Nesta mudança: exigir retro_api_version igual à API suportada e retro_unload_game; resolver caminho absoluto e restringir busca de dependências a diretório da DLL e System32, sem fallback inseguro; rejeitar ponteiros nulos e geometria inválida; remover caminhos de ROM/core dos dois logs afetados. A DLL ainda executa código nativo ao ser carregada, antes da verificação ABI: isto não é sandbox, assinatura nem garantia de procedência. Caminhos relativos ainda dependem do diretório de trabalho; allowlist e identidade do binário continuam pendentes. Dependências externas ao diretório do core podem exigir política explícita; não ampliar busca automaticamente. Nenhum binário novo incorporado.

- AUD-PERF: verificações pontuais na inicialização e callback; não altera ciclo de frames ou formato de saves; FPS/RAM e latência ainda não medidos.
- AUD-PRIV: remover caminho da ROM em log de SRAM e caminho da DLL em erro de ABI; não adiciona dados, rede ou privilégios. Revisão de demais logs permanece pendente.
- AUD-GATE: testes negativos de pixel format nulo/inválido e geometria inválida, preservar valor anterior; CI deve confirmar compilação e regressões. Validação de DLL ausente/incompatível, busca de dependências, execução real NES/GB/GBC/GBA e antimalware permanecem pendentes. Nenhum teste novo executado localmente nesta revisão.

### Revisao incremental — 03/12/2026 — menu rápido e diálogos com formas arredondadas

Harmonização visual do overlay do menu rápido (principal, slots, sobrescrita), do diálogo "Jogo em andamento" e do aviso do Dashboard com o estilo arredondado do app. Novo módulo ui_shapes.c/h (retângulos arredondados antialias em cache, teclas, triângulo); ui_quick_menu.c, mini_frontend.c, ui_menu.c (apenas o desenho do aviso) e video_audio.c (libera o cache antes de destruir o renderer) alterados. Não muda a lógica de teclas, savestates, thumbnails, sessão nem formato de arquivos. Sem arquivos novos de mídia, dependências, rede ou permissões.

- AUD-PERF: texturas geradas na CPU só quando uma combinação tamanho/raio/cor ainda não existe; cache limitado a 64 entradas e lados até 2048 px, liberadas ao fechar o vídeo. Quadros do menu fazem poucas cópias de textura além do desenho anterior. Custo por quadro, memória e tempo de abertura não foram medidos; FPS/RAM no Switch pendentes.
- AUD-PRIV: sem novos dados, logs, caminhos ou acesso a arquivos; textos são os existentes mais rótulos fixos. Sem varredura de fluxo de dados além da triagem estática do gate.
- AUD-GATE: validado apenas por checagem de sintaxe com cabeçalhos SDL simulados (-Wall -Wextra, sem avisos) para ui_shapes.c e ui_quick_menu.c; mini_frontend.c, ui_menu.c e video_audio.c não foram compilados neste ambiente (sem SDL2), nem executados. Aparência no jogo, três presets (Light, Dark, Colorful), contraste e janelas pequenas ainda sem inspeção visual; CI deve confirmar compilação e regressões. Sem teste automatizado novo para o desenho (exige renderer SDL).

### Revisao incremental — 04/12/2026 — ícones PNG no menu rápido

Substitui os glifos desenhados por nove ícones PNG fornecidos pelo mantenedor (salvar, carregar, sair, seta de seleção, voltar, alerta, setas de navegação; ajustes incluído, ainda sem uso) em ui/icons/quick/, convertidos para branco com transparência (96x96, ~13 KB no total) e tingidos pelo tema em execução. ui_shapes.c ganha ui_shapes_icon e ui_shapes_keycap_icon; ui_quick_menu.c e mini_frontend.c os usam, com o desenho anterior como reserva se o arquivo faltar. Créditos em ui/icons/quick/CREDITOS.txt.

- AUD-PERF: cada ícone é carregado uma vez e guardado em cache de no máximo 16 texturas, liberadas em ui_shapes_close; nomes são constantes do código, validados (a-z, 0-9, hífen, até 31 caracteres) antes de montar o caminho fixo ui/icons/quick/. Custo de abertura e memória não medidos.
- AUD-PRIV: sem rede, sem novos dados do usuário e sem caminhos externos; PNGs são imagens sem metadados pessoais conhecidos (não inspecionados além de formato e canal alfa).
- AUD-GATE: compilação validada só por checagem de sintaxe com cabeçalhos SDL simulados (ui_shapes.c e ui_quick_menu.c); mini_frontend.c não compilado e nada executado neste ambiente (sem SDL2). Licença Flaticon (atribuição, uso em distribuição pública, plano gratuito) NÃO verificada: pendente antes de publicar qualquer build. Aparência, contraste dos ícones nos três presets e carregamento no executável empacotado ainda sem inspeção.

### Revisao incremental — 04/12/2026 — B1.3 evidência do candidato mGBA

Inspeção local não executável de ZIP/DLL e SHA-256 registrados em cores/README.md; PE e imports diretos examinados via objdump, sem antimalware disponível. Ausência de versão/commit comprovados impede incorporação do binário. CI 47207498492 (512636e) e 47384063538 (2b5346f) concluídas com sucesso. Sem alteração funcional, sem novos assets, dependências ou binários. Preservado trabalho paralelo na branch.

- AUD-PERF: tamanho da DLL medido; FPS, latência e RAM não medidos.
- AUD-PRIV: inspeção local, sem envio do binário a serviços externos ou dados de usuário nos registros.
- AUD-GATE: manter bloqueio de incorporação do candidato até procedência/licenças/antimalware; CI anterior não comprova funcionamento do GBA. Distribuição pública e merge não autorizados.

### Revisao incremental — 04/12/2026 — B1.3 correção de classificação de procedência

Retifica a interpretação do registro anterior: canal oficial Libretro Buildbot informado pela mantenedora, distinto de autenticação independente do arquivo e identificação do commit de compilação. A ausência de commit não obriga recompilação para teste local; triagem antimalware e integridade permanecem pré-requisitos. Protocolo de teste local documentado em cores/README.md, sem incorporar DLL ao Git nem autorizar distribuição. Nenhuma alteração funcional.

- AUD-PERF: métricas de execução continuam pendentes.
- AUD-PRIV: análise local, perfil de teste, sem envio externo de amostras.
- AUD-GATE: falha de hash ou análise bloqueia execução; manter CI e revisão de licenças, dependências e origem antes de distribuição. Scanner Windows e teste real não executados neste ambiente.

### Revisao incremental — 04/12/2026 — B1.4 preparação do cadastro SNES

B1.3 permanece aberta: análise antimalware e teste real GBA pendentes. Preparação paralela limitada ao caminho constante bsnes e testes de registro .sfc/.SMC e rejeição .sfc.exe; preservar os demais consoles, assets e fallback digital existente. Inspeção estática local do ZIP/DLL bsnes registrada em cores/README.md (hashes, imports diretos, PE, exports). Canal oficial indicado, sem comprovação independente do commit/bytes; GPLv3 principal e obrigações transitivas/distribuição pendentes. Sem scanner disponível; nenhuma DLL adicionada ou executada.

- AUD-PERF: nenhuma mudança de ciclo de emulação ou alocação; FPS/RAM/latência não medidos.
- AUD-PRIV: sem rede, dados pessoais, logs ou novos privilégios no código; inspeção local sem envio a terceiros.
- AUD-GATE: testes de registro ampliados, revisão no mesmo commit; CI e execução dos testes novos pendentes. Não declarar SNES funcional nem concluir B1.3. Distribuição pública bloqueada; preservar quality-gate e testes existentes.

### Revisao incremental — 04/12/2026 — B1.5 preparação do cadastro N64

CI B1.4 (2265999) execução 47445396950 concluída com sucesso. B1.3/B1.4 permanecem abertas por triagem antimalware e execução real. Alteração limitada ao caminho constante n64emu, testes das três extensões já previstas e rejeição de extensão inválida. Inspeção local file/objdump e SHA-256 da DLL recebida registrados em cores/README.md. LICENSE/README/info upstream revisados: BSD 3-Clause principal; base de dados MiSTer GPL-3.0 e componentes derivados requerem análise específica do snapshot. Nenhuma DLL adicionada, nenhuma licença de distribuição aprovada.

- AUD-PERF: nenhum novo custo de frame ou memória; JIT, renderização software e desempenho Windows/Switch não medidos.
- AUD-PRIV: sem rede, novos dados, permissões ou logs; inspeção local sem execução/envio.
- AUD-GATE: revisão no mesmo commit; CI e testes novos pendentes. Limitação encontrada em input.c (port 0 e oito ações digitais); controles nativos, portas adicionais e opções do core pendentes. Não declarar N64 jogável. Preservar fallback digital, demais sistemas e bloqueio de distribuição.

### Revisao incremental — 04/12/2026 — B1.6 preparação do cadastro Nintendo DS

CI B1.5 (6e0571e) execução 47448587974 concluída com sucesso. B1.3–B1.5 permanecem abertas. Alteração limitada ao caminho constante do melonDS DS e testes .nds/.NDS, rejeição .nds.exe e .dsi. ZIP oficial v1.4.0 reinspecionado localmente (unzip -t, SHA-256, file/objdump e leitura .info); hashes, imports e requisitos documentados no README. Licença declarada GPLv3+, revisão integral de componentes pendente. Sem execução ou antimalware. Não incorporar binário ao Git.

- AUD-PERF: alteração de cadastro sem novo custo de emulação; FPS, RAM e desempenho das duas telas não medidos.
- AUD-PRIV: nenhuma nova rede, microfone, permissão ou coleta de dados implementada; imports de rede do candidato registrados, comportamento e isolamento pendentes.
- AUD-GATE: revisão no mesmo commit; testes de registro ampliados; CI nova pendente. Opções, renderização, toque e controles precisam de validação; não declarar DS jogável. Preservar demais sistemas, fallback digital e bloqueio de distribuição pública.

### Revisao incremental — 04/12/2026 — expansão digital X/Y/L/R

CI B1.6 (9502d0a) execução 47450567602 concluída com sucesso. Acrescentar quatro ações ao final do enum, preservar índices 0–7, defaults antigos e atalhos reservados. Arquivos antigos completos são migrados em memória; colisões com defaults novos recebem valores livres sem alterar ações antigas. Arquivos incompletos ou duplicados permanecem rejeitados; gravação mantém formato indexado e substituição existente. Painel de controles mostra janela de linhas seguindo a seleção, sem mudar navegação geral. Defaults novos teclado S/A/Q/W, gamepad X/Y/LB/RB. Testes novos de migração, colisão e roundtrip. Ainda sem execução local ou CI deste commit. Analógicos nativos, N64 específico, toque e multiplayer pendentes.

- AUD-PERF: quatro entradas adicionais e busca de migração limitada a enums SDL; custo por quadro não medido.
- AUD-PRIV: mesmo arquivo local de controles, sem novos logs pessoais, rede ou permissões.
- AUD-GATE: revisão no mesmo commit, preservar testes; CI e inspeção visual do submenu em diferentes resoluções pendentes. Nenhum binário externo publicado ou executado; distribuição bloqueada.

### Revisao incremental — 04/12/2026 — eixos analógicos nativos

Adicionar leitura RETRO_DEVICE_ANALOG para os eixos X/Y dos sticks esquerdo/direito na porta 0. Rejeitar índices/IDs não suportados e manter zero em menu ou sem controle. Deadzone axial 4096 com reescala inteira para os extremos assinados; intermediários int32_t dentro do limite. Preservar D-pad virtual anterior e remapeamentos digitais; a coexistência de D-pad virtual e eixo nativo deve ser avaliada por core antes de perfil N64 definitivo. Sem mudança de arquivos de configuração ou UI. Testes de centro, limiar, extremos e sinal adicionados ao teste existente. CI anterior 47451881864 estava em andamento na consulta; CI deste commit e teste real com gamepad pendentes. Sem teclado analógico, novas portas ou toque nesta etapa.

- AUD-PERF: operação inteira limitada e busca de controle já usada pelo digital; custo por quadro não medido.
- AUD-PRIV: sem coleta, rede, logs ou permissões adicionais.
- AUD-GATE: revisão no mesmo commit, preservar testes e quality-gate; não declarar controle N64 validado nem emulação aprovada. Nenhum binário externo executado ou publicado.

### Revisao incremental — 04/12/2026 — perfil inicial n64emu

Mapeamento consultado em mlcodewerks/n64emu src/core/input.c (main, não comprovado como snapshot do binário). Perfil por basename exato, restaurado ao fechar core. A/B e L/R usam remapeamentos existentes; C usa stick direito, Z usa LT; D-pad não duplica stick esquerdo. Testes de quatro direções C, centro e ID inválido. Sem teclado C/Z ou analógico, sem opções próprias de remapeamento ou multiplayer; CI e hardware pendentes.

- AUD-PERF: consultas SDL por callback, sem alocação nova; custo não medido.
- AUD-PRIV: sem novos dados, rede, logs ou privilégios.
- AUD-GATE: revisão no mesmo commit, testes e stub do loader atualizados; não declarar emulação validada; nenhum binário externo executado ou publicado.

### Revisao incremental — 04/12/2026 — ponteiro inicial DS

CI perfil N64 47457232784 aprovada. Consultado upstream melonDS DS v1.4.0 src/libretro/input/pointer.cpp: modo Pointer/Auto usa posição normalizada e estado pressionado. Implementar ponteiro de mouse na porta 0 apenas para basename melondsds_libretro.dll, desativado ao fechar; mesma área de renderização para desenhar e converter coordenadas, compensando escala janela/renderer. Ignorar barras, foco externo e índices inválidos; conversão inteira 64 bits para [-32767,32767]. O core decide qual tela aceita toque; não assumir divisão fixa. Sem suporte dedicado a dedo, layout configurável ou opção de toque negociada ainda. Testes de limites e centro adicionados; CI e interação real pendentes. Detectado conflito preexistente Y físico/menu rápido, a tratar separadamente.

- AUD-PERF: cálculo pequeno por consulta, sem alocação; latência não medida.
- AUD-PRIV: posição local apenas durante jogo, sem armazenamento, rede ou microfone.
- AUD-GATE: revisão no mesmo commit, testes negativos e stub atualizados; verificar regressão de proporção em outros consoles e toque após pausa. Nenhuma DLL externa executada ou publicada.

### Revisao incremental — 04/12/2026 — conflito Y/menu rápido

CI anterior 47457889642 aprovada. Remover abertura do menu rápido por Y durante jogo; usar Guide (já reservado em input_bindings.c), manter Tab no teclado, Back+Start para Dashboard e Y para fechar jogo suspenso no Dashboard. Overlay continua fechável por Start/Guide/Tab; legenda atualizada. Não alterar carrossel, assets, remapeamentos ou Visual Engine. Guide pode ser capturado pelo SO ou não existir no controle; Tab permanece alternativa, solução gamepad-only universal pendente. Tab é atualmente permitido no remapeamento, conflito de teclado preexistente não resolvido nesta mudança para preservar configurações. Testes de política de abertura/negação adicionados; CI e teste físico pendentes.

- AUD-PERF: comparação constante por evento, sem alocação.
- AUD-PRIV: sem novos dados, rede ou logs.
- AUD-GATE: revisão no mesmo commit; testar Y em jogo, Guide/Tab, retorno e regressões. Nenhum core externo executado ou publicado.

### Revisao incremental — 04/12/2026 — opções Libretro, protocolo legado

CI anterior (a024a2b) execução 47460227911 concluída com sucesso. Implementar somente negociação v0: SET_VARIABLES, GET_VARIABLE, GET_VARIABLE_UPDATE e GET_CORE_OPTIONS_VERSION=0. Copiar chaves/defaults em tabelas estáticas com limite de 255 opções mais terminador, chaves <128 bytes, valores <256 bytes e declaração <16 KiB. Rejeitar duplicatas, alternativas vazias, chaves inválidas, contagem alterada e lista sem terminador no limite; registro inválido preserva defaults ativos. Limpar ao iniciar/fechar core. Nenhum suporte v1/v2, interface de edição, persistência ou alteração dinâmica nesta etapa. O core nativo continua dentro do processo; limites não protegem contra ponteiros arbitrários maliciosos. Revisado libretro.h e upstream melonDS DS v1.4.0: rede indireta é default em builds com networking; não executar DS até negociar e confirmar configuração offline, software e demais requisitos. Nenhuma política de isolamento de rede implementada.

- AUD-PERF: duas tabelas estáticas limitadas a cerca de 192 KiB no total; consulta linear, sem nova alocação; custo real não medido.
- AUD-PRIV: sem persistência de opções, novos logs ou interfaces de rede; defaults de cores não garantem privacidade, validação offline pendente.
- AUD-GATE: testes de negociação, cópia, duplicata, formato, ausência, reset e versão não suportada adicionados; CI e execução local pendentes. Nenhuma DLL externa incorporada ou executada; manter distribuição bloqueada.

### Revisao incremental — 05/12/2026 — defaults modernos Libretro

CI anterior 47460835370 concluída com sucesso. Adicionar registro de defaults v1/v2 e variantes INTL usando definições US; anunciar versão 2, retornar false em SET_CORE_OPTIONS_V2 conforme semântica de categorias não suportadas. Validar chaves, valores e associação do default a alternativa anunciada, manter limite anterior e commit de tabela somente após registro válido. Não guardar ponteiros externos. Sem categorias, traduções, edição, persistência, visibilidade dinâmica ou política offline nesta etapa. Testes adicionados para v1/v2, INTL, defaults inválidos, preservação e limpeza; CI pendente. Não executar DS antes de política offline e validação de dependências.

- AUD-PERF: reutiliza tabelas existentes, até 128 alternativas por definição; custo real não medido.
- AUD-PRIV: sem novos logs, arquivos, rede ou permissões; defaults do core não são isolamento de rede.
- AUD-GATE: revisão no mesmo commit, preservar testes; nenhuma DLL externa executada ou publicada; distribuição bloqueada.

### Revisao incremental — 05/12/2026 — política inicial DS

CI anterior 47527089330 aprovada. Perfil melondsds_libretro.dll selecionado antes de retro_set_environment; impor valores confirmados no upstream v1.4.0: rede disabled, microfone silence, render software, touch touch, layout top-bottom. Exigir alternativas anunciadas; rejeitar inicialização se qualquer uma das cinco opções estiver ausente ou incompatível (inclusive builds sem rede/render option, conservador nesta etapa). Verificar antes/depois de init/load e antes de executar frame. Política não equivale a sandbox, DLL já executa código no processo ao carregar; teste real offline e análise antimalware pendentes. Interface futura acordada: configurações por console no Menu Rápido, incluindo layout DS, sem alterar carrossel ou Visual Engine. Testes de v0, valores incompatíveis e isolamento de perfil adicionados; falta teste específico v2 da política e CI deste commit.

- AUD-PERF: cinco buscas limitadas por frame, custo não medido; sem nova alocação.
- AUD-PRIV: restringir rede emulada e microfone por opções, sem garantia de isolamento OS; sem novos logs pessoais ou permissões.
- AUD-GATE: falha de negociação bloqueia execução do jogo; revisão no mesmo commit, CI pendente; nenhuma DLL externa executada ou publicada.

### Revisao incremental — 05/12/2026 — alteração dinâmica de layout DS

CI anterior 47528905481 aprovada. API estreita core_ds_layout_mask/current/set para futuro submenu no Menu Rápido existente (ui_quick_menu.c/.h), sem duplicar interface; permitir oito layouts selecionados entre alternativas efetivamente anunciadas, conforme upstream v1.4.0. Máscara acompanha registro transacional v0/v1/v2, seleção preservada em registro válido, sinal GET_VARIABLE_UPDATE consumido uma vez. Política de rede, microfone, software e ponteiro permanece fixa; layout passa a ser valor selecionado, inicialmente top-bottom. Testes v0 de máscara, limites, mudança, sinal, repetição, registro e isolamento. Sem persistência, UI, validação de reação do core real, ou teste v2 específico de layout nesta etapa. CI pendente.

- AUD-PERF: máscara de bits e strings limitadas; sem alocação adicional; latência não medida.
- AUD-PRIV: sem arquivos, rede, dados pessoais ou permissões adicionais; configuração offline não é sandbox.
- AUD-GATE: revisão e testes no mesmo commit, preservar demais consoles; nenhuma DLL externa executada ou publicada.

### Revisao incremental — 05/12/2026 — persistência de layout DS

CI anterior 47537933757 aprovada. Reutilizar SDL_GetPrefPath via core_paths, diretório opcional console_configs, arquivo melondsds.cfg com formato v1 estrito de 12 bytes e índice estável 0..7. Gravação temporária exclusiva e substituição por MoveFileExA/rename; falha preserva configuração ativa e anterior. Carregar após negociação e antes de retro_init, somente se máscara permite; inválido/ausente/incompatível mantém vertical sem regravar. Testes de ida/volta, substituição, temporário ocupado, formato inválido, dados extras, ausência e limpeza; teste integrado com DLL real e CI pendentes. Não alterar menu nesta etapa. Diretório local confiável do usuário, sem garantia contra manipulação de diretórios por outro processo com mesmas permissões; temporário órfão bloqueia gravação até triagem.

- AUD-PERF: leitura limitada a 16 bytes na inicialização, gravação somente por alteração explícita; sem I/O por frame.
- AUD-PRIV: arquivo contém somente índice de layout, não ROM, nome, caminho, rede ou microfone; sem logs pessoais.
- AUD-GATE: revisão e testes no mesmo commit; nenhuma DLL externa executada ou publicada; manter distribuição bloqueada.

### Revisao incremental — 05/12/2026 — corrigir gravação DS no Windows

CI 47541015832: quality-gate aprovado, Windows falhou em tests/test_core_paths.c:34, core_paths_ds_layout_save(2). Hipótese principal: CRT MinGW/MSVCRT não aceita fopen wbx; log não identifica chamada interna. Substituir apenas criação/escrita temporária Windows por CreateFileA CREATE_NEW, WriteFile, FlushFileBuffers e CloseHandle, mantendo MoveFileExA e a proteção de arquivo preexistente. Preservar teste de falha e todos os demais testes. CI nova necessária para confirmar causa e correção; submenu adiado até aprovação.

- AUD-PERF: escrita de 12 bytes somente na alteração explícita, sem I/O por frame.
- AUD-PRIV: nenhum dado novo, caminho pessoal ou log; sem rede.
- AUD-GATE: não contornar teste, registrar falha e corrigir; distribuição bloqueada, nenhuma DLL externa executada.

### Revisao incremental — 05/12/2026 — configurações no Menu Rápido existente

CI correção persistência 47541371764 aprovada. Ampliar ui_quick_menu.c existente, mantendo quatro itens e geometria nos demais cores; quinto item Configuracoes do console somente quando API DS anuncia layout. Submenu usa paleta adaptativa, ícone existente settings-sliders e até oito tiles textuais; navegação circular somente por alternativas aceitas, confirmação chama API persistente, B/Esc retorna, feedback de falha sem alterar layout. Aplicação pelo core ao retomar, sem executar frames durante pausa. Savestates e Dashboard preservados. Não adicionar assets nem alterar Visual Engine. CI nova e teste visual/manual pendentes; não há teste automatizado específico da navegação nesta rodada. Prévia gráfica dos layouts é etapa posterior.

- AUD-PERF: até oito tiles, sem novas texturas ou I/O por frame; latência não medida.
- AUD-PRIV: somente preferência local já existente; sem rede ou microfone.
- AUD-GATE: revisão no mesmo commit, preservar testes e bloqueio de distribuição; nenhuma DLL externa executada.

### Revisao incremental — 05/12/2026 — diagramas de layout DS

CI anterior 47542183698 aprovada. Acrescentar diagramas estáticos numerados (1 superior, 2 inferior) aos oito tiles existentes de configuração DS, usando primitivas SDL e paleta adaptativa, sem assets ou captura de jogo. Limitar desenho a 76x60 por tile, ajustar escala de texto conforme largura disponível. Híbridos representam foco e duas miniaturas, esquema não reproduz proporções/configuração real de gap ou modo de tela secundária. Preservar fluxo de navegação, confirmação e persistência. CI nova pendente, teste visual em Windows e navegação automatizada específica ainda pendentes; não executar DLL real nesta etapa.

- AUD-PERF: até 24 retângulos de tela por quadro de overlay, sem novas texturas ou I/O; custo real não medido.
- AUD-PRIV: diagramas não contêm ROM, screenshots, dados pessoais ou rede.
- AUD-GATE: revisão no mesmo commit, testes existentes preservados; distribuição pública bloqueada.

### Revisao incremental — 05/12/2026 — navegação da grade DS

CI anterior 47542469131 aprovada. Corrigir navegação vertical da grade compacta de duas colunas: cima/baixo preservam coluna, esquerda/direita percorrem alternativas anunciadas com retorno circular. Extrair regra pura para input_rules e testar máscara vazia, bits desconhecidos, grade completa/parcial, coluna incompleta, índice inválido, tecla sem movimento. Menu usa a mesma regra, não aplica automaticamente ao recuperar seleção inválida. Confirmar/voltar continuam no fluxo existente; teste automatizado cobre regra de movimento, não fluxo SDL completo nem gravação real por evento. CI nova e validação visual/ROM pendentes.

- AUD-PERF: no máximo oito índices na pilha por evento, sem alocação ou I/O adicional.
- AUD-PRIV: nenhuma alteração em armazenamento, rede, dados pessoais ou permissões.
- AUD-GATE: revisão e testes no mesmo commit; nenhuma DLL externa executada; distribuição pública bloqueada.

### Revisao incremental — 05/12/2026 — preparação do pacote de validação B1

CI 47544600472 aprovada. Workflow antes criava somente roms/nes, gb, gbc; acrescentar gba, snes, n64, nds com LEIA-ME e verificação de presença, anexar roteiro B1_VALIDACAO_WINDOWS.md ao pacote. Nenhuma DLL/ROM/BIOS nova; sem alterar runtime. Matriz inicialmente pendente, triagem e execução real requerem Windows e candidatos autorizados. CI nova pendente.

- AUD-PERF: quatro arquivos texto e roteiro, sem alteração de execução; medições reais pendentes.
- AUD-PRIV: instruções sem dados pessoais; não enviar amostras externas, usar perfil de teste.
- AUD-GATE: revisão no mesmo commit do workflow, manter testes e gate existentes, distribuição pública bloqueada.

### Revisao incremental — 05/12/2026 — sincronização AV inicial

Relato manual da mantenedora no build beac5e4: SNES/GBA/N64 abrem ROMs mas áudio/vídeo atrasados (N64 pior); N64 direcionais indisponíveis; DS não abre. Priorizar infraestrutura comum. Remover VSync do renderer e espera fixa, usar relógio de alta resolução e FPS anunciado pelo retro_get_system_av_info após load; validar 10–240 fps e 8–192 kHz, geometria básica, reabrir SDL na taxa arredondada do core, aceitar SET_SYSTEM_AV_INFO durante jogo. Limitar fila a 250 ms, descartar excesso e evitar overflow. Falha de áudio bloqueia load nesta etapa; troca dinâmica de taxa pode perder dispositivo se falhar, requer teste. Sem resampling fracionário, controle adaptativo de drift, frame skipping ou métricas reais; CPU lenta ainda pode atrasar. Teste de callback fora de sessão e default, CI nova pendente; teste manual de todos os cores obrigatório. N64 input e DS init serão tratados separadamente.

- AUD-PERF: temporização por deadline, sem VSync redundante; fila limitada, espera final pode consumir CPU, medir em Windows.
- AUD-PRIV: log apenas FPS/Hz, sem ROM, caminhos, rede ou dados pessoais.
- AUD-GATE: revisão no mesmo commit, preservar testes; distribuição bloqueada, nenhum core externo executado nesta rodada.

### Revisao incremental — 05/12/2026 — teclado analógico N64

CI AV 47564947066 aprovada. Relato de direcionais N64 sem movimento: callback ANALOG retornava zero sem controle físico. Converter ações direcionais remapeadas do teclado em eixos do stick esquerdo somente no perfil N64; respeitar latch e foco SDL, teclas opostas neutralizam, teclado ativo tem prioridade sobre eixo físico. D-pad físico independente, não duplicar setas no D-pad virtual N64. Demais perfis preservam mapeamento digital; leitura de teclado agora exige foco. Oito asserts da regra pura, CI pendente. Teste físico e jogo real pendentes; não há teclado dedicado ao D-pad N64 ou C/Z nesta etapa. DS init permanece separado.

- AUD-PERF: consultas limitadas a duas ações por eixo, sem alocação ou I/O; latência real não medida.
- AUD-PRIV: entradas locais apenas, sem registro, rede ou privilégios adicionais.
- AUD-GATE: revisão e testes no mesmo commit; nenhuma DLL externa executada ou publicada, distribuição bloqueada.

### Revisao incremental — 06/12/2026 — registro tardio de opções DS

CI N64 47567955480 aprovada. Upstream v1.4.0 src/libretro/environment.cpp retro_set_environment não registra opções; src/libretro/core/core.cpp CoreState::LoadGame chama RegisterCoreOptions antes de ParseConfig/ApplyConfig/CreateConsole. Gate anterior exigia todas antes de init/load, bloqueando esse fluxo. Permitir ausência inicial, manter incompatibilidade explícita fatal, exigir política completa imediatamente após retro_load_game e antes de AV, saves e frames. Preferência persistida passa a ser restaurada após registro tardio, via sinal de update sem regravação. Rede disabled, microfone silence, software e touch continuam obrigatórios; DLL nativa pode executar durante load, não é sandbox; se registro falhar, core pode inicializar internamente defaults antes de unload, portanto testes em ambiente isolado/offline. Não afirmar DS funcional. Testes distinguem fase inicial, registro completo e incompatibilidade; CI e ROM real pendentes. Proposta Switch N64: stick esquerdo movimento, direito C, D-pad separado, ZL Z, A/B/L/R/+; mapeamento físico a validar via SDL/libnx, HOME reservado ao SO, port ARM64 e core compatível ainda não implementados.

- AUD-PERF: sem alocação ou I/O por frame adicional; leitura de preferência deslocada para pós-load.
- AUD-PRIV: diagnóstico fixo sem caminhos, opções offline preservadas, isolamento OS ainda necessário.
- AUD-GATE: revisão e testes no mesmo commit, nenhum core externo executado, distribuição bloqueada.

### Revisao incremental — 07/12/2026 — cadastro dos cores do escopo Windows

Mapear 14 sistemas para os cores pedidos. Selecionar por arquivo disponível no menu e no lançamento, com opções legadas após os candidatos aprovados no escopo. Preservar namespace de saves por core. O pacote cria as pastas de ROMs e documenta instalação local. O callback de vídeo descarta o marcador de framebuffer de hardware, que o frontend de software não pode ler.

ZIP fornecido: SHA-256 `7e8a5e6bf859d2e2a84581eadf14e8ba733d210ec3d07b766af7053cd8f9490d`. Integridade ZIP e formato PE x64 conferidos nas dez DLLs, com nomes de exportação Libretro básicos presentes. Imports diretos comuns: KERNEL32 e msvcrt. Flycast e PPSSPP também importam componentes gráficos ou de rede do Windows. Buildbot indicado como canal oficial dos candidatos. Commit, versão e correspondência independente dos binários fornecidos, dependências transitivas e antimalware pendentes. Licenças declaradas no catálogo Libretro incluem MIT (SameBoy), GPLv2 (Stella, Nestopia, gpSP, PCSX ReARMed, PPSSPP, Flycast) e restrições não comerciais (Genesis Plus GX, PicoDrive, Snes9x e Snes9x 2005). Revisão dos snapshots e obrigações transitivas pendente.

- AUD-PERF: até três sondagens de arquivo por resolução de core, fora do loop de emulação. Desempenho real não medido.
- AUD-PRIV: seleção por caminhos fixos e locais, sem nova coleta. Capacidades de rede importadas por alguns cores não foram testadas.
- AUD-GATE: testes nativos de cadastro e seleção, checagem de diff e inspeção estática. Build e execução de jogos em Windows ainda pendentes. Nenhuma DLL nova versionada ou executada.

### Revisao incremental — 07/12/2026 — contexto OpenGL Libretro

Adicionar um contexto SDL OpenGL separado por sessão para cores que negociem OpenGL de desktop, framebuffer com cor e profundidade/stencil conforme solicitação e cópia RGBA para o renderer existente. Restaurar a janela e o contexto anteriores antes de enviar a imagem à UI. O buffer é limitado às dimensões máximas anunciadas, com teto de 4096 por eixo. Pedidos Vulkan, Direct3D e OpenGL ES são recusados. Preservar o caminho dos cores de software.

- AUD-PERF: uma leitura GPU → CPU e uma atualização SDL por quadro recebido, além da inversão de linhas quando o core usa origem inferior. Vazão e latência dos emuladores reais ainda precisam ser medidas em Windows.
- AUD-PRIV: o framebuffer é local e reaproveita o fluxo existente de vídeo, sem novas operações de armazenamento ou rede.
- AUD-GATE: sonda SDL/Mesa passou com framebuffer sintético, profundidade/stencil, orientação, dimensões inválidas e encerramento. Testes do cadastro, callbacks e suíte Python passaram em Linux. A sonda de callbacks usou substitutos locais das chamadas Win32 de carregamento. Build Windows, drivers reais e ROMs permanecem pendentes. Nenhuma DLL externa executada ou versionada.

A coleção de teste estático dos 16 candidatos inclui as 10 DLLs do ZIP fornecido, FCEUmm já rastreado e cinco ZIPs obtidos do Buildbot. Todos os 16 candidatos foram identificados como PE x64 e exibiram os exports `retro_api_version`, `retro_load_game` e `retro_run`. Hashes SHA-256 dos cinco ZIPs obtidos nesta etapa:

| Core | SHA-256 do ZIP |
| --- | --- |
| Gambatte | `f874f0256da3a3929b3dd36192b41b5b34bbbeb4b94aa8da2bb9cf3cf0a11985` |
| melonDS DS | `277f49933302af0fc886534a112f716f6696a307d3967f10a5e75cf605ab5ed0` |
| mGBA | `d880c7bf309662b3e3c39d71aac516e9a738370a51fea466651124e5a2b3e5d8` |
| Mupen64Plus-Next | `753a8885486b0dfa2f47cc22f07357ad7dc43037ac5a818246f47f6936701395` |
| Snes9x | `ae6ce8ac7889f68f71c0f86bf820ba16167acdda246d174e606b94c933d09927` |

### Revisao incremental — 07/12/2026 — regressão de vídeo e áudio Libretro

Validar dimensões e pitch antes da atualização SDL. Recriar textura quando o core mudar o formato de pixel sem mudar as dimensões. Publicar a textura nova somente após a primeira atualização bem-sucedida.

- AUD-PERF: a textura é recriada somente quando dimensões ou formato mudam. O teste SDL verifica quadros válidos, descarte de entradas inválidas, proporção, fila de áudio de até 250 ms, pausa, retomada e troca de taxa.
- AUD-PRIV: o teste usa quadros e amostras fabricados, sem arquivos de usuário ou rede.
- AUD-GATE: teste SDL passou em Linux com dispositivo de áudio dummy. FCEUmm upstream fb919fb compilado em Linux executou ROM de diagnóstico original, produzindo 120 quadros em 256×240 e 95.835 frames de áudio estéreo a 48 kHz nos callbacks SDL do Fofita. O teste SDL está no workflow Windows. Validação de saída física e dos cores 3D reais no Windows pendente.

### Revisao incremental — 07/12/2026 — entrada do teste SDL no Windows

A execução 47923273522 compilou Fofita e atingiu a nova etapa de teste. O MinGW requer a assinatura `main(int, char **)` para a adaptação `SDL_main`. Ajustar apenas a entrada do teste.

- AUD-PERF: mesma cobertura e mesmo tempo esperado do teste.
- AUD-PRIV: sem efeito sobre dados ou arquivos de usuário.
- AUD-GATE: verificar novamente o teste local e a etapa Windows após corrigir a assinatura.

### Revisao incremental — 07/12/2026 — escolha de core no menu rápido

Adicionar escolha entre o principal e o alternativo no menu rápido dos consoles com duas opções. O menu mostra instalação e core em uso. Guardar preferência por console no perfil, com substituição atômica e valor booleano validado. A preferência nunca fornece o caminho da DLL. O fluxo de áudio, vídeo, saves e estados da partida pausada continua no core aberto até o fechamento. Layout DS segue no mesmo item preexistente.

- AUD-PERF: leituras de preferência e sondagens de arquivo somente ao abrir o jogo ou a página de configuração e ao confirmar. Nenhum I/O de preferência durante o desenho.
- AUD-PRIV: arquivo de perfil local guarda somente a opção de core para o ID do console. Nenhuma coleta, rede ou alteração de saves/estados.
- AUD-GATE: testes cobrem persistência por console, opção ausente ou malformada, proteção do temporário, ativação do alternativo e fallback. Uma sonda local com sessão simulada também confirmou navegação, cancelamento, retomada, DLL ausente e layout DS. Teste manual do menu no Windows fica pendente.

### Revisao incremental — 08/12/2026 — visibilidade dos consoles sem DLL

Exibir consoles cadastrados no painel, respeitando as preferências de ocultação. Destacar o primeiro console que tenha emulador instalado ao abrir o aplicativo. Quando faltar a DLL, mostrar caminho esperado e, se o carrossel estiver vazio, o diretório de ROMs. A sondagem de core rejeita diretórios com nome de DLL e preserva os caminhos fixos do carregador.

- AUD-PERF: sondagem de DLL na seleção inicial e ao trocar de console. O desenho usa o resultado em memória. A navegação já limita a quantidade de ícones desenhados de cada vez.
- AUD-PRIV: os avisos usam caminhos relativos do cadastro. Sem acesso a rede, alteração de saves ou pesquisa recursiva por DLLs.
- AUD-GATE: teste de cadastro verifica rejeição de diretórios e preserva as regras de fallback. Build Windows e conferência visual pendentes.

### Revisao incremental — 08/12/2026 — visibilidade conforme instalação

Restaurar a regra anterior do painel por solicitação da mantenedora: exibir apenas consoles cujo core principal, alternativo ou legado está instalado, respeitando a ocultação manual. Preservar a rejeição de diretórios com nome de DLL e a preferência de core do menu rápido.

- AUD-PERF: a sondagem para exibição volta a ocorrer na inicialização do menu.
- AUD-PRIV: nenhuma alteração em preferências, saves ou coleta de dados.
- AUD-GATE: conferir o diff do painel com a versão anterior à mudança de visibilidade e executar o teste do cadastro.


## Registro da Visual Engine até ffb841a

# Auditoria de segurança — Visual Engine (30/11/2026)

## Escopo e incidente
Snapshot 95c39a5b2972cbc3fc993f32084f2b3d63a62940, CI 46480656303 aprovado. Terceira ocorrência relatada do Defender: Behavior:Win32/DefenseEvasion.A!ml, ID 2147738096, 30/11/2026 15:26:34 e 15:26:49, remediação bem-sucedida, proteção ativa. O caminho aponta para Fofita.exe, processo registrado Explorer. Não há confirmação de malware nem de falso positivo. Hash do executável local ainda não identificado; associação com a build é hipótese a confirmar. Não registrar dados pessoais do log.

Artefato GitHub 15408460629, Fofita-Windows, SHA-256 do ZIP registrado pela API: a120be777f87b61cf7ab186433f1fc9aa6f6bdb85d22e8526953cf6d61fdb3bb. Não é hash do EXE nem análise antimalware. Core fceumm versionado: blob Git 95b506dbbe409ef61979a830c4643b65c3f5038c (4162048 bytes), não SHA-256.

## Achados estáticos iniciais
| ID | Evidência | Risco | Ação proposta |
|---|---|---|---|
| SEG-01 | libretro_core.c init_core: LoadLibraryA(core_path); console_registry.c: cores/ relativos | Busca de DLL dependente do diretório de trabalho e dependências sem política explícita; exploração não demonstrada | Caminho absoluto a partir do app e política restrita de busca, testes de caminhos e dependências |
| SEG-02 | build-windows.yml copia cores/ e FCEUmm binário versionado | Procedência do core ainda não comprovada | Identificar fonte/commit/licença, construir de fonte fixada e registrar hashes |
| SEG-03 | Workflow usa actions por tags, windows-latest, MSYS2 update:true; cache de DLLs | Build não totalmente reproduzível e risco de cadeia de suprimento | Fixar ações por SHA, inventariar versões, verificar origem dos caches e artefatos, atestação |
| SEG-04 | libretro_core.c load_game: malloc(tamanho) sem teto, fseek não verificado | Exaustão de memória e erros de leitura | Limites por console, checar seek, estado e tamanho |
| SEG-05 | libretro_core.c: SET_PIXEL_FORMAT dereferencia data sem checar NULL; retro_unload_game ausente da lista obrigatória; falha de init deixa ponteiros | Crash/estado inválido em core incompatível; não é isolamento de core nativo | Validar símbolos e ABI, limpar estado em falha, testes negativos |
| SEG-06 | image_processor.c e ui_menu.c usam IMG_Load em arquivos locais; sem teto pré-decodificação comprovado nos pontos examinados | Entrada não confiável e consumo de memória/decodificadores | Revisar limites de arquivo e dimensões, atualizar codecs, testar imagens inválidas |
| SEG-07 | ui_menu.c salvar_config abre arquivo com w sem checar erros finais | Perda/corrupção de preferências se escrita falhar | Escrita temporária e substituição segura, testes de falha |
| SEG-08 | slang_backend.c SDL_LoadObject; shader_manager.c usa SDL_GetBasePath | Caminho direto do librashader já protegido parcialmente; dependências transitivas não validadas | Revisar loader Windows e origem das dependências, preservar API/funcionalidade |

Prioridade inicial alta SEG-01/02/03; média SEG-04/05/06/07/08, reavaliar após análise binária. Nenhuma exploração demonstrada. Core nativo tem privilégios do processo; verificação de símbolos não substitui confiança na origem.

## Controles já presentes
Permissões CI contents:read; ASan/UBSan em testes sem GPU (leaks desativados); testes Windows/GPU; manifesto SHA256SUMS e BUILD-PROVENANCE; librashader commit fixado, Cargo.lock e header conferidos quando compilado sem cache; Brickboy commit e hash Git da textura verificados; validações de dimensões/pitch/formato e parâmetros DMG. Manifesto é gerado no mesmo pipeline, não é prova independente de segurança.

## Limitações e próximos passos
Revisão estática parcial de workflow, loader, scripts, renderização, áudio, imagens e operações de arquivos. Sem acesso aos bytes do artefato local, sem análise PE/imports independente, sem comparação binária, sem execução/sandbox, sem auditoria de CVEs por versão e sem parecer Microsoft. Não se conclui ausência de malware. Preservar ZIP original, coletar hash local sem execução e logs; encaminhar amostra por canal oficial sem restaurar quarentena. Investigar dependências e revisar restante do código antes de alterações corretivas. Não modificar código para evitar detecção, não desabilitar proteção. Desenvolvimento visual suspenso até revisão e decisão explícita. Main e demais branches fora de escopo.

## Etapa 2 — procedência e primeiros controles corretivos
Build 46480656303, job Windows 142067454560: log MSYS2 identifica GCC 16.2.0-7, SDL2-compat 2.32.74-5, SDL3 3.4.20-1, SDL2_image 2.8.12-3, libpng 1.6.59-2, libjpeg-turbo 3.2.1-1, libwebp 1.6.0-1, libavif 1.4.2-2, libjxl 0.13.0-1, libtiff 4.7.2-2, zlib 1.4-2, dav1d 1.5.5-1. Versões do log, não verificação independente do PE. FCEUmm entrou no commit 8a3afef1b847b7904f08f10c645e6f4822471a94 (27/10/2026), mensagem Add files via upload, fonte ainda indeterminada. Jobs 142066745390 e 142066745318 confirmam cache hit de librashader e Gambatte; compilação pulada. Sem evidência de adulteração.

Correção parcial SEG-03: workflow fixa checkout, upload/download e setup-msys2 pelos SHAs efetivamente observados nos logs da build, remove caches de DLLs compiladas de librashader/Gambatte (recompilação obrigatória), valida commit também na geração de avisos, captura inventário MSYS2 antes de instalar Mesa de teste e torna presença de Gambatte no pacote erro. Não altera executável fonte, shaders ou loader. Pacotes MSYS2 e imagens de runner continuam mutáveis; pinagem não prova confiança. CI novo pendente, build anterior preservada. SEG-02 segue aberto; não substituir FCEUmm sem identificar fonte, licenças e testar. Análise PE, CVEs e hash local ainda pendentes. Não houve tentativa de evitar detecção.

## Etapa 3 — SEG-01 carregamento de cores
LoadLibraryA relativo substituído por LoadLibraryExW com caminho derivado de GetModuleFileNameW, somente nomes ASCII de DLL em cores/ (sem travessia, subdiretório ou caminho absoluto), busca de dependências limitada aos diretórios do core, aplicativo e System32. Sem fallback inseguro; rejeita inicialização duplicada. Testes negativos de caminho adicionados ao test_core, regressões NES/GB/GBC e pasta com acentos preservadas. Política baseada na documentação Microsoft: https://learn.microsoft.com/pt-br/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw . Risco residual: DLL nativa pode executar código com privilégios do processo, arquivos/reparse points em pasta do app ainda precisam ser confiáveis; imports iniciais e librashader fora deste patch. SEG-01 parcialmente tratado, CI pendente. SEG-02 continua sem procedência comprovada, DLL não substituída. CI anterior 46514108876 ainda em andamento quando consultado. Sem alterações de shaders ou UI.

## Etapa 4 — limites de ROM e ciclo de vida libretro (SEG-04/05)
CI da etapa 3: 46515622126 aprovado. Teto inicial 32 MiB para NES/GB/GBC (rever antes de novos sistemas), fseek e tamanho verificados antes de alocar, rejeição de caminho nulo/vazio, jogo sem core ou carregamento duplicado. API versionada conferida, retro_unload_game obrigatório, limpeza de todos os ponteiros em falha e fechamento, execução apenas com jogo ativo, formato inicial restaurado, callbacks de formato e geometria validados. Testes negativos de estado, ROM vazia e acima do teto, recuperação com ROM válida e fechamento repetido adicionados. Não há fixture de DLL com API incompatível nesta etapa; validação de símbolo/ABI ainda sem teste negativo dedicado. Core nativo continua sendo código confiável por contrato, sem sandbox. CI novo pendente; sem alteração dos shaders/UI e sem conclusão sobre Defender. FCEUmm ainda pendente.

## Etapa 5 — procedência FCEUmm (SEG-02)
Desenvolvedora informou que FCEUmm e outras DLLs antigas vieram do ecossistema Libretro, sem versões/origens exatas das demais. Informação declarada, não verificação binária. CI etapa 4 46520653526 aprovado. Selecionado commit oficial libretro/libretro-fceumm fb919fb6fa881aaa6279b765d480220579e5c606 de 22/11/2026; Makefile.libretro e Copying inspecionados, sem submódulos no snapshot. Workflow compila com GCC/MinGW64, verifica commit, inclui fonte via git archive, licença, comando e hashes; não copia pasta cores legada para pacote, preserva DLL antiga no Git para investigação. SDL/codecs continuam vindo do MSYS2 conforme logs; DLLs legadas na raiz não são copiadas. CI novo pendente, compatibilidade e análise PE/CVE pendentes. Não constitui autorização de distribuição pública; compatibilidade GPL com licença pretendida segue aberta. Nenhuma alteração no editor ou shaders.

## Etapa 6 — SEG-08 loader librashader
CI etapa 5 46522471795 aprovado. No Windows, abrir DLL via LoadLibraryExW, caminho absoluto local convertido de UTF-8, busca de dependências limitada à pasta da DLL, aplicativo e System32, sem fallback CWD/PATH; GetProcAddress e FreeLibrary correspondentes. Linux mantém SDL loader para testes. Rejeita caminho relativo (teste negativo adicionado), preserva testes de ABI e símbolos, regressões GPU. Caminho de produção continua gerado a partir de SDL_GetBasePath; caminhos absolutos de teste continuam permitidos. Não garante integridade da DLL nem protege imports iniciais ou diretórios graváveis; caminhos UNC não suportados neste loader. CI pendente. Sem mudança de shaders ou UI. SEG-06/07 revisados preliminarmente, ainda sem correções.

## Etapa 7 — SEG-07 gravação de preferências
Helper compartilhado config_atomica.h cria arquivo temporário exclusivo no diretório do destino, verifica escrita/flush/sincronização/fechamento e substitui destino somente após sucesso (MoveFileExA Windows, rename POSIX). Menu e cores de cartuchos usam helper; falha registrada em log do menu. Teste simula abortar escrita e verifica preservação do conteúdo anterior e substituição posterior. Limitações: não garante durabilidade de diretório após queda de energia em todo filesystem, caminhos Windows seguem codificação anterior, sem isolamento contra outro processo com acesso de escrita ao diretório. CI pendente; SEG-06 ainda aberto.

## Etapa 8 — SEG-06 limites iniciais de imagens
Helper imagem_segura.h usado por menu, capas, carrossel, wallpaper estático e cartuchos: abre uma vez via RWops, rejeita arquivo vazio/acima de 64 MiB, valida dimensões após decode (8192 por eixo, 16.777.216 pixels), libera superfície antes de retornar falha, aplica antes de criar textura/converter. Limites escolhidos para imagens 4K e assets atuais; compatibilidade com imagens maiores não garantida. GIF animado mantém limites existentes e ainda precisa de avaliação pré-decode de quadros; limites pós-decode não impedem alocação excessiva dentro de codec. Não é sandbox nem correção de CVE. Testes existentes preservados, testes negativos específicos e CI ainda pendentes. Não declara SEG-06 encerrado.

## Etapa 9 — inventário de componentes
SBOM CycloneDX 1.6 inicial, marcado incompleto: identifica EXE/DLLs efetivamente empacotados por SHA-256, pacote proprietário MSYS2 (pacman -Qqo), versão instalada e origem dos cores/runtime; falha se binário não mapeado. Brickboy registrado por commit. Não é grafo completo de dependências (Rust transitivo, assets, licenças e CVEs não cobertos integralmente). Sem PURLs/CPEs presumidos. CI e validação de schema pendentes. Consulta de CVEs deve considerar versões upstream e correções de empacotador; nenhum resultado de scan ainda. Etapas 6-8 em andamento na consulta inicial.

## Etapa 9a — estabilização do CI
As builds 46527963979, 46528097757 e 46528425261 falharam no mesmo teste Windows: inclusão de windows.h pelo helper de gravação trouxe colisões com macros W/H de test_cores.c e typedef byte com função estática de cartridge_color.c. Renomeados identificadores locais para TEST_LARGURA/TEST_ALTURA e cor_byte, sem alterar lógica ou remover testes. CI da etapa 6 46527821472 aprovado. Novo CI pendente; imagens e SBOM ainda não alcançados nos jobs Windows anteriores. Sem alterações para contornar detecção antimalware.

## Etapa 10a — pré-validação de imagens
CI 46535446195 aprovado. Inspeção estrutural PNG IHDR, JPEG SOF e GIF antes de decodificar; formatos não reconhecidos recusados (assets versionados PNG/JPG, wallpaper PNG/JPG/GIF). GIF conta quadros e verifica dimensões, retângulos, blocos e orçamento antes da decodificação, inclusive fallback estático; animação usa mesmo RWops. Limites conservadores podem recusar GIFs grandes antes aceitos como estáticos. Testes sintéticos de cabeçalhos e truncamento em Linux/Windows adicionados, não são validação integral de codecs. CI pendente. CVE ainda pendente.

## Etapa 10b — consistência do SBOM e triagem OSV
CI 46540239656 aprovado. Novo script auditar_sbom.py verifica inventário EXE/DLL, hashes, referências únicas e origem antes de empacotar; consulta OSV por commits fixados e versões upstream explicitamente mapeadas. Relatório VULNERABILITY-REVIEW.json registra correspondências para revisão, ausência de correspondência com cobertura desconhecida, erros e componentes sem mapeamento. Sem atualização automática nem bloqueio por achado não triado; distribuição pública continua bloqueada. Consulta limitada, não substitui avaliação de patches MSYS2 nem Rust transitivo. Validação formal JSON Schema CycloneDX ainda pendente (acesso à referência versionada não confirmado); consistência não equivale a conformidade formal. CI e resultados reais OSV pendentes. Referências: https://google.github.io/osv.dev/api/ e https://www.msys2.org/dev/vulnerabilities/.

## Etapa 11 — redução de codecs
CI 46542046729 aprovado; OSV identificou OSV-2022-608 e OSV-2022-725 para libjxl 0.13.0-1, aplicabilidade não confirmada. Decisão: minimizar superfície, não apagar DLLs manualmente. SDL2_image 2.8.12 oficial commit 12cb2e40330d256d9b1329647be8f366546d715c compilado no runner com PNG/JPEG/GIF, libpng/libjpeg do MSYS2, sem stb/WIC, sem carregamento dinâmico de codecs, demais formatos desativados. Licença e origem no pacote, SBOM e OSV ajustados. Bloqueio de DLLs JXL/AVIF/WebP/TIFF no pacote. CI e regressões ainda pendentes; não confirma correção upstream dos alertas nem análise independente. Sem alteração de antivírus ou shaders. Cobertura OSV e licenças transitivas continuam incompletas.

## Etapa 11a — princípios e inventário PE
Usuária aprovou desabilitar codecs desnecessários e seguir princípios de segurança da informação. Registrados Minimizing Attack Surface, Defense in Depth, Fail-Safe Defaults, Least Privilege e revisão incremental na rotina. CI 46544635900 ainda em execução na consulta inicial. Revisão do workflow detectou escape duplicado em find, corrigido antes da próxima build. Novo inventario_pe.py gera PE-IMPORTS.json via objdump, registra imports e flags ASLR/NX/alta entropia/CFG, sem executar binários. Flags não comprovam eficácia; imports externos não verificados, carregamento dinâmico e análise independente pendentes. CI novo pendente; redução efetiva de DLLs não confirmada.

## Etapa 12 — ampliação da cobertura
CI 46545306450 aprovado em todos jobs. Logs: 31 para 11 componentes de software (excluindo entradas de arquivo), 10 binários (1 EXE, 9 DLLs); libjxl/AVIF/WebP/TIFF ausentes. OSV: 9 sem correspondência, 2 sem mapeamento (Fofita e libiconv), 0 achados, 0 erros. OSV-2022-608/725 deixam de integrar triagem do pacote por ausência de libjxl, não resolução upstream. PE: 10/10 DynamicBase, NXCompat, HighEntropyVA; 0/10 GuardCF flag. Avaliar CFG separadamente. Preservado Cargo.lock da fonte fixada, triagem em lotes OSV crates.io e commits git, relatório separado RUST-VULNERABILITY-REVIEW.json; inclui dependências opcionais e de outros alvos, não prova ligação efetiva. Mapeados libiconv e commit Fofita; cobertura desconhecida permanece explícita. CI novo pendente. Schema formal CycloneDX, revisão de patches MSYS2, análise independente e licenças pendentes.

## Etapa 13 — triagem Rust e legado
CI 46548109712 aprovado; Cargo.lock 479 entradas, 448 sem correspondência, 12 com alertas, 19 locais sem mapeamento. Novo registro de compiler-artifact Cargo e metadata para distinguir compilação observada de presença apenas no lockfile; inclui build scripts e macros, não prova vínculo runtime. Nenhuma atualização automática. Inventário de legado em docs/INVENTARIO_LEGADO.md; arquivos preservados para revisão, .gitignore impede novos binários não rastreados. ROM comercial identificada, revisar autorização; não distribuída pelo workflow. CI novo pendente. Schema formal e análise independente continuam pendentes.

## Etapa 15 — triagem e correção Rust
CI 46549744625 aprovado. Usuária relatou testes funcionais OK e ausência de novo alerta Defender, sem evidência independente. Dos 12 componentes com alertas, quatro observados na compilação: bincode 2.0.1 (RUSTSEC-2025-0141), paste 1.0.15 (RUSTSEC-2024-0436), smartstring 1.0.1 (RUSTSEC-2026-0249), todos avisos de manutenção; crossbeam-epoch 0.9.18 (RUSTSEC-2026-0204), vulnerabilidade de dereferência inválida ao formatar ponteiros, correção >=0.9.20. Fontes: https://rustsec.org/advisories/RUSTSEC-2025-0141.html https://rustsec.org/advisories/RUSTSEC-2024-0436.html https://rustsec.org/advisories/RUSTSEC-2026-0249.html https://rustsec.org/advisories/RUSTSEC-2026-0204.html . Atualização pontual Cargo para 0.9.20; fonte upstream permanece fixada, lockfile modificado e diff registrado no pacote; auditoria usa lockfile efetivo. Revisar diff e avisos de licença gerados com lockfile original antes de distribuição. Três avisos de manutenção ficam como dívida técnica, sem supressão. Aplicabilidade em runtime não demonstrada. CI pendente.

## Etapa 16 — limpeza do checkout
Workflow revisado: compila Fofita, SDL2_image, FCEUmm e librashader de fontes registradas e não copia ROMs antigas. Retirada dos 67 arquivos binários/ROM inventariados da árvore atual; histórico intacto. Atualizado DESENVOLVIMENTO.md. Sem execução dos arquivos antigos, sem alteração de outras branches. CI do Crossbeam 46556281453 em andamento na consulta inicial; novo CI pendente. Remoção do checkout não equivale a expurgo histórico. Validação formal SBOM ainda pendente.

## Etapa 17 — validação formal SBOM
Na consulta inicial, CI 46556281453 com librashader aprovado e Windows em execução; CI 46556958567 ainda em execução. Schema CycloneDX oficial tag 1.6.1, commit 8a27bfd1be5be0dcb2c208a34d2f4fa0b6d75bd7 verificado; bom-1.6.schema.json e referências spdx/jsf locais. Novo script valida JSON Schema Draft7 e bloqueia empacotamento se inválido, sem resolver referências remotas. python-jsonschema é ferramenta de build, não distribuída no app; versão do pacote ainda variável. Relatório SBOM-VALIDATION.txt apenas após validação. CI pendente; conformidade não prova completude nem segurança. Fonte https://github.com/CycloneDX/specification/tree/1.6.1/schema .

## Etapa 18 — consolidação operacional
CI 46556281453 aprovado; relatório Rust 11 alertas, 449 sem correspondência, 19 sem mapeamento, sem RUSTSEC-2026-0204; três avisos de manutenção observados na compilação. CI 46556958567 e 46557232512 em andamento na consulta. Relatório consolidado em docs/ENCERRAMENTO_AUDITORIA.md; encerramento condicionado a aprovação das últimas builds e sem regressão relevante. Distribuição pública bloqueada. Não ampliar escopo sem achado relevante.

## Etapa 19 — corrigir ambiente de validação
CI limpeza 46556958567 aprovado; CI schema 46557232512 e 46557895897 falharam na instalação: python-jsonschema inexistente no repositório MSYS. Catálogo oficial https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-python-jsonschema confirma pacote UCRT64. Usar explicitamente seu Python apenas para validação, sem mudar compilador do aplicativo ou distribuir Python. CI pendente.

## Etapa 20 — encerramento técnico
CI 46683801106 aprovado integralmente, schema CycloneDX validado no log Windows 142776118113. CI limpeza 46556958567 aprovado. Rust permanece 11/449/19, sem retorno do alerta Crossbeam. Encerrada fase corretiva técnica, com teste manual final pendente e bloqueio de distribuição pública mantido. Retomar V2.5c sob revisão incremental.

### Revisao incremental — 03/12/2026 — AUD-PERF, AUD-PRIV, AUD-GATE

**Escopo:** incluir job `quality-gate`, script Python e testes de políticas, métricas/procedência de pacote e os três critérios obrigatórios. Nenhum código do editor de efeitos, renderer, shaders, ROMs ou material visual foi alterado.

- **AUD-PERF:** inventariar bytes e quantidade de imagens, impedir mídia individual versionada acima de 64 MiB e registrar duração da compilação e tamanho do executável; conservar as regressões e sanitizadores existentes. FPS, RAM de pico, latência e escalabilidade do editor são **não medidos**, pendentes de baseline Windows/Switch aprovado. Isso não valida desempenho de GPU em hardware real.
- **AUD-PRIV:** scanner de padrões de credenciais em texto versionado, nomes de arquivos sensíveis e limites de triagem, com testes sintéticos que não incluem segredo real. Permanecem pendentes revisão de todos os logs, fluxos de arquivos, rede e retenção; não comprova ausência de vazamento.
- **AUD-GATE:** checar cada commit novo após `530aeb3`; código/CI exigem `### Revisao incremental` incluindo AUD-PERF, AUD-PRIV e AUD-GATE no próprio commit. O job Windows depende de qualidade, testes Linux, licenças, shaders e GB/GBC; falhas bloqueiam o pacote. Nenhuma branch protection foi configurada e a `main` não foi modificada.

**Estado:** controles enviados, CI nova pendente. Os riscos de licença, CVE, cadeia de suprimentos, binários legados, privacidade dinâmica, medidas de hardware e antimalware documentados anteriormente continuam relevantes e não são automaticamente aprovados.

### Revisao incremental — 03/12/2026 — sondas dinâmicas da Visual Engine e política de integração

- **AUD-PERF:** a suite real de testes visuais sem GPU (incluindo ASan/UBSan atuais) passa por medição de duração em runner Ubuntu. A medição da suite não representa FPS, latência de shader OpenGL, uso da GPU ou RAM no Switch; limites aguardam benchmarks por hardware.
- **AUD-PRIV:** execução da suite sob perfil temporário sintético (HOME/APPDATA/LOCALAPPDATA/XDG) e monitoramento de stdout/stderr; bloqueia saída de caminho/canário fictício. Testes negativos validam a sonda. Fluxos de rede, imagens pessoais e logs persistentes fora do perfil não foram inspecionados; sem declaração de ausência de vazamentos.
- **AUD-GATE:** a job Linux visual continua obrigatória e publica `Runtime-Visual-Tests`; testes do detector também entram em `quality-gate`. A documentação e o template de PR indicam as configurações necessárias para proteger `main`; indisponíveis por falta de permissão admin (403). Não foram alterados renderer, shaders ou arquivos distribuídos.

**Estado:** CI nova pendente de validação; revisão de dependências, performance real e testes físicos seguem pendentes.

## V2.6c.1 — LCD GBC e quarta variante DMG
AUD-PERF: uma passada Slang estática, sem histórico, reutiliza cache de quadros iguais; readback existente, FPS/RAM hardware pendentes. Prévia desativada sem excluir implementação. AUD-PRIV: nenhum dado novo, rede, caminho externo ou log de conteúdo; somente preset local fixo. AUD-GATE: preservar CI e testes, adicionar persistência quarta variante e GPU GBC; validação pendente. IDs 3/4/5 preservados, 6 novo verde, 7 GBC. Shader original, sem copiar Pixel Transparency. Fotografia referência estética, não calibração física.

### Revisao incremental — 03/12/2026 — GBC contraste e regressão de configuração
- AUD-PERF: uma passada estática, sem histórico; cobertura analítica e redução da máscara em escalas pequenas; custo real pendente. Nenhum novo asset ou dependência.
- AUD-PRIV: sem novos dados, caminhos, rede ou logs. Preservada a sonda sintética.
- AUD-GATE: CI 47197124908 bloqueado por cabeçalho da revisão anterior (37d6623) incompatível com regra literal, embora texto contenha os três critérios. Teste antigo também espera ID 7 inválido, agora válido; corrigido teste para IDs 6/7 válidos e 8 inválido. Saída da sonda não expõe diagnóstico detalhado, portanto causa única do Linux não confirmada. Gate e baseline intactos; revisão histórica requer resolução explícita, sem force-push. CI pendente.

### Revisao incremental — 03/12/2026 — correção formal do gate histórico
- AUD-PERF: nenhuma alteração de runtime, shader, paleta ou mídia. Métricas de hardware continuam pendentes.
- AUD-PRIV: scanner e sonda sintética preservados; sem novos dados ou logs de conteúdo.
- AUD-GATE: CI 47204886109 confirmou Linux ASan/UBSan, librashader, core e licenças aprovados; Windows bloqueado exclusivamente pelo cabeçalho histórico de 37d662355a1d3140c3d4e5c36fc4afbf4052c34c. Revisão existente no próprio commit contém AUD-PERF, AUD-PRIV e AUD-GATE; reconhecer somente seu título literal para esse SHA completo. Todos os marcadores continuam obrigatórios, não aceitar falta de documento ou revisão, preservar baseline, histórico e dependência do job Windows. Testes negativos para hash diferente, abreviado, marcador ausente e título incorreto. Não é aprovação manual de segurança, nem alteração de política para commits futuros. CI pendente.

### Revisao incremental — 03/12/2026 — recuperação de regressão visual
- AUD-PERF: restaura geometria e foco da prévia do baseline 54e0cf7 (inclui contribuição 530aeb3); mundo, câmera, colisões, animações e escala inteira preservados. GBC usa pipeline existente sem conversão monocromática, sem histórico; custo real não medido.
- AUD-PRIV: sem novos arquivos pessoais, rede, logs ou dependências; controles anteriores preservados.
- AUD-GATE: comparação completa 54e0cf7..0d60a02 mostra 15 arquivos alterados, sem exclusões; regressão identificada em duas condições de ui_menu.c. Restauradas ambas e mantidas paletas, IDs, GBC e gate. Teste de regressão de geometria/foco por inspeção estática, CI e inspeção visual pendentes. Regra permanente de preservação de funcionalidades registrada. Não reescrever histórico nem alterar outras branches.

### Revisao incremental — 03/12/2026 — escala das decorações e colisões da prévia

Revisão registrada retroativamente em 04/12/2026, a pedido do mantenedor, pela leitura do diff deste commit (autor do código: tupinikitten; revisão por Claude, sem execução). previa_cena.c desenha as decorações em meia escala (cercas e lago mantêm a escala original), ancoradas no centro da base, e alinha as caixas de colisão à nova escala. Sem mudança de dependências, mídia, rede ou formatos.

- AUD-PERF: recorte() passa a amostrar o atlas com passo d e dimensão ceil(dim/d); o custo por quadro diminui ou fica igual. Leituras do atlas permanecem dentro dos limites (índice máximo j*d ≤ h-1 e w-1-i*d ≥ 0 para d=1 ou 2). Desempenho em execução não medido.
- AUD-PRIV: sem novos dados, logs, caminhos ou acesso a arquivos.
- AUD-GATE: risco residual: objeto_divisor usa os índices de tipo 5, 6 e 7 (CERCA_T, CERCA, LAGO) da tabela gerada por tools/gerar_previa_mundo.py; reordenar a tabela quebra essa regra silenciosamente. Sem teste automatizado da geometria. Não compilado nem executado nesta revisão; aparência e colisões precisam de teste manual. Não substitui auditoria de segurança.

### Revisao incremental — 04/12/2026 — V2.6c.3 translucidez do LCD GBC

Refinamento do shader shaders/fofita_gbc/gbc.slang (patch fornecido pelo mantenedor, aplicado sobre 0f24c40): base reflexiva do painel de 0.81/0.82/0.78 para 0.74/0.76/0.72, translucidez dependente da luminância (smoothstep 0.40–1.0, máximo 28%, preserva contornos escuros), intensidade da máscara RGB de 0.63 para 0.42 (base 0.88) e grade horizontal de 0.12 para 0.08. Mantém passada única, sem histórico (ghosting desativado), sem granulação, saturação de 85% e nitidez. Nenhuma paleta DMG, editor, prévia, dependência ou outra branch alterados; funcionalidades existentes preservadas.

- AUD-PERF: acréscimo de uma mistura e um smoothstep por fragmento, sem novas texturas, amostras ou passadas; custo de GPU não medido.
- AUD-PRIV: sem novos dados, logs, rede ou acesso a arquivos.
- AUD-GATE: nenhum teste existente referencia as constantes alteradas; shader não compilado nem executado neste ambiente (sem validador GLSL, SDL2 ou GPU) e a aparência não foi inspecionada. Os valores são experimentais e precisam de avaliação visual no Zelda DX (nuvens, fundo claro e contornos do logo). O CI valida o build, os testes e o gate, mas não a qualidade visual nem substitui auditoria de segurança.

### Revisao incremental — 05/12/2026 — controles do LCD GBC, variantes e cena de teste

Parametrização de shaders/fofita_gbc/gbc.slang (4 parâmetros `fofita_luz`, `fofita_cor`, `fofita_grade`, `fofita_transl`, padrão 0.50/0.75/0.50/0.50, que reproduz o ajuste anterior), três variantes (GBC fiel, nítido, luz forte) com persistência `video_gbc_variante` e `video_gbc{0..2}_{luz,cor,grade,transl}` (0..100), editor com quatro sliders sem Ghosting para o GBC e alternância de cena de teste na prévia (tecla T ou botão). Paletas DMG, fonte, dependências e a branch principal não foram alteradas.

- AUD-PERF: shader continua em passada única, sem histórico, com uma matriz 3x3 e algumas multiplicações a mais por fragmento; sem novas texturas ou amostras. A prévia aplica e restaura os parâmetros somente quando há alteração e a cena de teste é desenhada em buffer fixo 160x144. Custo real de GPU não medido.
- AUD-PRIV: sem novos dados pessoais, rede, caminhos ou logs de conteúdo; novas chaves de configuração só aceitam inteiros 0..100 (valores inválidos ignorados) e nomes de parâmetros são constantes do código.
- AUD-GATE: testes de configuração GBC adicionados em tests/test_unit.c (padrões, limites, variante inválida, isolamento, ida e volta) e executados isoladamente com video_config.c; demais testes e testes do editor não foram compilados nem executados aqui (sem SDL2, GPU ou validador GLSL), apenas checagem de sintaxe com cabeçalhos substitutos. A matriz de cor é estimativa própria e os valores são experimentais; a aparência precisa de avaliação manual no Zelda DX. Aplicação dos parâmetros via librashader depende de validação em GPU. O CI valida build, testes e gate, não a qualidade visual, e não substitui auditoria de segurança.

### Revisao incremental — 05/12/2026 — renomear variante GBC
Apenas o rótulo da primeira variante GBC no editor muda de "GBC fiel" para "GBC classico" (ui_menu.c); a chave de configuração e os valores permanecem iguais.
- AUD-PERF: sem alteração de runtime além de uma constante de texto.
- AUD-PRIV: sem novos dados, logs, rede ou acesso a arquivos.
- AUD-GATE: mudança de texto, não compilada nem executada neste ambiente; CI pendente. Persiste a pendência de validação visual dos controles GBC relatada na revisão anterior: o mantenedor reportou que os sliders e variantes não alteram a imagem, causa ainda não confirmada.

### Revisao incremental — 05/12/2026 — sensibilidade dos controles GBC
Após teste do mantenedor com todos os controles em 100% (efeito visível, porém fraco) e correção de cor considerada imprecisa, shaders/fofita_gbc/gbc.slang ampliou os extremos: luz ambiente 0.55–1.45 (claros) e 0.5–1.5 (escuros); translucidez com curva (0.5 mantém 28%, 1.0 ≈ 79%); grade com curva (0.5 inalterado, 1.0 ≈ 1.33x); matriz de cor própria mais forte em 100% (linhas somam 1) com leve dessaturação proporcional. Padrões 0.50/0.50/0.50 permanecem equivalentes ao ajuste anterior; correção de cor padrão (0.75) muda por usar matriz mais forte.
- AUD-PERF: mesma passada única; acréscimo de uma mistura e duas funções `pow`/aritmética por fragmento; custo de GPU não medido.
- AUD-PRIV: sem novos dados, logs, rede ou acesso a arquivos.
- AUD-GATE: shader não compilado nem executado aqui (sem validador GLSL ou GPU) e aparência não inspecionada; valores e matriz experimentais, sem calibração contra captura de hardware real. O CI não valida qualidade visual nem substitui auditoria de segurança.

### Revisao incremental — 05/12/2026 — matriz de cor GBC ajustada a referência
Referências fornecidas pelo mantenedor: captura do título do Zelda DX (saída do emulador) e foto de GBC da mesma tela. Após alinhamento por correspondência de modelo (correlação 0,96) foram medidas cinco cores e ajustada por mínimos quadrados, com linhas somando 1, a matriz de shaders/fofita_gbc/gbc.slang: R'=0.976R+0.029G-0.005B, G'=0.020R+0.956G+0.024B, B'=0.118R+0.023G+0.859B. O parâmetro `fofita_cor` passa a escalar a mistura (valor/0.75: 75% reproduz a medida, 100% exagera, 0% desliga); removida a dessaturação adicional. A matriz anterior (mistura forte) era maior que a observada. A foto de Pokémon enviada serviu apenas como referência qualitativa (tom esverdeado e baixo contraste da tela), sem fonte comparável para medida.
- AUD-PERF: mesma passada única; custo por fragmento reduzido ou igual (removida uma mistura); custo de GPU não medido.
- AUD-PRIV: referências usadas apenas localmente para medir cores; nenhuma imagem, dado ou asset adicionado ao repositório; sem rede, logs ou novas dependências.
- AUD-GATE: ajuste baseado em apenas cinco cores (a diferença de exposição da foto não foi modelada) e não substitui calibração; shader não compilado nem executado aqui. Amostras de rosa (poucos pixels) tiveram resíduo maior (~16 níveis no vermelho). Valores experimentais; CI não valida qualidade visual nem substitui auditoria de segurança.

### Revisao incremental — 05/12/2026 — correção de cor GBC baseada na referência aprovada
O mantenedor indicou a captura do lado direito (comparação lado a lado com a saída do emulador) como referência mais correta de correção. A captura foi alinhada à saída crua do mesmo quadro (correlação 0,88) e cinco cores foram medidas. Ajuste por mínimos quadrados não negativos em shaders/fofita_gbc/gbc.slang: R'=0.94R+0.06, G'=0.20R+0.49G+0.20B+0.11, B'=0.01R+0.84B+0.15 (elevação de pretos incluída, maior no azul); `fofita_cor` continua escalando a mistura (valor/0.75). Painel claro passou a (0.71,0.70,0.71), neutro como o branco medido; croma da grade RGB reduzido em 35% para não tingir fundos claros. A matriz anterior vinha de outra foto (céu mais roxo) e foi substituída.
- AUD-PERF: mesma passada única, custo por fragmento equivalente (uma mistura a mais na grade); custo de GPU não medido.
- AUD-PRIV: referência usada apenas localmente para medir cores; nada adicionado ao repositório; sem rede, logs ou dependências.
- AUD-GATE: ajuste baseado em cinco cores, com resíduos de até cerca de 15 níveis em amostras pequenas (rosa) e sem modelar a grade da foto; ajuste do painel claro estimado pelo branco medido. Shader não compilado nem executado aqui; aparência não verificada. Valores experimentais; CI não valida qualidade visual nem substitui auditoria de segurança.

### Revisao incremental — 08/12/2026 — encaixe das etiquetas GB/GBC sem frestas
O mantenedor enviou capturas (Zelda DX no GBC e Pokémon Red no GB) com faixas não preenchidas entre a etiqueta e o encaixe do cartucho, e a captura do Pokémon Gold como referência do resultado esperado. A medição dos PNGs dos cartuchos mostrou que os retângulos do registro coincidem com a área clara real (diferença de até 2 px, ajustada para o GB: 119,254,492,433). A hipótese, não confirmada por falta das artes originais, é que as artes trazem margem transparente ou borda suavizada. Novo módulo margem_arte.c (sem SDL): em image_processor.c as linhas e colunas de borda com menos de 70% de pixels quase opacos (alfa >= 230) são recortadas antes do encaixe, no máximo 25% por lado; cantos arredondados são preservados. Nenhuma arte, ROM ou imagem foi adicionada.
- AUD-PERF: uma varredura linear de poucas linhas e colunas por arte, feita uma vez no carregamento da etiqueta, e uma cópia da superfície apenas quando há margem a recortar; sem custo por quadro.
- AUD-PRIV: sem rede, logs ou novos caminhos de arquivo; o código só lê pixels da superfície já carregada com as validações existentes.
- AUD-GATE: testes novos de margem_arte (opaca, transparente, suavizada, cantos arredondados, vazia, argumentos inválidos) compilados e executados isoladamente; image_processor.c só teve checagem de sintaxe com cabeçalhos substitutos e nenhuma arte real foi processada aqui, então a correção visual precisa ser confirmada pelo mantenedor com as etiquetas afetadas. Se a causa for outra, as faixas permanecerão. O CI valida build e testes, não a aparência, nem substitui auditoria de segurança.

### Revisao incremental — 08/12/2026 — integração Backend e Visual Engine

Unir os commits aprovados do backend e da Visual Engine em branch de trabalho dedicada. Preservar o ciclo de sessão, controles remapeáveis, menu rápido e salvamentos do backend, e efeitos, carrossel, controles visuais, wallpapers e sons da Visual Engine. Manter o escopo de 14 consoles e usar o enquadramento de imagem da Visual Engine. O ponteiro do DS segue a área de vídeo do layout do core, com expansão horizontal desativada para manter a correspondência do toque. Quadros RGBA de hardware passam pela apresentação SDL, com fallback sem filtro quando o shader requer um formato de software. Manter a sondagem do perfil, os caminhos fixos de DLL e a compilação de dependências fixadas para o pacote.

- AUD-PERF: preservar relógio do backend, seus limites de áudio e as rotinas de cópia de quadros e miniaturas. Medição manual de desempenho e memória pendente.
- AUD-PRIV: preservar o isolamento de saves por core/jogo e os testes sintéticos de perfil. Caminhos de cores restritos à pasta do executável.
- AUD-GATE: rodar testes das duas frentes no build Windows, preservando verificações de licença/SBOM e os testes de GPU. Teste manual de ROMs, shaders, áudio de UI e alternância de cores no pacote integrado pendente.

### Revisao incremental — 08/12/2026 — prioridade do áudio de jogo na integração

A sonda SDL com driver dummy reproduziu a recusa de um segundo dispositivo após o áudio da interface. Se a abertura do dispositivo de jogo falhar com o dispositivo da UI aberto, fechar apenas o dispositivo da UI e tentar novamente. Drivers que aceitam duas aberturas mantêm as duas filas.

- AUD-PERF: uma tentativa adicional somente na falha da abertura inicial.
- AUD-PRIV: nenhuma mudança em dados do usuário, rede ou gravação.
- AUD-GATE: executar testes AV/sessão e acompanhar o build Windows da integração.

### Revisao incremental — 08/12/2026 — estado dos layouts de cards integrado

Preservar os três layouts da Visual Engine e a opção automática de cards quando o console não tem molde, reunindo as duas APIs no mesmo módulo. O teste do menu real SDL em Linux sem janela (loader Win32 simulado) compilou e passou 53 verificações de navegação, edição de efeitos e persistência.

- AUD-PERF: manter um único estado de layout e a mesma lista de jogos.
- AUD-PRIV: nenhuma alteração no formato ou destino dos dados da interface.
- AUD-GATE: recompilar o aplicativo e preservar os testes de carrossel, menu e vídeo no workflow.

### Revisao incremental — 10/12/2026 — rejeição da inicialização duplicada

Os builds 48187615727 e 48187633054 concluíram os testes de GPU em quatro renderers (209 verificações por renderer), mas falharam no teste de core NES: uma chamada duplicada de init_core fechava o core ativo. Restaurar o contrato da Visual Engine: rejeitar a inicialização enquanto houver um core carregado, antes de alterar saves, opções, estado ou recursos. A troca continua sob controle do gerenciador de sessão, que fecha o core explicitamente.

- AUD-PERF: a proteção verifica um ponteiro antes de iniciar os recursos; evita reinicialização redundante.
- AUD-PRIV: preservar os saves e a partida ativa após uma chamada rejeitada, inclusive quando a DLL de destino não existe.
- AUD-GATE: manter a asserção original do teste NES, GB e GBC e verificar também as chamadas durante uma partida ativa e a continuação do vídeo após rejeição. Reexecutar a CI das duas branches.

### Revisao incremental — 10/12/2026 — restaurar limite das ROMs pequenas

A revisão dos testes de core mostrou outra divergência da integração: o limite original de 32 MiB de NES, GB e GBC não era aplicado pelo carregador compartilhado. Restaurar o limite para FCEUmm, Nestopia, Gambatte e SameBoy antes de alocar ou entregar o caminho ao core. O código do Gambatte fixado na CI aceita o tipo de cartucho 0x00 e calcula os bancos a partir do tamanho recebido; depender da rejeição pelo core não preserva a proteção. Cores de outros sistemas mantêm a política anterior; imagens grandes fullpath continuam sem cópia em memória.

- AUD-PERF: limitar alocações dos cores de ROM pequena e preservar o fluxo fullpath de arquivos grandes.
- AUD-PRIV: sem dados de usuário adicionais; nenhuma mudança no armazenamento de saves.
- AUD-GATE: testar limite inferior, tamanho exatamente permitido, rejeição acima do teto e arquivo vazio nos dois modos do carregador. Preservar os testes de core reais da CI.

### Revisao incremental — 10/12/2026 — descoberta dos consoles no pacote integrado

A comparação com feature/backend-foundation confirmou que o registro dos 14 sistemas, a seleção de cores alternativos, o menu rápido, o gerenciador de sessão e os caminhos de saves foram preservados. A integração passou a carregar DLLs por caminho absoluto junto ao executável, mas a descoberta do Dashboard e a biblioteca ainda consultavam caminhos relativos ao diretório de trabalho inicial. Unificar a raiz da instalação antes de inicializar SDL e carregar configurações; em falha, abortar a abertura em vez de usar diretório arbitrário. O pacote novo inclui somente FCEUmm compilado da fonte fixada; os outros cores testados localmente não são copiados pelo workflow. Adicionar aviso de migração, sem distribuir DLLs não triadas e sem mudar a regra de esconder consoles sem core.

- AUD-PERF: uma alocação temporária limitada a 32768 caracteres wide na inicialização, liberada imediatamente; nenhuma busca por arquivos em novos diretórios ou custo por frame.
- AUD-PRIV: os caminhos relativos de configuração e mídia ficam na instalação do executável. Não alterar o SDL_GetPrefPath dos saves, não copiar nem subir dados de usuário. Nenhum caminho absoluto é registrado pelo novo código; sem dependências, permissões ou rede adicionais.
- AUD-GATE: teste de registro compilado e executado em Linux; CI abre o executável a partir de outro diretório e percorre os 14 consoles com ROMs e DLLs sentinela em uma cópia descartável com acentos no caminho, preservando os testes reais de core e efeitos. Os sentinelas não são executados ou incluídos no artefato. Exercitar ausência de DLL, alternativo, navegação, ROMs por pasta e ocultação/restauração. Testes completos de Windows dependem da CI; testes reais dos cores e revisão de licenças/segurança do pacote continuam distintos.

### Revisao incremental — 11/12/2026 — regressão de descoberta e navegação de consoles na integração

Relato manual: DLLs presentes em cores/, mas sistemas novos não aparecem. A faixa do Dashboard usa uma janela de slots menor que os 14 sistemas e não tinha interação de mouse no cabeçalho; agora compartilha a geometria de desenho/clique, oferece setas quando há mais sistemas que slots, seleção direta e contador de posição. Separadamente, a descoberta no Windows passa a usar exatamente a resolução Unicode absoluta do loader, e não stat/fopen relativos ao CWD. Não realizar busca em pastas externas, não carregar uma DLL para listar, não tornar visíveis consoles sem DLL, nem alterar ocultação persistida pelo usuário. A causa específica na instalação do usuário ainda não foi reproduzida.

- AUD-PERF: geometria constante, consultas de arquivo apenas na descoberta/seleção existente, uma alocação temporária limitada por consulta e liberada imediatamente; nenhum custo novo de verificação por frame.
- AUD-PRIV: nenhuma coleta, rede ou caminho de perfil em logs; sem mudança nos saves, preferências, fontes de binários ou locais autorizados de DLL. O loader mantém as flags de busca restrita.
- AUD-GATE: teste de registro executado localmente em Linux. Cobertura Windows: verificar caminhos inválidos, descoberta antes de alterar o diretório de trabalho, navegação por teclado e clique até Dreamcast, seleção de ícone, ocultação/restauração, alternativo e ROMs de cada sistema. Os arquivos sentinela são descartáveis, não cargas executáveis; CI Windows e teste com os cores reais do usuário continuam pendentes.

### Revisao incremental — 11/12/2026 — nova integração independente das duas frentes

Merge direto dos HEADs backend de2106e e Visual Engine ffb841a. Revisar os 19 conflitos e preservar os reparos intermediários já submetidos à CI (df3a2d8). Inventário e limitações em docs/INTEGRACAO_BACKEND_VISUAL.md. Restaurar relógio de frames da Visual Engine via game_session_run_frame, aviso de shader indisponível e limites de geometria; preservar seleção, saves e estados do backend. Não reincluir ROMs ou binários legados.

- AUD-PERF: recuperação limitada a três frames por iteração, sem executar em pausa; preservar limites de dimensão e proporção. Medições em hardware real pendentes.
- AUD-PRIV: sem novas operações de rede, coleta, diretórios de usuário ou dependências; testes usam ROMs sintéticas e perfil de CI. Nenhum dado pessoal no artefato.
- AUD-GATE: workflow da nova branch herda ambos os gates; adicionar teste de integração real sessão + shader + menu rápido + três slots e miniaturas, teste framebuffer GL e rejeição de geometria excessiva. Preservar testes das duas origens e sintaxe dos módulos portáveis. Testes portáveis específicos e gate local executados; build/testes Windows pendentes.

### Revisao incremental — 11/12/2026 — timeout da sonda OpenGL na integração completa

Execução 48853299837: compilação e todos os quatro renderizadores (209 verificações cada) passaram, mas a etapa GPU excedeu dez minutos depois de iniciar test_core_gl, sem diagnóstico de falha. A sonda usa funções GL obtidas dinamicamente, portanto o link -lopengl32 não garante que o Mesa de teste será carregado. Selecionar explicitamente o caminho absoluto da DLL Mesa já instalada na cópia isolada da CI; substituir assert pela verificação fatal com mensagem e saída não modal, registrar progresso e limitar o tempo individual da sonda. Hipóteses de driver/diálogo ainda precisam da próxima execução para confirmação; não remover nenhuma verificação nem distribuir Mesa no pacote.

- AUD-PERF: timeout de 90 segundos por sonda; sem alteração no loop do aplicativo ou orçamento de FPS.
- AUD-PRIV: caminho GL explícito exclusivamente na cópia de testes; nenhuma alteração no loader de produção, nos dados pessoais ou nas dependências distribuídas.
- AUD-GATE: manter validação de contexto, limites, framebuffer, orientação, formato e limpeza; preservar os testes GPU anteriores e a sessão integrada. Teste local da sequência SDL/OpenGL via runtime Linux com Mesa 4.5 passou, assim como sessão, registro, conteúdo e estados. SDK SDL de desenvolvimento ausente neste ambiente; validação do executável C no Windows permanece na CI.

### Revisao incremental — 14/12/2026 — acesso aos menus e publicação do build integrado

O log da execução 48861245627 mostra que a sonda OpenGL desenhou e capturou o framebuffer e atingiu o encerramento antes do timeout. A sonda completa passa a rodar com Mesa offscreen no job Linux obrigatório. O job Windows conserva os testes dos renderizadores, shaders, cores reais, menu rápido e Dashboard. No Dashboard, o botão de filtros abre o editor usado também em Configurações de vídeo. O cabeçalho da janela de jogo indica o atalho Tab e os cliques do Dashboard usam as coordenadas já ajustadas pelo SDL.

- AUD-PERF: uma linha de ajuda estática e uma conversão de coordenadas a menos por evento do mouse. A sonda mantém timeout individual.
- AUD-PRIV: sem novos dados, permissões, arquivos pessoais ou DLLs no pacote.
- AUD-GATE: teste do editor abre pelo funil com clique e verifica cancelamento, aplicação e persistência. A sonda mantém as verificações de contexto, framebuffer, orientação e limpeza no job Linux que condiciona o build Windows. A nova execução verifica o pacote integrado e sua publicação.

### Revisao incremental — 14/12/2026 — validar slots após o primeiro quadro da sessão reaberta

A execução 49252557190 compilou e aprovou os quatro renderizadores. O teste integrado pausou o NES imediatamente após reabrir a ROM. Nesse ponto o backend devolve STATE_IO_UNSUPPORTED, pois ainda não rodou o primeiro quadro. Executar um quadro antes da pausa reproduz o ciclo de jogo e permite verificar os três slots e a restauração pelo menu rápido. O diagnóstico passa a incluir o retorno de cada slot.

- AUD-PERF: um quadro adicional no teste integrado.
- AUD-PRIV: o teste continua usando a ROM sintética e o perfil do runner.
- AUD-GATE: preservar as asserções de persistência e restauração. Testes portáveis de sessão e armazenamento executados localmente. A execução Windows confirma o teste integrado.

### Revisao incremental — 14/12/2026 — navegação e preferências individuais dos consoles

Na borda esquerda do carrossel de consoles ou de jogos, incluindo a primeira coluna da grade, a direção esquerda pode entrar na barra lateral visível. A direção direita retorna ao foco anterior. Configurações passa a oferecer o filtro persistente de consoles sem ROMs e um submenu de controles por console. O menu rápido também oferece acesso ao remapeamento do console da sessão pausada. Preferências antigas de controles, modo de exibição e layout são usadas de padrão até o primeiro ajuste individual. Restaurar botões no remapeamento modifica apenas o perfil aberto.

O PDF de referência orientou a cápsula de pausa com teclas, relógio, editor LCD, título e linhas do menu rápido, cards de estado com data e confirmação compacta. Os elementos reutilizam as paletas UI e a geometria dos botões de confirmação é compartilhada com a detecção de clique.

- AUD-PERF: filtro usa catálogo em memória quando a visibilidade é reconstruída. Data de savestate é consultada ao abrir ou atualizar os slots, sem leitura por quadro.
- AUD-PRIV: ID do perfil de controles validado para compor nome dentro do diretório de configurações existente. Sem envio de nomes de jogos, dados de controle ou estados.
- AUD-GATE: teste do Dashboard com 225 verificações locais, incluindo foco nas duas bordas, filtro real de console vazio e persistência de dois layouts. Teste SDL local de perfis distintos. Menu rápido e pacote Windows continuam cobertos no workflow.

### Revisao incremental — 14/12/2026 — foco lateral e acabamento do editor

Após inspeção visual local, aproximar o cartão de variante do topo, usar amostras de paleta separadas e limpar avisos antigos ao entrar em pausa. A repetição da seta esquerda conserva o foco lateral; o retorno usa direita ou Esc.

- AUD-PERF: mesmas texturas limitadas e quantidade de elementos.
- AUD-PRIV: sem alteração em dados, rede ou persistência.
- AUD-GATE: ampliar o teste de navegação para pressionamentos repetidos e preservar os testes dos perfis, layouts e filtro.

### Revisao incremental — 14/12/2026 — abertura de jogos, pausa e leitura de estados

Remover o desenho do slot e o atraso na abertura por clique, Enter e controle. Delete ou Y fecha a sessão suspensa pelo fluxo normal de checkpoint SRAM. A confirmação é exibida ao selecionar outra ROM. Títulos do menu rápido e da confirmação usam o tamanho nativo do atlas. No Atari 2600, os presets LCD globais deixam de interferir na imagem do Stella. A sonda GPU compara a saída com e sem os presets de LCD para o Atari e mantém as verificações de GB/GBC.

- AUD-PERF: remover a espera fixa de 380 ms. A segunda tentativa de GB/GBC ocorre somente após falha do primeiro core e se o outro estiver instalado. Limites de ROM e vídeo preservados.
- AUD-PRIV: mensagens fixas identificam a etapa da falha sem revelar caminhos. O core alternativo usa sua própria identificação de saves e a preferência gravada permanece intacta. Sem novas DLLs ou operações de rede.
- AUD-GATE: testes locais de sessão, conteúdo Libretro, diretórios, registro, SRAM, três slots e sondas de qualidade passaram. A CI Windows executa as ROMs sintéticas com Gambatte e a nova sonda de renderização. O Pac-Man e as ROMs/DLLs do ambiente em que a falha foi relatada ainda precisam ser verificados.

### Revisao incremental — 14/12/2026 — compatibilidade do Gambatte de teste fora do runner

A DLL Gambatte da execução 49383102118 importa libwinpthread-1.dll. O ZIP Fofita-Windows da execução anterior, 49353347262, não contém essa dependência. A cópia de teste da CI instala Mesa e dependências adicionais. Compilar o Gambatte de teste com libwinpthread estática e rejeitar imports do runtime MinGW identifica essa incompatibilidade antes da prova de abertura das ROMs GB/GBC.

- AUD-PERF: mudança na ligação da DLL de teste, sem alteração do laço de áudio e vídeo. O tamanho da DLL de teste é registrado no artefato pela CI.
- AUD-PRIV: manter a busca restrita do loader e a origem do código-fonte fixada. A DLL de teste continua fora do ZIP Fofita-Windows, sem novas dependências distribuídas com o executável.
- AUD-GATE: manter o teste de ROMs GB/GBC com o mesmo artefato produzido pelo job. Verificar no runner o link, os imports e a abertura sintética. A DLL instalada no computador do relato ainda não foi identificada.

### Revisao incremental — 14/12/2026 — áudio GB/GBC e abertura sem dispositivo

O aviso observado após retro_load_game indicava falha na configuração audiovisual. A execução 49383769922 registrou 32768 Hz para o Gambatte no driver dummy. Abrir o dispositivo em 48000 Hz ou 44100 Hz e converter PCM em fluxo com SDL. Se o dispositivo ou o conversor falhar, aceitar vídeo e temporização válidos e indicar ausência de áudio no título da janela.

- AUD-PERF: limitar entradas a 250 ms na frequência do core, saída a 250 ms na frequência negociada e drenagem a blocos fixos. Limpar fila e conversor nas transições de sessão e recriar o conversor na troca de taxa.
- AUD-PRIV: diagnóstico fixo sem nomes de dispositivos ou caminhos. Sem arquivos, dependências, dados de ROM ou permissões adicionais.
- AUD-GATE: preservar provas existentes de áudio e vídeo. Adicionar conversão de 32768 Hz, limite da fila e pausa, além da abertura e produção de quadro de GB e GBC com driver de áudio indisponível. O runner não reproduz os dispositivos físicos do computador do relato.

### Revisao incremental — 14/12/2026 — negociação de frequência para GB/GBC

O aviso após a correção do dispositivo de áudio vinha da validação dos metadados, que rejeitava frequências acima de 192 kHz junto com geometria e FPS. O SameBoy consulta GET_TARGET_SAMPLE_RATE e usa metade do clock do console quando o frontend não responde (origem LIJI32/SameBoy ea667ad79aa28409f034b1fd6da7304e1844750d, libretro/libretro.c). Responder 48 kHz e admitir PCM legado de aproximadamente 2,1 MHz dentro de um teto explícito. Metadados de áudio inválidos silenciam a sessão. Geometria e FPS inválidos continuam bloqueando a abertura com avisos separados.

- AUD-PERF: manter teto de 192000 amostras estéreo por chamada, fila de saída de 250 ms e conversão de áudio para a taxa do dispositivo. Limitar a taxa de entrada a 2200000 Hz para cobrir os clocks usados por GB, GBC e SGB.
- AUD-PRIV: registrar somente valores numéricos de geometria, FPS e áudio. Sem novos caminhos, permissões ou dependências de distribuição.
- AUD-GATE: preservar as provas Gambatte e adicionar sonda Libretro que exige a negociação a 48 kHz no modo GB e anuncia 2097152 Hz no modo GBC. Verificar abertura e vídeo e testar separadamente a fila e a conversão de PCM legado com SDL. A DLL e ROM efetivamente instaladas no computador do relato permanecem sem reprodução direta.

### Revisao incremental — 14/12/2026 — ação do funil no Dashboard

O funil fica reservado aos filtros da biblioteca e informa que estão em desenvolvimento. Remover o atalho indevido e a respectiva dica no rodapé. Abrir o editor de efeitos pelas configurações de vídeo e retornar à mesma linha ao sair.

- AUD-PERF: substituir a abertura do editor no funil pelo aviso de menu existente. Nenhum novo processamento por quadro.
- AUD-PRIV: o aviso não lê nem grava a biblioteca ou o perfil.
- AUD-GATE: verificar que o funil mantém a navegação lateral por mouse e teclado e que o editor abre pelas configurações de vídeo. Preservar as verificações de edição, cancelamento e persistência.

### Revisao incremental — 14/12/2026 — filtros da biblioteca e favoritos

O funil combina somente favoritos e somente jogos com capa no console selecionado. O coração altera o favorito do jogo em foco e oferece acesso ao mesmo filtro. Cartuchos, carrosséis e grade usam os mesmos índices. Ao filtrar, o foco permanece na ROM anterior quando ela ainda está visível. Uma lista vazia por filtro recebe indicação distinta da biblioteca sem ROMs.

- AUD-PERF: alocar os índices uma vez por carregamento da biblioteca e reconstruí-los somente ao trocar de console, alterar filtros ou atualizar a arte relevante. Carregar a lista ordenada de favoritos no início e manter a marca em memória durante a navegação.
- AUD-PRIV: gravar somente caminhos relativos de ROM em fofita_favoritos.cfg, junto das preferências locais. O arquivo não abre ROMs nem escreve em caminhos fornecidos pelo catálogo. Limitar quantidade e tamanho dos registros, preservar arquivo malformado e efetivar alterações em memória após a gravação atômica.
- AUD-GATE: prova portável de gravação, reabertura, distinção de ROMs, falha de substituição e configuração corrompida. A prova Windows cobre o funil e o coração pelo menu real, filtros combinados, persistência, remoção com resultado vazio e alternância card/cartucho.

### Revisao incremental — 15/12/2026 — tabela de sistemas e grade de favoritos

O funil apresenta os sistemas disponíveis com caixas de seleção e contagem de ROMs. A seleção da tabela restringe o cabeçalho e a biblioteca do Dashboard, preservando os filtros adicionais. O coração abre uma grade global independente do filtro, com a apresentação de card ou cartucho configurada para cada sistema. A marcação e remoção passam ao menu rápido e usam a ROM da sessão ativa.

- AUD-PERF: contar as ROMs por sistema ao abrir a tabela, sem consultar arquivos durante o desenho. A grade global reutiliza os índices, texturas e paginação já existentes; o filtro recompõe os índices quando a seleção muda.
- AUD-PRIV: gravar os mesmos caminhos relativos no arquivo local de favoritos com substituição atômica. O menu rápido resolve apenas a ROM registrada na sessão e encontrada no catálogo. Sem novos arquivos de dados ou permissões.
- AUD-GATE: manter testes portáveis de sessão e persistência. Testar o filtro de sistemas, estado sem nenhum sistema marcado, abertura da grade multissistema e inclusão/remoção pelo menu rápido de uma sessão real no Windows.

### Revisao incremental — 15/12/2026 — interface dos favoritos e ícone do menu rápido

Favoritos usa o fundo, a barra lateral, a geometria e o título da grade do Dashboard. O coração do cabeçalho segue o ícone carregado na barra. O menu rápido usa a imagem gamepad.webp fornecida na tarefa como máscara PNG de 96 × 96, colorida em tempo de execução. Atribuição Uicons by Flaticon registrada em ui/icons/quick/CREDITOS.txt.

- AUD-PERF: reutilizar a geometria e os renderizadores da grade. Carregar a máscara pelo cache de ícones existente.
- AUD-PRIV: nenhuma leitura ou gravação de dados adicionais da biblioteca. Carregar somente o ícone local em caminho fixo.
- AUD-GATE: verificar o carregamento do gamepad a partir da cópia do pacote e o clique na célula da grade de favoritos nas coordenadas do Dashboard. Preservar as provas de filtros, persistência e menu rápido.

### Revisao incremental — 18/12/2026 — cartuchos dos sistemas restantes e materiais sólidos

Escopo restrito à camada visual: moldes, versos e chipsets de Atari 2600, NES, SNES, GB, GBC, GBA, N64, NDS, Game Gear e Genesis/Mega Drive, instalados em `assets/<id>/body/` com os nomes padronizados `cartridge_base.png`, `cartridge_back.png` e `cartridge_chipset.png`. O GBA, ausente da build anterior, foi readicionado. O NDS usa `cartdridge_*` no ZIP de origem; os arquivos foram renomeados para `cartridge_*`. Genesis e Mega Drive são o mesmo molde e foram unificados em `assets/genesis/body/`. As referências vieram do anexo `_consoleFI.zip` fornecido pela mantenedora; nenhum código, shaders, cores ou ROMs de terceiros foram incorporados. `Pixel_Transparency` permanece clean-room, sem cópia de código ou assets sem licença explícita.

Áreas de etiqueta, dimensões e raios de canto foram medidos diretamente nos PNGs e registrados em `console_registry.c` (`molde_w/h`, `off_x/y`, `label_w/h`, `raio_cantos_*`, `CAPA_AUTO`). O campo `somente_materiais_solidos` foi acrescentado ao final de `ConsoleConfig` e ativado para atari2600, gamegear e genesis, que só possuem `cartridge_base.png`. `cartridge_color.c/.h` passou a expor `cores_material_permitido()` e `cores_respeitar_console()`: materiais inválidos persistidos (glitter, translúcido, brilha-no-escuro) degradam para `MAT_PLASTICO` com opacidade 255 e sem flocos, tanto na UI (`cartridge_color_ui.c`) como no backend (`cartridge_color.c`, `cartridge_visual.c`). O ciclo de materiais e o salvamento pulam/bloqueiam opções inválidas, com aviso ao usuário e rótulo indicando a restrição. `pasta_capas` original foi preservado para NES/GB/GBC, evitando alterar a busca de capas existente.

- AUD-PERF: as camadas opcionais só são carregadas quando o molde e o tamanho conferem; camadas ausentes ou com dimensão diferente são ignoradas com aviso, sem alocação extra. A composição usa o material efetivo já calculado para o preview, sem nova decodificação por quadro. Testes locais: suíte `tests/run_unit.sh` com 431 verificações em `test_unit`, 132 em `test_cores`, 8 em `test_imagens` e o teste de favoritos, todos sem falhas; registry com asserções de dimensão/coordenada/raio e leitura do cabeçalho IHDR dos PNGs. Tempo de compilação, FPS, RAM e latência em Windows/Switch continuam não medidos.
- AUD-PRIV: nenhuma nova rede, coleta de dados, caminho externo, permissão ou formato de persistência foi introduzido. Os PNGs são imagens locais do ZIP fornecido, sem metadados pessoais identificados além de formato/canal alfa; nenhum arquivo do perfil do usuário é lido ou gravado pela mudança. A degradação de material inválido atua somente sobre o estado local do cartucho.
- AUD-GATE: revisão registrada no mesmo commit dos códigos e assets alterados, preservando quality-gate e build Windows. Corrigidas as assinaturas de `main` em `tests/test_cores.c` e `tests/test_imagens.c` para `main(int, char **)`, padrão MinGW/SDL já adotado em revisão anterior. Nenhum binário, DLL, core, ROM ou shader novo foi versionado ou executado; distribuição pública, instalação de cores de terceiros e inspeção visual do pacote final permanecem bloqueadas pendentes de CI e validação humana.

### Revisao incremental — 18/12/2026 — índice pacman antes do Mesa de testes

As execuções 50353349921 (tentativa original e reexecução do job `windows`) concluíram compilação, todos os testes até o pacote Windows e a verificação de abertura de `Fofita.exe`, mas falharam em `Instalar OpenGL por software (somente testes)` com `error: target not found: mingw-w64-x86_64-mesa`. O pacote existe no repositório MSYS2 (`mingw64/mingw-w64-x86_64-mesa`, versão 26.2.3-1, construído em 20/09/2026); a causa provável é o índice local restaurado do cache do `setup-msys2`, sem a etapa de atualização naquele job. Nenhuma etapa de compilação, teste ou empacotamento foi alterada; apenas a instalação da dependência de teste GPU.

- AUD-PERF: `pacman -Syy --noconfirm` atualiza o índice de pacotes antes de instalar o Mesa; ocorre uma vez por job, fora do caminho de compilação e do loop de testes. Tempo adicional de sincronização não medido; nenhuma métrica de runtime ou pacote é alterada.
- AUD-PRIV: operação local no ambiente isolado do runner, sem credenciais, dados de usuário, rede de aplicação ou alteração no pacote distribuído. Nenhuma chave, token ou caminho pessoal é registrado.
- AUD-GATE: revisão no mesmo commit da alteração do workflow, preservando ações fixadas por SHA, quality-gate e a exigência de que os testes GPU rodem com a `librashader.dll` do pacote. A CI desta alteração deve concluir as etapas finais e publicar o artefato; até lá, nenhuma versão é aprovada para distribuição pública.

### Revisao incremental — 18/12/2026 — Mesa removido do MINGW64

A execução 50356712790 confirmou que mesmo após `pacman -Syy` o alvo `mingw-w64-x86_64-mesa` não existe. O índice oficial atual do repositório `mingw64` não contém nenhum pacote Mesa ou provedor `opengl32.dll`; o equivalente `mingw-w64-ucrt-x86_64-mesa` existe apenas no UCRT64 e não é compatível de forma segura com os executáveis de teste compilados em MINGW64. Não houve alteração em código de jogo, cores, assets ou pacote publicado.

- AUD-PERF: nenhum custo adicional de runtime; a sondagem `pacman -Si` e a eventual instalação ocorrem uma vez por job, antes dos testes GPU. Quando o pacote falta, a etapa GPU é ignorada e o restante da CI continua, sem alterar métricas do executável.
- AUD-PRIV: consulta somente ao índice local do pacman, sem credenciais, dados de usuário, rede de aplicação ou novos arquivos no pacote. O aviso no log é fixo e não contém caminhos pessoais.
- AUD-GATE: a ausência é registrada com aviso explícito (`GPU_TESTS=0`) em vez de disfarçar sucesso; a etapa de testes GPU só executa quando `GPU_TESTS=1`. Quality-gate, testes sem GPU, empacotamento, abertura do executável, integridade e publicação do ZIP permanecem obrigatórios. A perda temporária da cobertura GPU é uma limitação conhecida deste build e deve ser restaurada quando houver provedor OpenGL de software disponível para MINGW64.

### Revisao incremental — 18/12/2026 — correcoes dos cartuchos (chip, materiais, etiquetas, DS)

Reposiciona a placa (chipset) no fundo do cartucho em NES, SNES, N64, NDS e GBA (estava centralizada), restaura o verso do NES na silhueta da base, oculta na grade da janela de cores as cores de materiais que o molde nao suporta, tira o texto "(so solidos)", encolhe o DS para 70% (novo campo escala_cartucho_pct), muda o Pink para #DC85B6, parte a cor nova do editor da cor do proprio cartucho e corrige as etiquetas (pasta de capas labels/<console> com leitura da pasta antiga como alternativa, altura da etiqueta do SNES). Restaura o ajuste de proporcao da previa da janela de cores, perdido no commit 4e62ed5.

- AUD-PERF: cinco PNGs de placa/verso regravados (mesmo tamanho dos moldes, bem abaixo do limite de 64 MiB). A composicao so e refeita ao mudar de cor; a amostragem da cor do cartucho roda uma vez por abertura do editor (uma passada pelo molde).
- AUD-PRIV: sem novas leituras fora das pastas do aplicativo, sem rede e sem dependencias novas. A pasta antiga assets/<console>/ so e consultada se a de labels/ nao tiver a capa. tools/preparar_camadas_cartucho.py e de uso manual e nao entra no pacote.
- AUD-GATE: tests/test_console_registry.c passa a exigir labels/<id> em todo console com molde, a etiqueta do SNES (438x196) e a escala so do DS; test_cores e test_imagens preservados. Nao validado: aparencia no aplicativo e CI.

### Revisao incremental — 19/12/2026 — correcoes pos-teste (editor de cor, favoritos, menu rapido, SNES)

Troca o texto "PNG" da primeira cor do editor pela cor real do molde de cada cartucho (e usa a mesma cor como ponto de partida de uma cor nova); retira o botao Voltar da grade de favoritos (a saida segue por Esc/Backspace/Tab e pelo coracao da barra lateral); desenha um coracao preenchido e suave (ui_shapes_heart) no titulo dos jogos favoritados e no item "Adicionar aos favoritos" do menu rapido; no menu rapido, o gamepad do preset Colorful passa ao rosa do destaque e o icone do item selecionado ganha contraste com o circulo de destaque (preset Light); a etiqueta do SNES passa a cobrir a placa superior ate o rebaixo (438x258).

- AUD-PERF: a cor do molde e calculada uma vez por troca de console (uma passada pelo molde); o coracao e uma textura 128 px gerada uma vez por renderer (16 amostras por pixel, fora do loop de quadro). Nao medido em Windows/Switch.
- AUD-PRIV: sem rede, sem novos arquivos lidos ou gravados, sem dependencias novas.
- AUD-GATE: tests/test_console_registry.c atualizado para a etiqueta do SNES e tests/test_menu.c adaptado a retirada do botao Voltar (esse teste so roda com GPU, hoje ignorado na CI). Nao validado: aparencia no aplicativo; a altura da etiqueta do SNES foi estimada pela placa do molde e pela proporcao da arte enviada, sem referencia numerica.

### Revisao incremental — 19/12/2026 — icones de favoritos (PNG do Flaticon)

Troca o coracao desenhado por codigo (ui_shapes_heart, removido) por icones PNG enviados pela usuaria: no menu rapido, "favorite-add" (coracao com +) ou "favorite-remove" (coracao com −) conforme o jogo ja esteja ou nao nos favoritos; ao lado do titulo, "heart" (contorno) com a mesma tinta e sombra do texto do titulo. Creditos de autoria acrescentados em ui/icons/quick/CREDITOS.txt.

- AUD-PERF: tres PNGs de 96x96 (alguns KB) carregados sob demanda e mantidos no cache de icones (13 de 16 vagas); sem custo por quadro alem do desenho do icone.
- AUD-PRIV: sem rede, sem novas leituras fora de ui/icons/quick, sem dependencias novas.
- AUD-GATE: os icones sao convertidos para branco com transparencia para serem tingidos pelo tema. A licenca do Flaticon (atribuicao no plano gratuito) continua pendente de conferencia pelo mantenedor antes de distribuicao publica; CREDITOS.txt nao e aprovacao de licenca. Nao validado: aparencia no aplicativo.

### Revisao incremental — 19/12/2026 — carrossel de consoles (icones novos, sem setas/contador/transparencia)

Substitui as artes dos 8 consoles que ja tinham icone e adiciona icone para snes, n64, sms, gamegear, genesis e dreamcast (14 PNGs em ui/consoles, recortados ate a borda do desenho). No cabecalho: icones nao selecionados deixam de ser translucidos, o contador "n/total" e as setas "<" ">" (e suas areas de clique) saem, e a faixa mostra ate 5 consoles (CABECALHO_SLOTS), extensao tirada do menu default enviado. A navegacao continua por teclado/controle e por clique no icone. A pedido da usuaria, areas de clique das setas foram removidas junto com o desenho.

- AUD-PERF: os PNGs maiores (ate 1,3 mil px) sao reduzidos na carga pela rotina existente (media de area) e ficam como textura compacta; sem custo novo por quadro (menos desenho: sem texto de contador/setas).
- AUD-PRIV: sem rede nem novos caminhos de leitura alem de ui/consoles/<id>_icon.png ja usados.
- AUD-GATE: test_console_registry agora exige icone existente para os 14 consoles; test_menu (so com GPU, hoje ignorado na CI) foi adaptado a falta das setas e ao novo layout de 5 slots. Nao validado: aparencia no aplicativo, nem o desempenho no Switch.

### Revisao incremental — 25/12/2026 — pacotes de icones de consoles (linhas)

Adiciona tres pacotes opcionais em ui/consoles/styles (`linhas-colorful`, `linhas-light`, `linhas-dark`), cada um com os 14 PNGs `<id>_icon.png` dos consoles registrados, gerados a partir da arte enviada pela usuaria (traco engrossado, recorte ate a borda, lado maior de ate 540 px). Nao ha mudanca de codigo: o carregamento e o de pacotes pessoais ja existente (ui_menu.c, `pacote_contem_icone_console`). Documentado em ui/consoles/styles/README.md. O pacote padrao continua sendo o oficial de ui/consoles.

- AUD-PERF: 42 PNGs de ate 72 KB cada (cerca de 1,3 MB no total, nenhum perto do limite de 64 MiB). So o pacote escolhido e lido, e cada arte e reduzida na carga pela rotina existente (168 x 108 px); sem custo novo por quadro.
- AUD-PRIV: sem rede, sem novos caminhos de leitura e sem dependencias; os nomes dos pacotes seguem a validacao existente (`nome_pacote_valido`).
- AUD-GATE: nao validado no aplicativo (aparencia, selecao do pacote em Customizacao > Consoles) nem os testes da suite, que dependem de SDL2; validado apenas que os PNGs abrem, tem canal alfa e dimensoes dentro de `img_dim`. Licenca: arte da propria usuaria, sem material de terceiros.


### Revisao incremental — 25/12/2026 — pilula e L1/R1 no carrossel de consoles

Desenha uma pilula translucida (mesmo vidro da barra lateral) atras dos icones do cabecalho, com selecao em capsula e as teclas L1/R1 nas pontas; nova opcao "Fundo do carrossel: Pilula / Somente icones" (chave `console_pill=` em fofita.cfg, padrao ligado). L1/R1 do controle (mapeados para `-`/`=` pelo frontend) e cliques nas teclas trocam de console. Remove o contador "(n)" de "Atualizar pacotes" nas duas telas e renomeia "Consoles" para "Carrossel de consoles".

- AUD-PERF: tres retangulos arredondados e dois textos curtos por quadro; sem alocacao nem leitura de disco novas.
- AUD-PRIV: sem rede nem novos caminhos; apenas uma chave inteira nova no arquivo de configuracao, lida com atoi.
- AUD-GATE: nao compilado nem executado neste ambiente (faltam os headers do SDL2); a suite de testes nao foi rodada. Pendente: conferir no aplicativo a aparencia, o clique em L1/R1 e o modal com 5 linhas.
