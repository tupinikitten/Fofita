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
