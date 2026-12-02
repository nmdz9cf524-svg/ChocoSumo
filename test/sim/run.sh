#!/usr/bin/env bash
# Simulacion del sketch en el PC: concatena las pestañas como el IDE de
# Arduino (principal primero, luego en orden alfabetico), compila con g++
# junto a las pruebas y las ejecuta. Uso: bash test/sim/run.sh
set -euo pipefail
AQUI="$(cd "$(dirname "$0")" && pwd)"
SK="$AQUI/../../supernova/sumov4TETASSUPREMOpene"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
{
  echo '#include "arduino_stub.h"'
  for f in sumov4TETASSUPREMOpene AntiBandera Ataque Busqueda Imprimir Movimiento; do
    echo "#line 1 \"$f.ino\""; cat "$SK/$f.ino"; echo
  done
} > "$TMP/sketch.cpp"
g++ -std=gnu++11 -Wall -Wextra -I"$AQUI" -o "$TMP/pruebas" "$TMP/sketch.cpp" "$AQUI/test_antibandera.cpp"
"$TMP/pruebas"
