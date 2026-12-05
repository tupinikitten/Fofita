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
