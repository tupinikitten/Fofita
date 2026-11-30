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
