#!/usr/bin/env bash
# ============================================================================
#  C&C Generals: Zero Hour (x64) - Linux uninstaller
#  Removes: menu/desktop shortcuts, launcher copy, Wine prefix (asked twice)
#  Optional: restores the original Windows D3D8 wrapper dll (--restore-dll)
#
#  Usage: ./uninstall-linux.sh [--prefix PATH] [--keep-prefix] [--restore-dll]
# ============================================================================
set -u
SCRIPT_DIR="$(cd -P "$(dirname "${BASH_SOURCE[0]}")" >/dev/null 2>&1 && pwd)"
PREFIX="$HOME/.wine-generals-zh"
GAME_DIR="" ; KEEP_PREFIX=0 ; RESTORE_DLL=0

while [ $# -gt 0 ]; do
  case "$1" in
    --prefix)       PREFIX="$2"; shift 2 ;;
    --game-dir)     GAME_DIR="$2"; shift 2 ;;
    --keep-prefix)  KEEP_PREFIX=1 ;;
    --restore-dll)  RESTORE_DLL=1 ;;
    -h|--help) grep '^#' "$0" | head -12; exit 0 ;;
    *) echo "unknown option: $1"; exit 1 ;;
  esac
done

[ -n "$GAME_DIR" ] || GAME_DIR="$(cd -P "$SCRIPT_DIR/../Generals Zero Hour x64" 2>/dev/null && pwd || true)"

echo "This will remove Generals ZH (x64) Linux integration:"
echo "  prefix : $PREFIX"
[ -n "$GAME_DIR" ] && echo "  game   : $GAME_DIR"
echo

# --- 1. shortcuts -----------------------------------------------------------
rm -f "$HOME/.local/share/applications/generals-zh-x64.desktop" && echo "removed: menu shortcut"
rm -f "$HOME/Desktop/generals-zh-x64.desktop"                   && echo "removed: desktop shortcut"
rm -f "$HOME/.local/share/icons/generals-zh-x64.png"            && echo "removed: icon"
update-desktop-database "$HOME/.local/share/applications" 2>/dev/null || true

# --- 2. launcher copy + renderer state (keep backups) -----------------------
if [ -n "$GAME_DIR" ] && [ -d "$GAME_DIR" ]; then
  if [ "$RESTORE_DLL" = "1" ] && [ -f "$GAME_DIR/D3D8.dll.win-wrapper.bak" ]; then
    cp -f "$GAME_DIR/D3D8.dll.win-wrapper.bak" "$GAME_DIR/D3D8.dll"
    echo "restored: original Windows D3D8.dll (wrapper) - Windows copy works as before"
  fi
  rm -f "$GAME_DIR/play-generals.sh" "$GAME_DIR/linux-generals.conf" "$GAME_DIR/.renderer-applied" \
        "$GAME_DIR/zh-filecheck.sh" "$GAME_DIR/zh-filecheck-out-linux.txt" \
        "$GAME_DIR/d3d9.dll"   # d3d9.dll is DXVK-only, the original package has none
  echo "removed: launcher + config from game folder"
fi

# --- 3. wine prefix (contains save games!) ----------------------------------
if [ "$KEEP_PREFIX" = "1" ]; then
  echo "kept: wine prefix ($PREFIX)"
else
  echo "  NOTE: the prefix contains your SAVE GAMES + Options.ini:"
  ls -1 "$PREFIX/drive_c/users"/*/Documents/"Command and Conquer Generals Zero Hour Data" 2>/dev/null | head -5
  read -r -p "Type DELETE to remove the wine prefix: " a
  if [ "$a" = "DELETE" ]; then
    rm -rf "$PREFIX" && echo "removed: wine prefix"
  else
    echo "kept: wine prefix"
  fi
fi

echo "done."
