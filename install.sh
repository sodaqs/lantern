#!/usr/bin/env bash
# Installs the latest Lantern release for the current user, or removes it: the binary in ~/.local/bin, and the desktop entry and icons
# that launchers find it by. Settings in ~/.config/lantern and the cache in ~/.cache/lantern are left alone.
#   curl -sSL https://raw.githubusercontent.com/OWNER/REPO/main/install.sh | bash -s install
#   curl -sSL https://raw.githubusercontent.com/OWNER/REPO/main/install.sh | bash -s uninstall
set -euo pipefail

# The project's GitHub repository, "owner/name", as Prog_Repository in Source/Program/Program.h; LANTERN_REPO overrides it.
REPO="${LANTERN_REPO:-OWNER/REPO}"
BIN_DIR="$HOME/.local/bin"
DATA_DIR="${XDG_DATA_HOME:-$HOME/.local/share}"
APPS_DIR="$DATA_DIR/applications"
ICONS_DIR="$DATA_DIR/icons/hicolor"

refresh() {
    if command -v update-desktop-database >/dev/null; then update-desktop-database "$APPS_DIR" || true; fi
    if command -v gtk-update-icon-cache >/dev/null; then gtk-update-icon-cache -q -t "$ICONS_DIR" || true; fi
}

install_lantern() {
    if [ "$REPO" = "OWNER/REPO" ]; then
        echo "Error: the project's repository is not set yet; set REPO in install.sh or LANTERN_REPO" >&2
        exit 1
    fi
    echo "Finding the latest release..."
    url=$(curl -sSL "https://api.github.com/repos/$REPO/releases/latest" | grep -oE '"browser_download_url": *"[^"]*linux-x64\.tar\.gz"' | cut -d '"' -f 4 | head -n 1)
    if [ -z "$url" ]; then
        echo "Error: no Linux build in the latest release of $REPO" >&2
        exit 1
    fi
    work=$(mktemp -d)
    trap 'rm -rf "$work"' EXIT
    echo "Downloading ${url##*/}..."
    curl -sSL -o "$work/lantern.tar.gz" "$url"
    tar -xzf "$work/lantern.tar.gz" -C "$work"
    content=$(find "$work" -mindepth 1 -maxdepth 1 -type d | head -n 1)

    install -Dm755 "$content/lantern" "$BIN_DIR/lantern"
    mkdir -p "$APPS_DIR"
    sed "s|^Exec=lantern|Exec=$BIN_DIR/lantern|" "$content/lantern.desktop" > "$APPS_DIR/lantern.desktop"
    # D-Bus starts Lantern for other programs' Show in Folder, ahead of the system's file manager.
    if [ -f "$content/lantern.FileManager1.service" ]; then
        mkdir -p "$DATA_DIR/dbus-1/services"
        sed "s|^Exec=lantern|Exec=$BIN_DIR/lantern|" "$content/lantern.FileManager1.service" > "$DATA_DIR/dbus-1/services/lantern.FileManager1.service"
    fi
    install -Dm644 "$content/Lantern.svg" "$ICONS_DIR/scalable/apps/lantern.svg"
    install -Dm644 "$content/lantern-symbolic.svg" "$ICONS_DIR/symbolic/apps/lantern-symbolic.svg"
    for png in "$content"/icons/lantern-*.png; do
        size=${png##*-}
        size=${size%.png}
        install -Dm644 "$png" "$ICONS_DIR/${size}x${size}/apps/lantern.png"
    done
    refresh
    echo "Installed Lantern to $BIN_DIR/lantern"
    case ":$PATH:" in *":$BIN_DIR:"*) ;; *) echo "Note: $BIN_DIR is not on your PATH; launchers still find Lantern." ;; esac
}

uninstall_lantern() {
    rm -f "$BIN_DIR/lantern" "$APPS_DIR/lantern.desktop" "$ICONS_DIR/scalable/apps/lantern.svg" "$ICONS_DIR/symbolic/apps/lantern-symbolic.svg"
    rm -f "$DATA_DIR/dbus-1/services/lantern.FileManager1.service"
    rm -f "$ICONS_DIR"/*/apps/lantern.png
    refresh
    echo "Removed Lantern. Its settings in ~/.config/lantern and cache in ~/.cache/lantern are kept; delete them to remove everything."
}

case "${1:-}" in
    install) install_lantern ;;
    uninstall) uninstall_lantern ;;
    *) echo "Usage: install.sh install|uninstall" >&2; exit 1 ;;
esac
