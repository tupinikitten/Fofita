# Rotina obrigatória de revisão do Fofita

Decisão de 28/11/2026: revisar de forma incremental, não apenas após incidentes.

| Momento | Verificação mínima |
| --- | --- |
| Cada implementação | Revisar diff, limites de entrada, memória, recursos, erros, fallback, permissões e impacto sobre dados. |
| Cada commit funcional | Testes de regressão relevantes, compatibilidade, persistência e padrões; registrar o que não foi testado. |
| Cada build | Conferir CI, versões, procedência das dependências e SHA-256; investigar alterações inesperadas. |
| Cada etapa do roadmap | Revisar módulos afetados, segurança e desempenho; registrar validação manual e pendências. |
| Antes da integração à main | Revisão cruzada, CI aprovado e regressões das frentes integradas. |
| Antes de distribuição pública | Auditoria de segurança, licenças, procedência de binários, análise antimalware e pendências de incidentes. |

Não tratar CI verde como prova de segurança. Não desativar antivírus nem alterar código para contornar detecções. Preservar artefatos e hashes, investigar a causa e encaminhar possíveis falsos positivos ao fornecedor. Não declarar aprovado o que não foi medido. Manter alterações nas branches de trabalho e main protegida. Registrar resultados e limitações no plano correspondente. A detecção anterior do Defender permanece sem confirmação oficial; builds de desenvolvimento não equivalem a autorização de distribuição pública.

## Prevenção contínua (todas as frentes)
Para toda nova dependência ou core, registrar fonte oficial, versão/commit, licença, hash, dependências transitivas e justificativa; revisar antes de integrar. Fixar actions por SHA revisado, registrar versões de ferramentas e inventário do pacote; atualizar de forma deliberada após revisão de avisos de segurança. Não reutilizar binários compilados de origem não verificável. Manter testes negativos de entradas, limites e falhas, sanitizadores e regressões. Corrigir achados confirmados em commits pequenos e registrar teste/risco residual. Para distribuição pública, exigir revisão de cadeia de suprimento, análise antimalware, licenças e procedência; CI e hashes não são certificação. Preservar amostras de incidentes sem executar ou restaurar quarentena.

## Princípios obrigatórios de segurança — todas as frentes
- Minimizing Attack Surface: habilitar apenas formatos, recursos e dependências necessários; justificar exceções e testar remoções. Não apagar DLLs sem verificar imports.
- Defense in Depth: validação antes/depois da decodificação, limites, carregamento restrito, integridade, testes e análise de dependências são camadas complementares.
- Fail-Safe Defaults: rejeitar entradas e origens inválidas, preservar estado anterior em falha, manter distribuição pública bloqueada enquanto riscos relevantes não forem triados. Ausência de resposta ou cobertura não equivale a aprovação.
- Least Privilege: permissões mínimas de CI, sem privilégios adicionais desnecessários no aplicativo.
- Secure by Design e rastreabilidade: mudanças pequenas, revisão de diff, origem e versão explícitas, testes de regressão, inventário e documentação; validar antes de integrar. Não desativar antivírus nem contornar alertas.

## Aplicacao obrigatoria no frontend (03/12/2026)

Em `feature/ui-next`, o GitHub Actions verifica toda a sequencia de commits desde `e96aabd`, exige `### Revisao incremental` no proprio commit de codigo ou pipeline, Actions por SHA completo, integridade de 18 PNGs dos presets Light/Dark/Colorful e fixtures negativas (falso PNG, arquivo ausente, truncado e dimensoes excessivas). O pacote recebe `REVIEW-STATUS.txt` com auditoria externa pendente. Falhas impedem a publicacao do build.

A verificacao e estaticamente limitada aos assets canonicos: nao substitui auditoria de decodificadores, entradas de usuario, seguranca de bibliotecas e licencas. A separacao de branches e preservada.

## AUD-PERF / AUD-PRIV / AUD-GATE — critérios obrigatórios (03/12/2026)

**AUD-PERF (escalabilidade e desempenho):** em cada build registrar tempo de compilação, tamanho do executável e inventário de mídias; bloquear arquivo individual de mídia versionada acima de 64 MiB (limite conservador). Manter testes de presets, dimensionamento e integridade. FPS, RAM de pico, tempo de abertura, navegação de bibliotecas grandes e carga no Switch **não estão medidos na CI**. Definir orçamento de desempenho após baseline aprovado em hardware real. Não bloquear por oscilação não calibrada do runner.

**AUD-PRIV (privacidade):** triar indicadores de credenciais nos arquivos-texto versionados, nomes secretos e arquivos grandes demais para triagem, sem revelar valores nos logs. Revisar por implementação dados usados pelo frontend, caminhos de usuário, configurações, capas, logs, rede, permissões e retenção. Achados evidentes bloqueiam o build, mas scanner por padrões não comprova ausência de vazamentos.

**AUD-GATE (bloqueio):** job `quality-gate` com testes negativos e revisão de commits desde baseline, exigindo `### Revisao incremental` com AUD-PERF, AUD-PRIV e AUD-GATE no mesmo commit de código/CI. A job Windows só publica pacote se o gate e a CI existente passarem. Proteção contra integração à `main` exige regras de repositório adicionais; distribuição pública ainda depende de auditoria humana, licenças, análise antimalware e testes físicos aplicáveis.

**Evidências:** anexo `Quality-Report`, arquivos `PERF-METRICS.txt` e `QUALITY-STATUS.txt` no ZIP, e entradas no histórico de auditoria. Nenhuma medição inexistente pode ser declarada aprovada.

## Sondas e integração (03/12/2026)

A CI do frontend coleta três amostras do teste real de assets com perfil falso, bloqueia exposição de canários de ambiente na saída e registra sua latência, sem fingir benchmark FPS. Configuração administrativa de proteção da `main` está detalhada em `docs/PROTECAO_MAIN.md` e requer aprovação humana; template de PR acompanha este contrato.
