# Diretrizes de desenvolvimento do Fofita

Leia docs/ROTINA_REVISAO.md antes de alterar código ou preparar builds. Aplique a revisão incremental a cada mudança, preserve os testes específicos desta branch e registre resultados, riscos e limitações. Não confunda checagem de integridade ou CI com auditoria de segurança. Não altere main diretamente. Não misture funcionalidades de outras frentes sem integração autorizada.

## Gate automatizado (backend)

A branch `feature/backend-foundation` exige revisão incremental documentada **no mesmo commit que altera código ou CI**. A execução `review-gate.sh` e os testes negativos B3 bloqueiam a publicação do artefato se falharem. O resultado de testes não substitui revisão humana, relatório de dependências, licenças ou antimalware.
