#!/usr/bin/env bash
# Revisao incremental obrigatoria no backend; nao equivale a parecer de seguranca.
set -euo pipefail
test -s AGENTS.md
test -s docs/ROTINA_REVISAO.md
test -s docs/AUDITORIA_SEGURANCA.md
test -s tests/test_thumbnail_security.c
test -s tests/test_instance_guard_policy.c
test -s thumbnail_bmp.c
test -s instance_guard_policy.c

# Impede substituicao silenciosa de actions versionadas por tags mutaveis.
if grep -REn '^[[:space:]]*uses:[[:space:]]*[^[:space:]#]+@(v[0-9]+|main|master)([[:space:]#]|$)' .github/workflows; then
  echo "::error::GitHub Actions precisam estar fixadas em SHA completo"
  exit 1
fi

# No backend, um commit que toca codigo ou pipeline deve trazer sua propria
# evidencia de revisao no mesmo diff. Checkouts precisam fetch-depth >= 2.
head_branch="${GITHUB_HEAD_REF:-${GITHUB_REF_NAME:-}}"
if [[ "$head_branch" == "feature/backend-foundation" ]]; then
  git rev-parse HEAD^ >/dev/null || {
    echo "::error::Impossivel conferir o diff: historico insuficiente"
    exit 1
  }
  changed=$(git diff --name-only HEAD^ HEAD)
  if printf '%s\n' "$changed" |
      grep -Eq '(^|/)[^/]+\.(c|h)$|^\.github/(workflows|scripts)/'; then
    if ! printf '%s\n' "$changed" |
          grep -Fxq 'docs/AUDITORIA_SEGURANCA.md'; then
      echo "::error::Mudancas de codigo exigem revisao na AUDITORIA_SEGURANCA.md no mesmo commit"
      exit 1
    fi
    if ! git diff HEAD^ HEAD -- docs/AUDITORIA_SEGURANCA.md |
         grep -qE '^\+### Revisao incremental'; then
      echo "::error::Adicione uma nova secao '### Revisao incremental' com testes e riscos"
      exit 1
    fi
  fi
fi
echo "Gate de rastreabilidade e politicas B3: OK"
