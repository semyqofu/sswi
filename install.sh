#!/usr/bin/env bash
set -euo pipefail

MODE="user"
ENABLE_SERVICE=0
CHECK_DEPS=1
ACTION="install"

usage() {
    cat <<'EOF'
SSWI Installer (System Season Weather Interactive)

Usage: ./install.sh [OPTIONS]

Options:
  --user             Install for current user (~/.local/bin + systemd user service) [default]
  --system           Install system-wide (/usr/local/bin + /usr/share/applications) via sudo
  --enable-service   Enable and start/restart sswi.service (with --user)
  --no-deps          Skip automatic package-manager installation prompt if deps are missing
  --uninstall        Uninstall SSWI for the selected mode (--user or --system)
  -h, --help         Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --user) MODE="user"; shift ;;
        --system) MODE="system"; shift ;;
        --enable-service) ENABLE_SERVICE=1; shift ;;
        --no-deps) CHECK_DEPS=0; shift ;;
        --uninstall) ACTION="uninstall"; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "Unknown option: $1"; usage; exit 1 ;;
    esac
done

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

if [[ "$ACTION" == "uninstall" ]]; then
    if [[ "$MODE" == "system" ]]; then
        echo "[SSWI] Removing system-wide installation..."
        sudo make uninstall
    else
        echo "[SSWI] Removing user installation..."
        make user-uninstall
    fi
    echo "[SSWI] Uninstalled successfully."
    exit 0
fi

detect_install_cmd() {
    if command -v pacman >/dev/null 2>&1; then
        echo "sudo pacman -S --needed base-devel pkgconf gtk3 gtk-layer-shell libayatana-appindicator cairo"
    elif command -v apt-get >/dev/null 2>&1; then
        echo "sudo apt-get update && sudo apt-get install -y build-essential pkg-config libgtk-3-dev libgtk-layer-shell-dev libayatana-appindicator3-dev libcairo2-dev"
    elif command -v dnf >/dev/null 2>&1; then
        echo "sudo dnf install -y gcc make pkgconf-pkg-config gtk3-devel gtk-layer-shell-devel libayatana-appindicator-gtk3-devel cairo-devel"
    elif command -v zypper >/dev/null 2>&1; then
        echo "sudo zypper install -y gcc make pkg-config gtk3-devel gtk-layer-shell-devel libayatana-appindicator3-devel cairo-devel"
    else
        echo ""
    fi
}

check_build_deps() {
    local missing=0
    for cmd in gcc make pkg-config; do
        if ! command -v "$cmd" >/dev/null 2>&1; then
            echo "[!] Missing build tool: $cmd"
            missing=1
        fi
    done

    if command -v pkg-config >/dev/null 2>&1; then
        local libs=("gtk+-3.0" "gtk-layer-shell-0" "ayatana-appindicator3-0.1" "cairo")
        for lib in "${libs[@]}"; do
            if ! pkg-config --exists "$lib"; then
                echo "[!] Missing pkg-config library: $lib"
                missing=1
            fi
        done
    fi

    return "$missing"
}

if ! check_build_deps; then
    INSTALL_CMD="$(detect_install_cmd)"
    echo ""
    if [[ "$CHECK_DEPS" -eq 1 && -n "$INSTALL_CMD" && -t 0 ]]; then
        echo "Suggested dependency install command:"
        echo "  $INSTALL_CMD"
        read -r -p "Install missing dependencies now? [Y/n] " ans
        if [[ -z "$ans" || "$ans" =~ ^[Yy]$ ]]; then
            eval "$INSTALL_CMD"
        else
            echo "Aborted. Please install the required dependencies listed in requirements.txt."
            exit 1
        fi
    else
        echo "Please install the required dependencies listed in requirements.txt:"
        if [[ -n "$INSTALL_CMD" ]]; then
            echo "  $INSTALL_CMD"
        fi
        exit 1
    fi

    if ! check_build_deps; then
        echo "[SSWI ERROR] Dependencies are still missing after installation."
        exit 1
    fi
fi

JOBS=1
if command -v nproc >/dev/null 2>&1; then
    JOBS="$(nproc)"
fi

echo "[SSWI] Building with $JOBS job(s)..."
make clean >/dev/null 2>&1 || true
make -j"$JOBS"

if [[ "$MODE" == "system" ]]; then
    echo "[SSWI] Installing system-wide..."
    sudo make install
    echo "[SSWI] Installed to /usr/local/bin/sswi"
    echo "[SSWI] Start with: sswi"
else
    echo "[SSWI] Installing for user ($HOME/.local)..."
    make user-install
    echo "[SSWI] Installed binary: $HOME/.local/bin/sswi"
    echo "[SSWI] Systemd user unit: $HOME/.config/systemd/user/sswi.service"

    if [[ "$ENABLE_SERVICE" -eq 1 ]]; then
        if command -v systemctl >/dev/null 2>&1; then
            systemctl --user daemon-reload || true
            systemctl --user enable sswi.service || true
            systemctl --user restart sswi.service
            echo "[SSWI] sswi.service enabled and running!"
        else
            echo "[SSWI WARN] systemctl not found; skipping systemd service setup."
        fi
    else
        echo ""
        echo "Next steps:"
        echo "  sswi                                    # Start directly"
        echo "  systemctl --user enable --now sswi      # Or run as a systemd user service"
    fi

    case ":$PATH:" in
        *":$HOME/.local/bin:"*) ;;
        *)
            echo ""
            echo "[!] Note: $HOME/.local/bin is not in your current \$PATH."
            echo "    Add this to your ~/.bashrc or ~/.zshrc:"
            echo "      export PATH=\"\$HOME/.local/bin:\$PATH\""
            ;;
    esac
fi
