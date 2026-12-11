#!/usr/bin/env bash
set -euo pipefail

# Codespaces Linux: validar sintaxe dos modulos portaveis.
# libretro_core.c usa LoadLibrary/GetProcAddress do Windows e e compilado
# no job Windows do GitHub Actions.
cd "$(dirname "$0")/.."
mapfile -t FLAGS < <(pkg-config --cflags sdl2 SDL2_image | tr ' ' '\n' | grep -v '^$')
files=(
  cartridge_style.c console_registry.c core_content.c core_paths.c save_manager.c state_store.c image_processor.c input.c input_rules.c input_bindings.c input_latch.c
  mini_frontend.c game_session.c ui_carousel.c ui_cards.c ui_game_view.c ui_menu.c ui_quick_menu.c state_thumbnail.c
  ui_text.c ui_theme.c video_audio.c thumbnail_bmp.c instance_guard_policy.c
  game_video.c shader_manager.c slang_backend.c video_math.c video_config.c ui_wallpaper.c margem_arte.c
  cartridge_color.c cartridge_color_ui.c cartridge_visual.c previa_cena.c ui_shapes.c core_gl.c
)
for file in "${files[@]}"; do
  echo "Checando $file"
  gcc -std=gnu11 -fsyntax-only -Wall -Wextra "${FLAGS[@]}" "$file"
done
echo "Sintaxe dos modulos portaveis OK."
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT
gcc -std=gnu11 -Wall -Wextra -Werror -o "$test_dir/test_game_session" \
  game_session.c tests/test_game_session.c
"$test_dir/test_game_session"
gcc -std=gnu11 -Wall -Wextra -Werror -o "$test_dir/test_core_content" \
  core_content.c tests/test_core_content.c
"$test_dir/test_core_content"
gcc -std=gnu11 -Wall -Wextra -Werror -o "$test_dir/test_core_paths" \
  core_paths.c tests/test_core_paths.c
"$test_dir/test_core_paths"
gcc -std=gnu11 -Wall -Wextra -Werror -o "$test_dir/test_console_registry" \
  console_registry.c tests/test_console_registry.c
"$test_dir/test_console_registry"
gcc -std=gnu11 -Wall -Wextra -Werror -o "$test_dir/test_save_manager" \
  save_manager.c tests/test_save_manager.c
"$test_dir/test_save_manager"
gcc -std=gnu11 -Wall -Wextra -Werror -o "$test_dir/test_state_store" \
  state_store.c tests/test_state_store.c
"$test_dir/test_state_store"
gcc -std=gnu11 -Wall -Wextra -Werror "${FLAGS[@]}" -o "$test_dir/test_input_rules" \
  input_rules.c tests/test_input_rules.c
"$test_dir/test_input_rules"
gcc -std=gnu11 -Wall -Wextra -Werror "${FLAGS[@]}" -o "$test_dir/test_input_bindings" \
  input_bindings.c tests/test_input_bindings.c $(pkg-config --libs sdl2)
"$test_dir/test_input_bindings"
gcc -std=gnu11 -Wall -Wextra -Werror "${FLAGS[@]}" -o "$test_dir/test_input_latch" \
  input_latch.c tests/test_input_latch.c
"$test_dir/test_input_latch"
gcc -std=gnu11 -Wall -Wextra -Werror -o "$test_dir/test_instance_policy" \
  instance_guard_policy.c tests/test_instance_guard_policy.c
"$test_dir/test_instance_policy"
gcc -std=gnu11 -Wall -Wextra -Werror "${FLAGS[@]}" -o "$test_dir/test_thumbnail_security" \
  thumbnail_bmp.c state_thumbnail.c tests/test_thumbnail_security.c \
  $(pkg-config --libs sdl2)
"$test_dir/test_thumbnail_security"
echo "Compilacao Windows deve ser validada no Actions."
