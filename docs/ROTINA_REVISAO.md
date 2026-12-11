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

## Aplicação automatizada no backend (02/12/2026)

Para `feature/backend-foundation`, o workflow Windows exige:

- Revisão registrada no mesmo commit que alterar código ou pipeline (nova seção `### Revisao incremental` em `docs/AUDITORIA_SEGURANCA.md`), usando diff entre `HEAD^` e `HEAD`.
- Verificação de ações GitHub fixadas por versão imutável, testes negativos de BMP malformado/truncado, falhas na captura de imagens e falha de proteção contra instâncias duplicadas.
- Testes de SRAM, savestates, controle e sessões existentes, pacote com inventário do ambiente, checksum `SHA256SUMS.txt`, procedência e marcador `REVIEW-STATUS.txt`.

Falha em qualquer passo impede o upload do pacote pelo workflow. Este gate **não verifica a qualidade da revisão humana**, não substitui inventário de DLLs, SBOM, análise antimalware ou testes no Switch. Sua abrangência automática é inicialmente esta branch; outras branches precisam incorporar a mesma política antes de serem consideradas equivalentes.

**Endurecimento do gate (02/12/2026):** o workflow do backend usa `fetch-depth: 0` e verifica todos os commits novos a partir do baseline de auditoria `762dbe4`, exigindo registro na auditoria por commit funcional. A verificação de Actions exige SHA completo (40 caracteres). O requisito continua específico desta branch até sua integração revisada nas demais.

**Ferramentas do gate:** declarar `git` explicitamente no ambiente MSYS2 do workflow. A ausência da ferramenta de verificação deve causar falha, nunca dispensa automática de auditoria.

## AUD-PERF / AUD-PRIV / AUD-GATE — critérios obrigatórios (03/12/2026)

**AUD-PERF (escalabilidade e desempenho):** em cada build registrar tempo de compilação, tamanho do executável e inventário de mídias; bloquear arquivo individual de mídia versionada acima de 64 MiB como limite conservador. Preservar testes existentes de memória, tamanho de ROM e estados. Os números FPS, RAM de pico, tempo de abertura, biblioteca grande e carga no Switch **não são medidos pela CI**; definir orçamento somente após baseline em Windows e hardware Switch, com cenário documentado e aprovado. Não bloquear automaticamente por oscilação do runner nem afirmar desempenho aprovado sem medição.

**AUD-PRIV (privacidade):** triar indicadores de credenciais e chaves privadas nos arquivos-texto rastreados, arquivos secretos versionados e texto grande demais para triagem, sem revelar valores nos logs. A cada alteração avaliar dados coletados, ROMs, caminhos de usuário, saves, logs, rede, permissões, retenção e exposição de dados. Falha comprovada ou segredo em fonte bloqueia o build. Triagem por padrões não é análise de fluxo de dados nem assegura ausência de vazamentos.

**AUD-GATE (bloqueio):** job obrigatório `quality-gate` com testes negativos e diff de todos os commits desde baseline, exigindo `### Revisao incremental` com AUD-PERF, AUD-PRIV e AUD-GATE no mesmo commit de código/CI; o job Windows depende dele. Regressões críticas bloqueiam a publicação do artefato. Proteção contra merge em `main` depende de rulesets/branch protection configurados no GitHub, não deste workflow. Distribuição pública permanece bloqueada por auditoria humana, licenças, dependências, análise antimalware e validação multiplataforma.

**Evidências:** `Quality-Report` anexado à execução, `PERF-METRICS.txt` e `QUALITY-STATUS.txt` dentro do ZIP e resultados em `AUDITORIA_SEGURANCA.md`. Itens não medidos ficam explicitamente pendentes.

## Integração e sondas dinâmicas (03/12/2026)

Adicionalmente à triagem estática, os testes de SRAM e savestates são executados com diretório de perfil sintético, verificando exposição de identificadores fictícios em stdout/stderr e coletando tempo de execução sem limite de regressão até haver baseline aprovado. Regras de proteção da `main` requerem ação administrativa, detalhada em `docs/PROTECAO_MAIN.md`. Nunca considerar checks verdes equivalentes a merge ou distribuição autorizada.


## Rotina adicional da Visual Engine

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

