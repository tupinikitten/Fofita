#!/usr/bin/env bash
# Rastreabilidade por commit na branch backend. Nao e certificacao de seguranca.
set -euo pipefail

for required in AGENTS.md docs/ROTINA_REVISAO.md docs/AUDITORIA_SEGURANCA.md \
  tests/test_thumbnail_security.c tests/test_instance_guard_policy.c \
  thumbnail_bmp.c instance_guard_policy.c; do
  if [[ ! -s "$required" ]]; then
    echo "::error::Arquivo de politica ou teste obrigatorio ausente: $required"
    exit 1
  fi
done

# Qualquer Action precisa usar um SHA de commit com exatamente 40 hex.
uses_count=0
while IFS= read -r line; do
  uses_count=$((uses_count+1))
  ref="${line##*@}"
  ref="${ref%% *}"
  if [[ ! "$ref" =~ ^[0-9a-f]{40}$ ]]; then
    echo "::error::Action sem SHA completo e imutavel: $line"
    exit 1
  fi
done < <(grep -RE '^[[:space:]]*uses:[[:space:]]*[^[:space:]]+@' .github/workflows)
if ((uses_count==0)); then
  echo "::error::Nenhuma GitHub Action encontrada para verificar"
  exit 1
fi

head_branch="${GITHUB_HEAD_REF:-${GITHUB_REF_NAME:-}}"
if [[ "$head_branch" == "feature/backend-foundation" ]]; then
  # Baseline auditada da politica. Examina TODA a sequencia de commits,
  # evitando passar um commit nao revisado apenas por adicionar docs depois.
  baseline="762dbe4141cfd2cd9e5f841f62af4013db9ad12a"
  if ! git cat-file -e "$baseline^{commit}" ||
     ! git merge-base --is-ancestor "$baseline" HEAD; then
    echo "::error::Baseline de auditoria ausente/divergente; precisa checkout completo"
    exit 1
  fi
  while IFS= read -r commit; do
    [[ -n "$commit" ]] || continue
    changed=$(git diff-tree --no-commit-id --name-only -r "$commit")
    if printf '%s\n' "$changed" |
       grep -Eq '(^|/)[^/]+\.(c|h)$|^\.github/(workflows|scripts)/'; then
      if ! printf '%s\n' "$changed" |
            grep -Fxq 'docs/AUDITORIA_SEGURANCA.md'; then
        echo "::error::Commit $commit mudou codigo/pipeline sem registrar revisao"
        exit 1
      fi
      if ! git show --format= "$commit" -- docs/AUDITORIA_SEGURANCA.md |
           grep -qE '^\+### Revisao incremental'; then
        echo "::error::Commit $commit nao incluiu secao de revisao incremental"
        exit 1
      fi
    fi
  done < <(git rev-list --reverse "$baseline..HEAD")
fi
echo "Politica de revisao e cadeia de commits do backend: OK"
