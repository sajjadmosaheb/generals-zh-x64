#!/usr/bin/env bash
# ============================================================
#  Command & Conquer: Generals - Zero Hour (x64 build)
#  Linux launcher (Wine) - installed/configured by install-linux.sh
#
#  Usage:
#    ./play-generals.sh                     # use settings from linux-generals.conf
#    ./play-generals.sh --fullscreen        # fullscreen (remembered)
#    ./play-generals.sh --windowed          # windowed   (remembered)
#    ./play-generals.sh --renderer=dxvk     # DXVK: d3d8 -> Vulkan (best perf)
#    ./play-generals.sh --renderer=wrapper  # original Windows d3d8->d3d9 wrapper
#    ./play-generals.sh --renderer=builtin  # Wine built-in d3d8 -> OpenGL (fallback)
#    ./play-generals.sh --verbose           # verbose Wine log
#    ./play-generals.sh --diag              # ZH_DIAG=1: extra game logs (crash diagnosis)
#    ./play-generals.sh --vdesktop          # run inside a Wine virtual desktop (multi-monitor edge-scroll fix)
#    ./play-generals.sh --vdesktop=1920x1080
#    ./play-generals.sh --no-vdesktop       # plain windowed/fullscreen without the virtual desktop
#    ./play-generals.sh --windowed          # back to windowed mode (remembered)
# ============================================================
set -u