## Prevenção contínua (Visual Engine)
Para toda nova dependência ou core, registrar fonte oficial, versão/commit, licença, hash, dependências transitivas e justificativa; revisar antes de integrar. Fixar actions por SHA revisado, registrar versões de ferramentas e inventário do pacote; atualizar de forma deliberada após revisão de avisos de segurança. Não reutilizar binários compilados de origem não verificável. Manter testes negativos de entradas, limites e falhas, sanitizadores e regressões. Corrigir achados confirmados em commits pequenos e registrar teste/risco residual. Para distribuição pública, exigir revisão de cadeia de suprimento, análise antimalware, licenças e procedência; CI e hashes não são certificação. Preservar amostras de incidentes sem executar ou restaurar quarentena.

## Princípios obrigatórios de segurança — Visual Engine
- Minimizing Attack Surface: habilitar apenas formatos, recursos e dependências necessários; justificar exceções e testar remoções. Não apagar DLLs sem verificar imports.
- Defense in Depth: validação antes/depois da decodificação, limites, carregamento restrito, integridade, testes e análise de dependências são camadas complementares.
- Fail-Safe Defaults: rejeitar entradas e origens inválidas, preservar estado anterior em falha, manter distribuição pública bloqueada enquanto riscos relevantes não forem triados. Ausência de resposta ou cobertura não equivale a aprovação.
- Least Privilege: permissões mínimas de CI, sem privilégios adicionais desnecessários no aplicativo.
- Secure by Design e rastreabilidade: mudanças pequenas, revisão de diff, origem e versão explícitas, testes de regressão, inventário e documentação; validar antes de integrar. Não desativar antivírus nem contornar alertas.

## AUD-PERF / AUD-PRIV / AUD-GATE — critérios obrigatórios (03/12/2026)

**AUD-PERF (escalabilidade e desempenho):** em todo build registrar tempo de compilação, tamanho do executável, inventário de mídia versionada e rejeitar asset individual acima de 64 MiB. Preservar regressões existentes de SDL/OpenGL, shaders, ASan/UBSan e testes de core. A medição de FPS, RAM de pico, latência da interface e desempenho dos efeitos **não é feita pelo gate**, exigindo baseline em Windows e Switch real antes de qualquer orçamento de regressão automatizado. Não converter flutuações de CI em bloqueios arbitrários.

**AUD-PRIV (vazamento de dados):** buscar indicadores de credenciais e chaves privadas em fontes versionadas, arquivos secretos e fontes maiores que a capacidade de inspeção, sem imprimir valores. Revisar manualmente por implementação logs, paths de arquivos, imagens de usuário, rede, controles e persistência. Scanner estático não prova ausência de vazamentos nem substitui auditoria de dependências.

**AUD-GATE (bloqueio):** job `quality-gate` exige revisão na auditoria com AUD-PERF, AUD-PRIV e AUD-GATE no mesmo commit de código/CI e executa testes negativos de política. O build Windows depende deste job, além de testes Linux, licenças, librashader e Gambatte. A integração à `main` requer regras de branch configuradas à parte; distribuição pública continua bloqueada até análise antimalware, licenças, origem dos binários e revisão humana.

**Evidências:** `Quality-Report` da CI e `PERF-METRICS.txt` e `QUALITY-STATUS.txt` dentro do pacote. Métricas não medidas e riscos residuais registrados como pendentes.

## Sondas dinâmicas e proteção de integração (03/12/2026)

A Visual Engine coleta tempo total da suite real com ASan/UBSan em Linux, executada em perfil sintético, rejeitando exposição de seu canário em stdout/stderr. A coleta não impõe limites sem baseline em GPU/hardware real. Exigências para proteger a `main` e checklist de PR em `docs/PROTECAO_MAIN.md`; somente administradores autorizados podem ativar rulesets.

## Preservação de funcionalidades (03/12/2026)
Aplicar a regra de colaboração do AGENTS.md a cada implementação, independentemente do autor. Comparar HEAD e baseline funcional; preservar interface, entradas, recursos, estados persistidos, testes e mecanismos de segurança. Pausa de roadmap não autoriza desativação de recurso. Revisar diff final e testar comportamentos existentes além da nova função.
