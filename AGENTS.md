# Diretrizes de desenvolvimento do Fofita

Leia docs/ROTINA_REVISAO.md antes de alterar código ou preparar builds. Aplique a revisão incremental a cada mudança, preserve os testes específicos desta branch e registre resultados, riscos e limitações. Não confunda checagem de integridade ou CI com auditoria de segurança. Não altere main diretamente. Não misture funcionalidades de outras frentes sem integração autorizada.

## AUD-PERF, AUD-PRIV, AUD-GATE

Aplicar os três critérios de `docs/ROTINA_REVISAO.md` em cada alteração. O job Windows depende de `quality-gate`; preservar a revisão humana, testes de GPU e procedência. CI verde não comprova FPS, privacidade nem ausência de malware.

## Preservacao de funcionalidades e colaboracao
Antes de editar, consultar HEAD real, commits recentes (inclusive de outras IAs), diff e testes da branch. Inventariar comportamentos afetados; usar alterações mínimas sobre o HEAD, nunca versões antigas de arquivos. Não remover, ocultar, desativar ou substituir funcionalidade existente sem autorização explícita. Pausar desenvolvimento significa preservar o comportamento atual, não desativá-lo. Comparar diff final com baseline estável e registrar regressões e testes pendentes. Se houver mudança concorrente, interromper atualização e reconciliar sem force-push.
