#!/bin/sh
# Teste de ponta a ponta da CLI com conversores falsos (nao exige jogos reais).
set -eu
RF="$1"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
mkdir "$T/bin" "$T/jogos" "$T/lento"

falhar() { echo "falhou: $1" >&2; exit 1; }
esperar_codigo() {
    esperado=$1
    shift
    obtido=0
    "$@" >"$T/saida.txt" 2>&1 || obtido=$?
    [ "$obtido" -eq "$esperado" ] || { cat "$T/saida.txt"; falhar "codigo $obtido em: $*"; }
}

printf '#!/bin/sh\necho "Compressing, 50.0%% complete"\ncp "$3" "$5"\n' >"$T/bin/chdman"
printf '#!/bin/sh\necho x >"$3"\nexec sleep 30\n' >"$T/bin/maxcso"
chmod +x "$T/bin/chdman" "$T/bin/maxcso"
PATH="$T/bin:$PATH"

printf 'SYSTEM.CNF BOOT2' >"$T/jogos/ps2.iso"
printf 'rom' >"$T/jogos/a.sfc"
printf 'x' >"$T/jogos/hack.cdi"
printf 'UMD_DATA.BIN' >"$T/lento/psp.iso"

esperar_codigo 0 "$RF"
esperar_codigo 0 "$RF" --version
esperar_codigo 2 "$RF" compress
esperar_codigo 2 "$RF" inexistente
esperar_codigo 1 "$RF" identify "$T/nada"
esperar_codigo 0 "$RF" identify "$T/jogos"
esperar_codigo 0 "$RF" compress "$T/jogos" --dry-run
# Sem terminal e sem --yes nada e' convertido.
esperar_codigo 2 "$RF" compress "$T/jogos"
grep -q 'use --yes' "$T/saida.txt" || falhar "nao pediu --yes"
esperar_codigo 0 "$RF" -q identify "$T/jogos"
esperar_codigo 0 "$RF" compress "$T/jogos" --dry-run -q
[ ! -s "$T/saida.txt" ] || falhar "--quiet imprimiu algo"
esperar_codigo 2 "$RF" -q -v check
[ ! -e "$T/jogos/ps2.chd" ] || falhar "simulacao gravou arquivo"
esperar_codigo 0 "$RF" compress "$T/jogos" -o "$T/out" -j 2 --yes
[ -f "$T/out/ps2.chd" ] && [ -f "$T/out/a.zip" ] || falhar "saidas ausentes"
[ ! -e "$T/out/hack.chd" ] || falhar "CDI convertido"
[ -f "$T/jogos/ps2.iso" ] || falhar "original apagado"
esperar_codigo 0 "$RF" compress "$T/jogos" -o "$T/out" --yes
grep -q 'already converted' "$T/saida.txt" || falhar "nao avisou destino existente"

esperar_codigo 0 "$RF" compress "$T/jogos/ps2.iso" -o "$T/detalhe" --yes --verbose
grep -q '\$ chdman createdvd' "$T/saida.txt" || falhar "--verbose sem o comando"

# Ferramenta externa ausente: falha so' aquele arquivo.
esperar_codigo 1 env PATH=/nonexistent "$RF" compress "$T/jogos" -o "$T/sem" --yes
grep -q 'install chdman' "$T/saida.txt" || falhar "nao avisou ferramenta ausente"
[ -f "$T/sem/a.zip" ] || falhar "o restante do lote nao seguiu"

printf '#!/bin/sh\nexit 7\n' >"$T/bin/chdman"
esperar_codigo 1 "$RF" compress "$T/jogos/ps2.iso" --yes
[ ! -e "$T/jogos/ps2.chd" ] || falhar "saida parcial mantida"

# Interrupcao: cancela o conversor e remove a saida parcial.
"$RF" compress "$T/lento" --yes --cpu-limit 0 >"$T/saida.txt" 2>&1 &
pid=$!
sleep 1
kill -TERM "$pid"
codigo=0
wait "$pid" || codigo=$?
[ "$codigo" -eq 130 ] || falhar "codigo de interrupcao $codigo"
[ "$(ls "$T/lento")" = "psp.iso" ] || falhar "sobrou arquivo parcial"
echo ok
