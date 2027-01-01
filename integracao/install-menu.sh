#!/bin/sh
# Instala "Optimize with RetroForge" no Nemo, Nautilus e Dolphin, apenas para o usuario atual.
# Uso: ./integracao/install-menu.sh [--remove]
set -eu

origem=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
dados=${XDG_DATA_HOME:-$HOME/.local/share}
auxiliar="$HOME/.local/bin/retroforge-menu"
nemo="$dados/nemo/actions/retroforge.nemo_action"
nautilus="$dados/nautilus/scripts/Optimize with RetroForge"
dolphin="$dados/kio/servicemenus/retroforge.desktop"

if [ "${1:-}" = "--remove" ]; then
    rm -f "$auxiliar" "$nemo" "$nautilus" "$dolphin"
    echo "Context menu removed."
    exit 0
fi

mkdir -p "$(dirname "$auxiliar")" "$(dirname "$nemo")" "$(dirname "$nautilus")" \
    "$(dirname "$dolphin")"
install -m 755 "$origem/retroforge-menu" "$auxiliar"

cat >"$nemo" <<FIM
[Nemo Action]
Name=Optimize with RetroForge
Exec=x-terminal-emulator -e "$auxiliar" %F
Selection=notnone
Extensions=any;
Quote=double
FIM

cat >"$nautilus" <<FIM
#!/bin/sh
exec x-terminal-emulator -e "$auxiliar" "\$@"
FIM
chmod 755 "$nautilus"

cat >"$dolphin" <<FIM
[Desktop Entry]
Type=Service
MimeType=application/octet-stream;inode/directory;
Actions=retroforge

[Desktop Action retroforge]
Name=Optimize with RetroForge
Exec=konsole -e "$auxiliar" %F
FIM
chmod 755 "$dolphin"

echo "Context menu installed. The retroforge command must be in your PATH."
