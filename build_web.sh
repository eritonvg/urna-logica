#!/usr/bin/env bash
# Build independente: nenhum alvo do console carrega o Emscripten.
set -euo pipefail
cd "$(dirname "$0")"
if ! command -v emcc >/dev/null 2>&1; then
    SDK="${EMSDK:-$HOME/repos/emsdk}"
    if [[ ! -f "$SDK/emsdk_env.sh" ]]; then
        printf 'Emscripten nao encontrado. Ative emsdk_env.sh ou defina EMSDK.\n' >&2
        exit 1
    fi
    source "$SDK/emsdk_env.sh"
fi
mkdir -p build/web dist
python3 - <<'PY'
from pathlib import Path
shell = Path('web/index.html').read_text()
shell = shell.replace('<!-- CSS -->', '<style>' + Path('web/style.css').read_text() + '</style>')
shell = shell.replace('<!-- APP -->', '<script>' + Path('web/app.js').read_text() + '</script>')
Path('build/web/shell.html').write_text(shell)
PY
fontes=()
for arquivo in src/*.c; do
    case "$arquivo" in src/main.c|src/jogo.c) ;; *) fontes+=("$arquivo");; esac
done
emcc -std=c99 -Wall -Wextra -pedantic -Werror -O2 -Isrc "${fontes[@]}" \
    --no-entry --shell-file build/web/shell.html \
    -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web \
    -sINITIAL_MEMORY=33554432 -sMAXIMUM_MEMORY=536870912 -sABORTING_MALLOC=0 \
    -sSTACK_SIZE=1048576 -sSTACK_OVERFLOW_CHECK=2 \
    -sEXPORTED_RUNTIME_METHODS='["ccall"]' \
    -o dist/urna_logica.html
printf 'Web: dist/urna_logica.html (HTML unico, WebAssembly embutido, offline).\n'
