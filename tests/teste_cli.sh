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
esperar_codigo 2 "$RF" comprimir
esperar_codigo 2 "$RF" inexistente
esperar_codigo 1 "$RF" identificar "$T/nada"
esperar_codigo 0 "$RF" identificar "$T/jogos"
esperar_codigo 0 "$RF" comprimir "$T/jogos" --simular
[ ! -e "$T/jogos/ps2.chd" ] || falhar "simulacao gravou arquivo"
esperar_codigo 0 "$RF" comprimir "$T/jogos" -o "$T/out" -j 2
[ -f "$T/out/ps2.chd" ] && [ -f "$T/out/a.zip" ] || falhar "saidas ausentes"
[ ! -e "$T/out/hack.chd" ] || falhar "CDI convertido"
[ -f "$T/jogos/ps2.iso" ] || falhar "original apagado"
esperar_codigo 0 "$RF" comprimir "$T/jogos" -o "$T/out"
grep -q 'ja convertido' "$T/saida.txt" || falhar "nao avisou destino existente"

printf '#!/bin/sh\nexit 7\n' >"$T/bin/chdman"
esperar_codigo 1 "$RF" comprimir "$T/jogos/ps2.iso"
[ ! -e "$T/jogos/ps2.chd" ] || falhar "saida parcial mantida"

# Interrupcao: cancela o conversor e remove a saida parcial.
"$RF" comprimir "$T/lento" --limite-cpu 0 >"$T/saida.txt" 2>&1 &
pid=$!
sleep 1
kill -TERM "$pid"
codigo=0
wait "$pid" || codigo=$?
[ "$codigo" -eq 130 ] || falhar "codigo de interrupcao $codigo"
[ "$(ls "$T/lento")" = "psp.iso" ] || falhar "sobrou arquivo parcial"
echo ok
