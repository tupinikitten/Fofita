#!/usr/bin/env bash
set -euo pipefail
for file in AGENTS.md docs/ROTINA_REVISAO.md docs/AUDITORIA_SEGURANCA.md .github/scripts/review-gate-frontend.sh .github/scripts/validate-ui-assets.sh tests/test_frontend_assets.sh; do
  test -s "$file" || { echo "::error::Ausente: $file"; exit 1; }
done
count=0
while IFS= read -r line; do
  count=$((count+1))
  ref=$(printf '%s\n' "$line" | sed -E 's/.*@([^ #]+).*/\1/')
  [[ "$ref" =~ ^[0-9a-f]{40}$ ]] || { echo "::error::Action sem SHA imutavel: $line"; exit 1; }
done < <(grep -RE '^[[:space:]]*(- )?uses:[[:space:]]*[^[:space:]]+@' .github/workflows)
((count>0)) || { echo "::error::Nenhuma Action analisada"; exit 1; }
if [[ "$GITHUB_HEAD_REF" == "feature/ui-next" || "$GITHUB_REF_NAME" == "feature/ui-next" ]]; then
  baseline=e96aabd97f7656e21f3ef17eb11f7ae4cca982f1
  if ! git cat-file -e "$baseline^{commit}" || ! git merge-base --is-ancestor "$baseline" HEAD; then
    echo "::error::Historico ou baseline ausente"; exit 1
  fi
  while IFS= read -r commit; do
    [[ -n "$commit" ]] || continue
    changed=$(git diff-tree --no-commit-id --name-only -r "$commit")
    if printf '%s\n' "$changed" | grep -Eq '(^|/)[^/]+\.(c|h|sh)$|^\.github/(scripts|workflows)/'; then
      printf '%s\n' "$changed" | grep -Fxq 'docs/AUDITORIA_SEGURANCA.md' || {
        echo "::error::Commit $commit sem auditoria"; exit 1; }
      git show --format= "$commit" -- docs/AUDITORIA_SEGURANCA.md | grep -qE '^\+### Revisao incremental' || {
        echo "::error::Commit $commit sem nova revisao incremental"; exit 1; }
    fi
  done < <(git rev-list --reverse --no-merges "$baseline..HEAD")
fi
echo "Frontend audit gate: OK"
