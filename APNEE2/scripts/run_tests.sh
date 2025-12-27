#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN_APNEE_GEN="$ROOT_DIR/apnee_gen"
BIN_ORACLE="$ROOT_DIR/oracle"
CORPUS_DIR="$ROOT_DIR/tests/generated"
REPORT_DIR="$ROOT_DIR/tests/reports"

usage() {
  echo "Usage: $0 <programme_a_tester> [--regen] [--nb N]" >&2
  echo "  <programme_a_tester>: binaire/script qui produit \"Bon parenthesage\" ou \"Mauvais parenthesage\"" >&2
  echo "  --regen: régénère le corpus" >&2
  echo "  --nb N: nombre d’exemples par variante (défaut 10)" >&2
}

if [[ $# -lt 1 ]]; then usage; exit 1; fi

UT_PROG="$1"; shift || true
REGEN=0
COUNT=10
while [[ $# -gt 0 ]]; do
  case "$1" in
    --regen) REGEN=1; shift;;
    --nb) COUNT="${2:-10}"; shift 2;;
    *) echo "Option inconnue: $1" >&2; usage; exit 1;;
  esac
done

mkdir -p "$CORPUS_DIR" "$REPORT_DIR"

# Compiler apnee_gen et oracle si nécessaire
if [[ ! -x "$BIN_APNEE_GEN" ]]; then
  echo "[build] Compilation apnee_gen"
  (cd "$ROOT_DIR" && make >/dev/null)
fi
if [[ ! -x "$BIN_ORACLE" ]]; then
  echo "[build] Compilation oracle"
  gcc -std=c11 -O2 -Wall -Wextra -Wpedantic "$ROOT_DIR/src/oracle.c" -o "$BIN_ORACLE" || {
    echo "Erreur compilation oracle" >&2; exit 2; }
fi

gen_set() {
  local mode="$1" sub="$2" args="$3" prefix="$4" count="$5"
  local dir="$CORPUS_DIR/$mode/$sub"
  mkdir -p "$dir"
  if [[ "$REGEN" -eq 1 ]]; then rm -f "$dir"/*.txt 2>/dev/null || true; fi
  local i=1
  while [[ $i -le $count ]]; do
    local seed=$i
    local out
    out="$($BIN_APNEE_GEN $mode $args --graine "$seed" -n 1)" || true
    printf "%s\n" "$out" > "$dir/${prefix}-${i}.txt"
    i=$((i+1))
  done
}

echo "[gen] Génération du corpus dans $CORPUS_DIR"
gen_set len longueur_min--20    "--longueur-min 20"  L20 "$COUNT"
gen_set len longueur_min--40    "--longueur-min 40"  L40 "$COUNT"
gen_set len parens--only-parens "--longueur-min 30 --parentheses \(\)" L30P "$COUNT"

gen_set depth prof--2  "--profondeur-min 2 --longueur-cible 24"  D2 "$COUNT"
gen_set depth prof--4  "--profondeur-min 4 --longueur-cible 36"  D4 "$COUNT"
gen_set depth prof--6  "--profondeur-min 6 --longueur-cible 48"  D6 "$COUNT"

gen_set bad extra_close    "--type extra_close --base 40"  BEC "$COUNT"
gen_set bad missing_close  "--type missing_close --base 40" BMC "$COUNT"
gen_set bad mismatch       "--type mismatch --base 40"      BMM "$COUNT"
gen_set bad misorder       "--type misorder --base 40"      BMO "$COUNT"

# Exécute le programme sous test sur un fichier d’entrée, écrit la sortie dans un fichier
run_ut() {
  local input="$1" output="$2"
  # Essai 1: passer le chemin en argument
  if "$UT_PROG" "$input" > "$output" 2>/dev/null; then
    [[ -s "$output" ]] && return 0
  fi
  # Essai 2: passer l’entrée via stdin
  if cat "$input" | "$UT_PROG" > "$output" 2>/dev/null; then
    [[ -s "$output" ]] && return 0
  fi
  return 1
}

echo "[run] Lancement des tests avec: $UT_PROG"
report_csv="$REPORT_DIR/report_$(date +%Y%m%d_%H%M%S).csv"
echo "category,case,input,oracle,program,ok" > "$report_csv"

total=0; ok=0
shopt -s nullglob
for mode in len depth bad; do
  for sub in "$CORPUS_DIR/$mode"/*; do
    [[ -d "$sub" ]] || continue
    for f in "$sub"/*.txt; do
      total=$((total+1))
      tmp_out="$(mktemp)"
      if ! run_ut "$f" "$tmp_out"; then
        prog="(ECHEC_EXEC)"
      else
        prog="$(head -n1 "$tmp_out" | tr -d '\r')"
      fi
      # Normaliser la sortie programme en fichier pour oracle
      echo "$prog" > "$tmp_out"
      if "$BIN_ORACLE" "$f" "$tmp_out" >/dev/null; then
        verdict=OK; ok=$((ok+1)); oracle_truth="match"
      else
        verdict=ERREUR; oracle_truth="mismatch"
      fi
      echo "${mode},$(basename "$sub"),$(basename "$f"),${oracle_truth},${prog},${verdict}" >> "$report_csv"
      rm -f "$tmp_out"
    done
  done
done

echo "[summary] $ok / $total tests OK"
echo "[report] $report_csv"