# ---- resolve real script dir (follows symlinks) ----
SOURCE="${BASH_SOURCE[0]}"
while [ -L "$SOURCE" ]; do
  DIR="$(cd -P "$(dirname "$SOURCE")" >/dev/null 2>&1 && pwd)"
  SOURCE="$(readlink "$SOURCE")"
  case "$SOURCE" in /*) ;; *) SOURCE="$DIR/$SOURCE" ;; esac
done
SCRIPT_DIR="$(cd -P "$(dirname "$SOURCE")" >/dev/null 2>&1 && pwd)"
cd "$SCRIPT_DIR" || exit 1

GAME_DIR="$SCRIPT_DIR"
EXE="generalszh.exe"
CONF="$GAME_DIR/linux-generals.conf"
LOGDIR="$GAME_DIR/logs"

# ---- defaults (overridden by CONF written by installer) ----
RENDERER="dxvk"
WINDOWED="0"
WINEPREFIX="${WINEPREFIX:-$HOME/.wine-generals-zh}"
WINE_BIN="${WINE_BIN:-}"
VDESKTOP="${VDESKTOP:-1}"
VDESKTOP_SIZE="${VDESKTOP_SIZE:-1920x1080}"

[ -f "$CONF" ] && . "$CONF"

# ---- parse args ----
VERBOSE=0
DIAG_ON="${ZH_DIAG:-0}"
for a in "$@"; do
  case "$a" in
    --fullscreen)  WINDOWED="0" ;;
    --windowed)    WINDOWED="1" ;;
    --renderer=*)  RENDERER="${a#*=}" ;;
    --verbose)     VERBOSE="1" ;;
    --diag)        DIAG_ON="1" ;;
    --wine-bin=*)  WINE_BIN="${a#*=}" ;;
    --wineprefix=*) WINEPREFIX="${a#*=}" ;;
    --vdesktop)    VDESKTOP="1" ;;
    --vdesktop=*)  VDESKTOP="1"; VDESKTOP_SIZE="${a#*=}" ;;
    --no-vdesktop) VDESKTOP="0" ;;
    -h|--help)     grep '^#' "$SOURCE" | head -20; exit 0 ;;
    *) echo "Unknown option: $a (ignored)" ;;
  esac
done

case "$RENDERER" in dxvk|wrapper|builtin) ;; *)
  echo "ERROR: bad renderer '$RENDERER' (dxvk|wrapper|builtin)"; exit 1 ;;
esac

# ---- sanity checks ----
if [ ! -f "$GAME_DIR/$EXE" ]; then
  echo "ERROR: $EXE not found in $GAME_DIR"
  echo "       Put this launcher inside the game folder, or use install-linux.sh"
  exit 1
fi

if [ -z "$WINE_BIN" ]; then
  if command -v wine   >/dev/null 2>&1; then WINE_BIN="wine"
  elif command -v wine64 >/dev/null 2>&1; then WINE_BIN="wine64"
  else
    echo "ERROR: wine not found. Run install-linux.sh first."
    exit 1
  fi
fi

if [ ! -f "$WINEPREFIX/system.reg" ]; then
  echo "ERROR: Wine prefix not found at: $WINEPREFIX"
  echo "       Run install-linux.sh first (or pass --wineprefix=PATH)"
  exit 1
fi

# ---- warn if game folder is on a non-native filesystem ----
FSTYPE="$(stat -f -c %T "$GAME_DIR" 2>/dev/null || echo unknown)"
case "$FSTYPE" in
  fuseblk|msdos|ntfs*|vfat|exfat|cifs|smbfs|smb2)
    echo "WARNING: game folder is on a '$FSTYPE' filesystem."
    echo "         Wine behaves poorly there - copy the folder to ext4 (e.g. ~/Games)." ;;
esac

# ---- helpers ----
reg_override () { # $1=dll name  $2=native|builtin
  "$WINE_BIN" reg add 'HKCU\Software\Wine\DllOverrides' \
      /v "$1" /t REG_SZ /d "$2" /f >/dev/null 2>&1 || true
}

apply_renderer () {
  case "$1" in
    dxvk)
      if [ -f "$GAME_DIR/D3D8.dll.dxvk" ] && [ -f "$GAME_DIR/d3d9.dll.dxvk" ]; then
        cp -f "$GAME_DIR/D3D8.dll.dxvk" "$GAME_DIR/D3D8.dll"
        cp -f "$GAME_DIR/d3d9.dll.dxvk" "$GAME_DIR/d3d9.dll"
        reg_override d3d8 native
        reg_override d3d9 native
        reg_override d3dx9_43 native
      else
        echo "WARN: DXVK dlls (D3D8.dll.dxvk / d3d9.dll.dxvk) missing -> falling back to builtin renderer"
        echo "      re-run install-linux.sh to extract them from the DXVK tarball"
        RENDERER="builtin"; apply_renderer builtin; return
      fi ;;
    wrapper)
      if [ -f "$GAME_DIR/D3D8.dll.win-wrapper.bak" ]; then
        cp -f "$GAME_DIR/D3D8.dll.win-wrapper.bak" "$GAME_DIR/D3D8.dll"
        reg_override d3d8 native
        reg_override d3dx9_43 native
        reg_override d3d9 builtin
      else
        echo "WARN: no Windows-wrapper backup -> falling back to builtin renderer"
        RENDERER="builtin"; apply_renderer builtin; return
      fi ;;
    builtin)
      rm -f "$GAME_DIR/D3D8.dll"
      reg_override d3d8 builtin
      reg_override d3d9 builtin ;;
  esac
}

# ---- persist changed settings ----
persist_conf () {
  cat > "$CONF" <<EOF
# written by install-linux.sh / play-generals.sh
RENDERER="$RENDERER"
WINDOWED="$WINDOWED"
WINEPREFIX="$WINEPREFIX"
WINE_BIN="$WINE_BIN"
VDESKTOP="$VDESKTOP"
VDESKTOP_SIZE="$VDESKTOP_SIZE"
EOF
}

STATE="$GAME_DIR/.renderer-applied"
if [ ! -f "$STATE" ] || [ "$(cat "$STATE" 2>/dev/null)" != "$RENDERER" ]; then
  apply_renderer "$RENDERER"
  echo "$RENDERER" > "$STATE"
fi

# ---- make sure the game folder is mapped as G: inside the prefix ----
mkdir -p "$WINEPREFIX/dosdevices"
ln -sfn "$GAME_DIR" "$WINEPREFIX/dosdevices/g:"

# ---- environment ----
export WINEPREFIX
export WINEDLLOVERRIDES="mscoree,mshtml="     # never prompt for mono/gecko
if [ "$VERBOSE" = "1" ]; then
  export WINEDEBUG="warn+all,err+all"
else
  export WINEDEBUG="${WINEDEBUG:--all}"
fi
if [ "$RENDERER" = "dxvk" ]; then
  export DXVK_STATE_CACHE_PATH="$GAME_DIR"
  export DXVK_LOG_PATH="$GAME_DIR/logs"
  # frame pacing: fsync (kernel futex2) with esync as fallback -> far less stutter
  export WINEFSYNC=1
  export WINEESYNC=1
  # single-GPU Intel systems: pin DXVK to the real GPU so llvmpipe is never used.
  # (skipped when a discrete NVIDIA/AMD GPU is present or the user set their own filter)
  if [ -z "${DXVK_FILTER_DEVICE_NAME:-}" ] && command -v lspci >/dev/null 2>&1; then
    if lspci 2>/dev/null | grep -qiE 'vga|3d|display' \
       && ! lspci 2>/dev/null | grep -iE 'vga|3d|display' | grep -qiE 'nvidia|radeon|advanced micro|amd/ati'; then
      export DXVK_FILTER_DEVICE_NAME="Intel"
    fi
  fi
fi
# OpenAL Soft (audio) uses WASAPI through wine. Uncomment to force a backend:
# export ALSOFT_DRIVERS="wasapi"
# --diag : same as Windows Play-Diag.bat (enables zh-missing/zh-threads/zh-veh logs)
if [ "$DIAG_ON" = "1" ]; then export ZH_DIAG=1; else unset ZH_DIAG; fi

persist_conf

mkdir -p "$LOGDIR"
LOG="$LOGDIR/launch-$(date +%Y%m%d-%H%M%S).log"

ARGS=()
[ "$WINDOWED" = "1" ] && ARGS+=("-win")

echo "============================================================"
echo "  C&C Generals: Zero Hour (x64) - Linux"
echo "------------------------------------------------------------"
echo "  renderer : $RENDERER"
echo "  wine     : $("$WINE_BIN" --version 2>/dev/null | head -1)"
echo "  prefix   : $WINEPREFIX"
echo "  display  : $([ "$WINDOWED" = "1" ] && echo windowed || echo fullscreen)"
echo "  vdesktop : $([ "$VDESKTOP" = "1" ] && echo "$VDESKTOP_SIZE (on)" || echo off)"
echo "  diag logs: $([ "$DIAG_ON" = "1" ] && echo "ON (ZH_DIAG=1)" || echo off)"
echo "  log      : $LOG"
echo "============================================================"

exec > >(tee -a "$LOG") 2>&1
cd "$GAME_DIR"
if [ "$VDESKTOP" = "1" ]; then
  # Wine virtual desktop: the game sees a single $VDESKTOP_SIZE screen starting
  # at 0,0 -> fixes edge-scrolling on multi-monitor setups (cursor never leaves
  # the game's coordinate space).
  exec "$WINE_BIN" explorer "/desktop=GeneralsZH,$VDESKTOP_SIZE" "$EXE" "${ARGS[@]}"
fi
exec "$WINE_BIN" "$EXE" "${ARGS[@]}"
