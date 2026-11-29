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
