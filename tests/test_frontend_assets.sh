#!/usr/bin/env bash
set -euo pipefail
v=.github/scripts/validate-ui-assets.sh
bash "$v" ui/styles
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
source=ui/styles/light/icons/trophy_icon_light.png
cp "$source" "$tmp/good.png"
bash "$v" --single "$tmp/good.png"
printf 'conteudo invalido' > "$tmp/fake.png"
if bash "$v" --single "$tmp/fake.png"; then echo "::error::PNG falso aceito"; exit 1; fi
head -c 20 "$source" > "$tmp/truncated.png"
if bash "$v" --single "$tmp/truncated.png"; then echo "::error::PNG truncado aceito"; exit 1; fi
cp "$source" "$tmp/huge.png"
printf '\000\000\377\377' | dd of="$tmp/huge.png" bs=1 seek=16 conv=notrunc status=none
if bash "$v" --single "$tmp/huge.png"; then echo "::error::IHDR excessivo aceito"; exit 1; fi
if bash "$v" --single "$tmp/missing.png"; then echo "::error::Arquivo ausente aceito"; exit 1; fi
echo "PNG: fixtures negativas e asset real OK"
