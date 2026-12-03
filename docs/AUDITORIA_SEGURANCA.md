# Auditoria de segurança — feature/backend-foundation

Início: 01/12/2026. Referência: correções e relatório da feature/visual-engine (snapshot 03b710108401f0d9356f08704e54a503bed158fe). Escopo independente; nenhuma integração funcional autorizada nesta etapa. A aprovação da Visual Engine não se transfere automaticamente.

| Controle | Estado inicial |
|---|---|
| Rotina incremental e princípios de segurança | Aplicados nesta etapa |
| Actions fixadas por SHA | Aplicadas nesta etapa; CI pendente |
| SHA-256 e procedência do pacote | Já existentes; revalidar |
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
