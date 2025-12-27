#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN_ORACLE="$ROOT_DIR/oracle"

usage() {
  echo "Usage: $0 <fichier_entrees> [dossier_sortie]" >&2
  echo "  <fichier_entrees>: texte avec une chaîne par ligne" >&2
  echo "  dossier_sortie (optionnel): destination des tests (défaut: tests/from_file/<nom_fichier>)" >&2
}

if [[ $# -lt 1 ]]; then usage; exit 1; fi
IN_FILE="$1"; shift || true
[[ -f "$IN_FILE" ]] || { echo "Fichier introuvable: $IN_FILE" >&2; exit 1; }

BASE="$(basename "$IN_FILE")"
OUT_DIR="${1:-$ROOT_DIR/tests/from_file/${BASE%.*}}"
mkdir -p "$OUT_DIR"

# Compiler oracle si besoin
if [[ ! -x "$BIN_ORACLE" ]]; then
  echo "[build] Compilation oracle"
  gcc -std=c11 -O2 -Wall -Wextra -Wpedantic "$ROOT_DIR/src/oracle.c" -o "$BIN_ORACLE"
fi

echo "[make] Génération des tests dans $OUT_DIR à partir de $IN_FILE"
idx=1
while IFS= read -r line || [[ -n "$line" ]]; do
  in_path="$OUT_DIR/input_${idx}.txt"
  exp_path="$OUT_DIR/expected_${idx}.txt"
  echo "$line" > "$in_path"

  tmp_out="$(mktemp)"
  echo "Bon parenthesage" > "$tmp_out"
  if "$BIN_ORACLE" "$in_path" "$tmp_out" >/dev/null 2>&1; then
    echo "Bon parenthesage" > "$exp_path"
  else
    echo "Mauvais parenthesage" > "$tmp_out"
    if "$BIN_ORACLE" "$in_path" "$tmp_out" >/dev/null 2>&1; then
      echo "Mauvais parenthesage" > "$exp_path"
    else
      echo "INDETERMINE" > "$exp_path"
    fi
  fi
  rm -f "$tmp_out"
  idx=$((idx+1))
done < "$IN_FILE"

echo "[done] Créé $((idx-1)) cas dans $OUT_DIR"
