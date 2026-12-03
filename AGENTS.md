# Diretrizes de desenvolvimento do Fofita

Leia docs/ROTINA_REVISAO.md antes de alterar código ou preparar builds. Aplique a revisão incremental a cada mudança, preserve os testes específicos desta branch e registre resultados, riscos e limitações. Não confunda checagem de integridade ou CI com auditoria de segurança. Não altere main diretamente. Não misture funcionalidades de outras frentes sem integração autorizada.

## Gate do frontend

Na branch `feature/ui-next`, cada commit de codigo ou CI exige nova secao de auditoria no mesmo commit. O workflow bloqueia pacotes se os testes negativos de PNG ou os controles de revisao falharem. Nao transferir automaticamente aprovacoes de `feature/backend-foundation` ou `feature/visual-engine`.

## AUD-PERF, AUD-PRIV, AUD-GATE

Toda alteração do frontend deve cumprir os três critérios de `docs/ROTINA_REVISAO.md` e os testes de assets/tema existentes. `quality-gate` é pré-requisito do pacote Windows; CI verde não substitui análise de desempenho, proteção de dados ou revisão humana.
