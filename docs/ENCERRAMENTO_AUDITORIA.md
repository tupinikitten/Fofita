# Consolidação da auditoria de segurança — Visual Engine
Data de referência: 30/11/2026 (Recife). Escopo exclusivo: feature/visual-engine. Encerramento operacional condicionado às últimas verificações; não é certificação de segurança nem autorização de distribuição.

## Evidências e resultados
| Intervenção | Evidência | Estado |
|---|---|---|
| SEG-01 a SEG-08: loaders, procedência, CI, ROMs, API, imagens, configurações | CI 46535446195 | Correções iniciais aprovadas; riscos residuais permanecem |
| Pré-validação PNG/JPEG/GIF | CI 46540239656 | Aprovada |
| SBOM e OSV nativo | CI 46542046729 | Aprovados, cobertura parcial |
| SDL2_image minimalista e PE | CI 46545306450 | 31 para 11 componentes de software; 10 binários; JXL/AVIF/WebP/TIFF ausentes; ASLR/NX/alta entropia 10/10, CFG flag 0/10 |
| Rust, Cargo.lock e evidência de compilação | CI 46549744625 | 12 alertas no lockfile; 4 observados na compilação |
| Testes funcionais e Defender | Relato da usuária sobre build 46549744625 | Sem regressões percebidas nem novo alerta; não é análise independente |
| Crossbeam-epoch 0.9.20 | CI 46556281453 | Todos jobs aprovados; RUSTSEC-2026-0204 não reapareceu no relatório; 11 alertas restantes, 3 observados na compilação (avisos de manutenção) |
| Limpeza de legado | Commit 4b2d6a9, árvore verificada, CI 46556958567 | 67 arquivos, 95.462.043 bytes retirados do checkout; CI ainda em execução na última consulta |
| Schema oficial CycloneDX 1.6 | Commit 8d78b94, CI 46557232512 | Implementação concluída; CI ainda em execução na última consulta |

## Critérios para retomada do editor
- Confirmar CI completo da limpeza e da validação formal; verificar linha de sucesso do schema e relatório Rust sem retorno do alerta Crossbeam.
- Confirmar que não há nova falha material ou regressão nos testes. A build posterior à atualização Rust ainda requer teste manual em ambiente autorizado, com proteção ativa. Não executar se houver alerta.
- Manter revisão incremental de segurança a cada mudança, sem abrir nova rodada geral por achados de manutenção já triados.
- Retomar V2.5c (prévia animada original com runtime real, sem ROM, refinamento do editor), depois CRT e LCD GBC, apenas na branch de trabalho.

## Riscos residuais e bloqueio de distribuição pública
- Defender: três incidentes anteriores, remediação relatada; causa e parecer oficial Microsoft não confirmados. Preservar evidências sem execução ou restauração de quarentena. Análise antimalware independente pendente.
- Native cores e codecs não isolados em sandbox; limites não garantem ausência de falhas de decodificação. DLLs e diretórios graváveis/reparse points, imports de inicialização e cargas dinâmicas merecem revisão.
- OSV não prova cobertura integral; patches do MSYS2, pacotes/runners variáveis, grafo transitivo e linkage Rust não completamente determinados. Revisar lockfile efetivo e avisos de licença após atualização. Avisos de manutenção bincode/paste/smartstring mantidos, não suprimidos. Outros oito alertas do lockfile não observados na compilação atual, reavaliar ao mudar features/alvos.
- Inventário PE é estático e gerado no CI, não independente; flags não comprovam eficácia. Avaliar CFG e assinatura digital conforme ferramentas/plataformas.
- SBOM marcado incompleto, mesmo após validação de schema. Revisar licenças, assets, cores GPL e compatibilidade com licença pretendida; ROM antiga permanece no histórico e eventualmente outras branches, sem expurgo autorizado.
- Não publicar ou integrar à main sem revisão específica, licenças e avaliação dos incidentes. A retomada do desenvolvimento não elimina essas obrigações.

## Decisão
Escopo corretivo operacional em fase de encerramento, condicionado aos critérios acima. Nenhuma nova funcionalidade foi introduzida nesta consolidação. Manter docs/ROTINA_REVISAO.md como regra permanente.

## Confirmação de encerramento técnico — 01/12/2026
CI 46556958567 (limpeza) e CI 46683801106 (schema corrigido) concluídos com sucesso em todos jobs. Log Windows 142776118113 confirma `CycloneDX 1.6: schema validado`; Rust: 11 matches_review, 449 no_matches_coverage_unknown, 19 unmapped. Correção Crossbeam permanece aprovada. Todos os critérios automatizados desta fase foram cumpridos. Encerrada a fase corretiva técnica; teste manual da build final ainda pendente, mantendo proteção ativa e sem executar em caso de alerta. Retomar implementação V2.5c em desenvolvimento, com validação manual antes de aprovar a nova build funcional. Distribuição pública continua bloqueada pelas pendências já registradas. Não é parecer antimalware.
