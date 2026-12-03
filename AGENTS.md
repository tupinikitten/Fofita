# Diretrizes de desenvolvimento do Fofita

Leia docs/ROTINA_REVISAO.md antes de alterar código ou preparar builds. Aplique a revisão incremental a cada mudança, preserve os testes específicos desta branch e registre resultados, riscos e limitações. Não confunda checagem de integridade ou CI com auditoria de segurança. Não altere main diretamente. Não misture funcionalidades de outras frentes sem integração autorizada.

## AUD-PERF, AUD-PRIV, AUD-GATE

Aplicar os três critérios de `docs/ROTINA_REVISAO.md` em cada alteração. O job Windows depende de `quality-gate`; preservar a revisão humana, testes de GPU e procedência. CI verde não comprova FPS, privacidade nem ausência de malware.
