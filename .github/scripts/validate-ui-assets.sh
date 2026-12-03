#!/usr/bin/env bash
set -euo pipefail
validate_png() {
  local path="$1" size sig chunk bytes a b c d e f g h w ht
  test -f "$path" || return 1
  size=$(wc -c < "$path")
  ((size>=33 && size<=8388608)) || return 1
  sig=$(od -An -v -tx1 -N8 "$path" | tr -d ' \n')
  [[ "$sig" == "89504e470d0a1a0a" ]] || return 1
  chunk=$(od -An -v -tx1 -j12 -N4 "$path" | tr -d ' \n')
  [[ "$chunk" == "49484452" ]] || return 1
  bytes=$(od -An -v -tu1 -j16 -N8 "$path")
  read -r a b c d e f g h <<< "$bytes"
  w=$((a*16777216+b*65536+c*256+d))
  ht=$((e*16777216+f*65536+g*256+h))
  ((w>0 && ht>0 && w<=4096 && ht<=4096 && w*ht<=16777216)) || return 1
}
if [[ "$1" == "--single" ]]; then
  [[ $# == 2 ]] || exit 2
  validate_png "$2"
  exit $?
fi
[[ $# -le 1 ]] || exit 2
root=ui/styles
if [[ $# == 1 ]]; then root="$1"; fi
for preset in light dark colorful; do
  for name in trophy settings filter heart bucket out; do
    file="$root/$preset/icons/$name"_icon_"$preset".png
    validate_png "$file" || { echo "::error::Imagem invalida: $file"; exit 1; }
  done
done
if find "$root" -path '*/icons/*_icon.png' -type f | grep -q .; then
  echo "::error::Icone legado encontrado"; exit 1
fi
echo "18 PNGs canonicos: OK"
