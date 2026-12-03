# Proteção da branch main — configuração administrativa necessária

Estado consultado em 03/12/2026: `GET /rulesets` não retornou regras; a conexão GitHub disponível recebeu HTTP 403 ao consultar `branches/main/protection`. **Nenhuma regra administrativa foi criada ou alterada por esta entrega.** A ausência de rulesets visíveis não prova ausência de proteção tradicional.

Em **GitHub → tupinikitten/Fofita → Settings → Rules → Rulesets → New branch ruleset**, criar uma regra ativa com alvo `main` e exigir:
- Pull request antes de integrar, com **pelo menos uma revisão aprovada por pessoa diferente do autor**; invalidar aprovações se commits mudarem.
- Status checks obrigatórios (estáveis após integração dos workflows): `quality-gate` e `windows`; na Visual Engine, também `testes-linux`, `avisos-licenca`, `librashader` e `nucleo-gb-teste` quando fizerem parte da PR. Configurar os checks reais exibidos na PR, não adivinhar nomes.
- Bloquear force push e exclusão da branch; exigir resolução de conversas e histórico atualizado quando apropriado.
- Restringir bypass administrativo e exigir revisão específica de alterações em CI, arquivos de auditoria e manifestos de dependências, conforme as permissões e o plano do repositório.

**Atenção:** as três branches possuem workflows divergentes. Uma PR de integração deve criar um workflow consolidado antes de exigir um conjunto uniforme de checks na `main`. Não marcar a `main` como protegida até confirmar a regra ativa e testar um PR cuja CI falha.

Critérios de integração: nenhuma publicação automática de release; revisão de alterações de dados, logs, path, redes e dependências; testes negativos/sanitizadores conforme a área; desempenho só bloqueia após baseline de hardware aprovado. Medições não executadas devem ficar explícitas na auditoria.
