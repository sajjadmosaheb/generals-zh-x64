#!/usr/bin/env bash
# ============================================================================
#  C&C Generals: Zero Hour (x64 build) - Linux installer
#  Target: Ubuntu 24.04+ (Debian-based; other distros: manual mode)
#
#  What it does:
#    1. Locates the game folder (generalszh.exe)
#    2. Checks filesystem (refuses NTFS/FAT without offering to copy to ext4)
#    3. Installs Wine 64-bit if missing (Ubuntu repo by default, --winehq for newest)
#       NOTE: the game is pure x64 -> NO i386/multilib needed by default
#    4. Creates a dedicated Wine prefix (~/.wine-generals-zh)
#    5. Installs DXVK (d3d8 -> Vulkan) from vendored tarball (offline) or GitHub
#    6. Writes EA registry keys (InstallPath / Language / serial) - both views
#    7. Creates Options.ini with sane defaults (windowed, desktop resolution)
#    8. Installs launcher + menu/desktop shortcuts
#
#  Usage:
#    ./install-linux.sh
#    ./install-linux.sh --game-dir "path/to/Generals Zero Hour x64"
#    ./install-linux.sh --renderer dxvk|wrapper|builtin
#    ./install-linux.sh --winehq          # install latest wine from WineHQ repo
#    ./install-linux.sh --language chinese|english
#    ./install-linux.sh --prefix PATH     # custom wine prefix location
#    ./install-linux.sh --no-serial       # do not import game key from vendored .reg
#    ./install-linux.sh --reset-options   # rewrite Options.ini
#    ./install-linux.sh --yes             # non-interactive (auto-answer yes)
# ============================================================================
set -uo pipefail

SCRIPT_DIR="$(cd -P "$(dirname "${BASH_SOURCE[0]}")" >/dev/null 2>&1 && pwd)"
VENDOR="$SCRIPT_DIR/vendor"

# ----------------------------- pretty output -------------------------------
if [ -t 1 ]; then C_G="\033[1;32m"; C_Y="\033[1;33m"; C_R="\033[1;31m"; C_B="\033[1;36m"; C_0="\033[0m"
else C_G=""; C_Y=""; C_R=""; C_B=""; C_0=""; fi
msg()  { printf "${C_B}[*]${C_0} %s\n" "$*"; }
ok()   { printf "${C_G}[OK]${C_0} %s\n" "$*"; }
warn() { printf "${C_Y}[!]${C_0} %s\n" "$*"; }
die()  { printf "${C_R}[X]${C_0} %s\n" "$*"; exit 1; }
hr()   { printf '%s\n' "------------------------------------------------------------"; }

# ----------------------------- parse args ----------------------------------
GAME_DIR="" ; RENDERER="dxvk" ; USE_WINEHQ=0 ; LANGUAGE="" ; PREFIX=""
NO_SERIAL=0 ; RESET_OPTIONS=0 ; ASSUME_YES=0 ; COPY_DEST=""
while [ $# -gt 0 ]; do
  case "$1" in
    --game-dir)      GAME_DIR="$2"; shift 2 ;;
    --renderer)      RENDERER="$2"; shift 2 ;;
    --winehq)        USE_WINEHQ=1; shift ;;
    --language)      LANGUAGE="$2"; shift 2 ;;
    --prefix)        PREFIX="$2"; shift 2 ;;
    --no-serial)     NO_SERIAL=1; shift ;;
    --no-shortcuts)  NO_SHORTCUTS=1; shift ;;
    --dxvk-version)  DXVK_VERSION="$2"; shift 2 ;;
    --reset-options) RESET_OPTIONS=1; shift ;;
    --yes|-y)        ASSUME_YES=1; shift ;;
    -h|--help)       grep '^#' "$0" | head -32; exit 0 ;;
    *) die "unknown option: $1 (see --help)" ;;
  esac
done

ask() { # ask "question" -> returns 0 on yes
  if [ "$ASSUME_YES" = "1" ]; then return 0; fi
  local a; read -r -p "$1 [y/N]: " a || return 1
  [ "$a" = "y" ] || [ "$a" = "Y" ] || [ "$a" = "yes" ]
}

hr; echo "  C&C Generals: Zero Hour (x64)  ->  Linux installer"; hr

# ----------------------------- 1. locate game ------------------------------
if [ -z "$GAME_DIR" ]; then
  for cand in \
      "$SCRIPT_DIR/../Generals Zero Hour x64" \
      "$SCRIPT_DIR/Generals Zero Hour x64" \
      "$HOME/Games/Generals-ZH-x64-Package/Generals Zero Hour x64" \
      "$HOME/Games/Generals Zero Hour x64"; do
    if [ -f "$cand/generalszh.exe" ]; then GAME_DIR="$(cd -P "$cand" && pwd)"; break; fi
  done
fi
[ -n "$GAME_DIR" ] || die "Game folder not found. Run:  $0 --game-dir 'path/to/Generals Zero Hour x64'"
[ -f "$GAME_DIR/generalszh.exe" ] || die "generalszh.exe not found in: $GAME_DIR"
GAME_DIR="$(cd -P "$GAME_DIR" && pwd)"
ok "game folder: $GAME_DIR"

# ---- package sanity: the Dec-2026 build ships Base\ + AudioFix.big + Textures.big ----
PKG_PROBLEM=0
for req in "Base/W3D.big" "Base/Terrain.big" "Base/shaders.big" "AudioFix.big" "Textures.big"; do
  if [ ! -f "$GAME_DIR/$req" ]; then
    warn "missing: $req"
    PKG_PROBLEM=1
  fi
done
if [ -f "$GAME_DIR/W3DFix.big" ]; then
  warn "W3DFix.big found - old-version remnant! The Dec-2026 build must NOT contain it (delete it)."
  PKG_PROBLEM=1
fi
if [ "$PKG_PROBLEM" = "1" ]; then
  warn "This does NOT look like the complete Dec-2026 package (see FIX-Farsi.txt in the game folder)."
  warn "Old/partial copies cause black maps, missing battle music/sfx and LAN mismatch - replace the folder."
fi

# ----------------------------- 2. filesystem check -------------------------
FSTYPE="$(stat -f -c %T "$GAME_DIR" 2>/dev/null || echo unknown)"
case "$FSTYPE" in
  fuseblk|msdos|ntfs*|vfat|exfat|cifs|smbfs|smb2)
    warn "game folder is on '$FSTYPE' filesystem - Wine will misbehave there"
    if [ -z "$COPY_DEST" ]; then
      if ask "Copy the whole game (~1.8 GB) to ~/Games/Generals-ZH-x64 (ext4) ?"; then
        COPY_DEST="$HOME/Games/Generals-ZH-x64"
      fi
    fi
    if [ -n "$COPY_DEST" ]; then
      mkdir -p "$COPY_DEST"
      msg "copying (this takes a minute) ..."
      cp -a "$GAME_DIR/." "$COPY_DEST/" || die "copy failed"
      GAME_DIR="$COPY_DEST"
      ok "copied -> $GAME_DIR"
    else
      die "refusing to continue on '$FSTYPE'. Copy the game folder to ext4 and re-run."
    fi ;;
esac

# ----------------------------- 3. wine -------------------------------------
WINE_BIN=""
if command -v wine   >/dev/null 2>&1; then WINE_BIN="$(command -v wine)"
elif command -v wine64 >/dev/null 2>&1; then WINE_BIN="$(command -v wine64)"; fi

WINE_VER_OK=0
if [ -n "$WINE_BIN" ]; then
  WV="$("$WINE_BIN" --version 2>/dev/null | head -1)"
  WM="$(printf '%s' "$WV" | sed 's/^[^0-9]*//' | sed -n 's/^\([0-9]*\)\.\([0-9]*\).*/\1 \2/p')"
  if [ -n "$WM" ]; then
    WMAJ="${WM%% *}"; WMIN="${WM##* }"
    [ "$WMAJ" -gt 8 ] 2>/dev/null && WINE_VER_OK=1
    [ "$WMAJ" -eq 8 ] 2>/dev/null && { [ "$WMIN" -ge 10 ] 2>/dev/null && WINE_VER_OK=1; }
  fi
fi

NEED_INSTALL=0
if [ "$USE_WINEHQ" = "1" ]; then NEED_INSTALL=1
elif [ -z "$WINE_BIN" ] || [ "$WINE_VER_OK" != "1" ]; then NEED_INSTALL=1; fi

if [ "$NEED_INSTALL" = "1" ] && command -v apt-get >/dev/null 2>&1; then
  if [ "$USE_WINEHQ" = "1" ]; then
    msg "installing newest Wine from WineHQ repo ..."
    SUDO=""; [ "$(id -u)" -ne 0 ] && SUDO="sudo"
    DISTRO="$(. /etc/os-release && printf '%s' "$VERSION_CODENAME")"
    DISTRO="${DISTRO:-noble}"
    $SUDO dpkg --add-architecture i386 || true
    $SUDO mkdir -pm755 /etc/apt/keyrings
    $SUDO wget -O /etc/apt/keyrings/winehq-archive.key https://dl.winehq.org/wine-builds/winehq.key
    $SUDO wget -NP /etc/apt/sources.list.d/ "https://dl.winehq.org/wine-builds/ubuntu/dists/$DISTRO/winehq-$DISTRO.sources"
    $SUDO apt-get update
    $SUDO apt-get install -y --install-recommends winehq-stable
  else
    msg "installing Wine 64-bit from Ubuntu repo (no multilib needed) ..."
    SUDO=""; [ "$(id -u)" -ne 0 ] && SUDO="sudo"
    $SUDO apt-get update
    # 'wine' provides /usr/bin/wine + wineboot/wineserver wrappers; wine64 is the loader.
    # x11-xserver-utils = xrandr, used for desktop-resolution detection (also under XWayland).
    $SUDO apt-get install -y wine wine64 winbind libvulkan1 vulkan-tools mesa-vulkan-drivers \
      x11-xserver-utils \
      || die "apt install failed. Try: sudo apt install wine wine64 winbind   (or re-run with --winehq)"
  fi
  command -v wine   >/dev/null 2>&1 && WINE_BIN="wine"
  command -v wine64 >/dev/null 2>&1 && [ -z "$WINE_BIN" ] && WINE_BIN="wine64"
  [ -n "$WINE_BIN" ] || die "wine still not found after install"
fi
[ -n "$WINE_BIN" ] || die "wine not found and apt unavailable - install wine manually, then re-run"
ok "wine: $("$WINE_BIN" --version 2>/dev/null | head -1)"

# ---- DXVK version: DXVK 3.x needs Vulkan 1.3 incl. VK_KHR_load_store_op_none.
# Wine's winevulkan provides that from Wine 10+ only; on older Wine (e.g. the
# Ubuntu-repo 9.0) DXVK 3.x init fails with "Failed to initialize DXVK" ->
# fall back to DXVK 1.10.3 (Vulkan 1.1) automatically.
WV="$("$WINE_BIN" --version 2>/dev/null | head -1)"
WM="$(printf '%s' "$WV" | sed 's/^[^0-9]*//' | sed -n 's/^\([0-9]*\)\.\([0-9]*\).*/\1 \2/p')"
WMAJ="${WM%% *}"; WMIN="${WM##* }"
if [ -z "${DXVK_VERSION:-}" ]; then
  DXVK_VERSION="3.2.1"
  if [ "${WMAJ:-0}" -lt 10 ] 2>/dev/null; then
    DXVK_VERSION="1.10.3"
    warn "Wine < 10 detected -> using DXVK $DXVK_VERSION (DXVK 3.x needs Wine 10+ for Vulkan 1.3)"
    warn "   for the best experience install WineHQ stable:  ./install-linux.sh --winehq"
  fi
fi

# ----------------------------- 4. vulkan -----------------------------------
VULKAN_OK=0
if ls /usr/share/vulkan/icd.d/*.json >/dev/null 2>&1; then VULKAN_OK=1; fi
if [ "$VULKAN_OK" = "1" ] && command -v vulkaninfo >/dev/null 2>&1; then
  vulkaninfo --summary >/dev/null 2>&1 || VULKAN_OK=0
fi
if [ "$VULKAN_OK" = "1" ]; then ok "Vulkan driver found (DXVK will be used)"
else
  warn "no working Vulkan detected - DXVK needs it (NVIDIA/AMD/Intel Mesa)"
  if [ "$RENDERER" = "dxvk" ] && [ "$ASSUME_YES" != "1" ]; then
    ask "Keep dxvk anyway? (No = Wine built-in OpenGL renderer)" && RENDERER="dxvk" || RENDERER="builtin"
  fi
  [ "$RENDERER" = "dxvk" ] && [ "$ASSUME_YES" = "1" ] && warn "--yes with no Vulkan: keeping dxvk as requested"
fi

# ----------------------------- 5. wine prefix ------------------------------
[ -n "$PREFIX" ] || PREFIX="$HOME/.wine-generals-zh"
mkdir -p "$PREFIX"
export WINEPREFIX="$PREFIX"
export WINEDLLOVERRIDES="mscoree,mshtml="
if [ ! -f "$PREFIX/system.reg" ]; then
  msg "creating wine prefix (first run takes ~30s) ..."
  WINEARCH=win64 "$WINE_BIN" wineboot -u >/dev/null 2>&1 || true
  # wineserver finishes the prefix init asynchronously - wait for system.reg
  for _ in $(seq 1 90); do
    [ -f "$PREFIX/system.reg" ] && break
    sleep 1
  done
  [ -f "$PREFIX/system.reg" ] || die "prefix creation failed at $PREFIX"
fi
ok "wine prefix: $PREFIX"

# ----------------------------- 6. dxvk -------------------------------------
mkdir -p "$GAME_DIR/logs"
if [ "$RENDERER" = "dxvk" ]; then
  DXVK_DLL="$GAME_DIR/D3D8.dll.dxvk"
  DXVK9_DLL="$GAME_DIR/d3d9.dll.dxvk"
  if [ ! -f "$DXVK_DLL" ] || [ ! -f "$DXVK9_DLL" ]; then
    TGZ="$VENDOR/dxvk-$DXVK_VERSION.tar.gz"
    [ -f "$TGZ" ] || TGZ="$(ls -1 "$VENDOR"/dxvk-*.tar.gz 2>/dev/null | head -n1 || true)"
    if [ -z "$TGZ" ] || [ ! -f "$TGZ" ]; then
      msg "downloading DXVK $DXVK_VERSION (vendored tarball missing) ..."
      mkdir -p "$VENDOR"
      URL="https://github.com/doitsujin/dxvk/releases/download/v$DXVK_VERSION/dxvk-$DXVK_VERSION.tar.gz"
      if command -v curl >/dev/null 2>&1; then curl -L --fail -o "$VENDOR/dxvk-$DXVK_VERSION.tar.gz" "$URL"
      else wget -O "$VENDOR/dxvk-$DXVK_VERSION.tar.gz" "$URL"; fi
      TGZ="$VENDOR/dxvk-$DXVK_VERSION.tar.gz"
    fi
    TMPD="$(mktemp -d)"
    tar -xzf "$TGZ" -C "$TMPD" || die "extracting DXVK failed"
    SRC="$(find "$TMPD" -type f -name d3d8.dll -path '*x64*' | head -n1)"
    [ -n "$SRC" ] || die "d3d8.dll (x64) not found inside DXVK tarball"
    cp -f "$SRC" "$DXVK_DLL"
    # DXVK's d3d8 talks to DXVK's d3d9 through a private bridge - Wine's builtin
    # d3d9 will NOT work ("Failed to get D3D9 Bridge") -> ship both DLLs.
    SRC9="$(find "$TMPD" -type f -name d3d9.dll -path '*x64*' | head -n1)"
    [ -n "$SRC9" ] || die "d3d9.dll (x64) not found inside DXVK tarball"
    cp -f "$SRC9" "$DXVK9_DLL"
    rm -rf "$TMPD"
  fi
  # keep the original Windows d3d8->d3d9 wrapper as fallback
  if [ -f "$GAME_DIR/D3D8.dll" ] && [ ! -f "$GAME_DIR/D3D8.dll.win-wrapper.bak" ]; then
    cp -f "$GAME_DIR/D3D8.dll" "$GAME_DIR/D3D8.dll.win-wrapper.bak"
  fi
  cp -f "$DXVK_DLL" "$GAME_DIR/D3D8.dll"
  cp -f "$DXVK9_DLL" "$GAME_DIR/d3d9.dll"
  ok "DXVK d3d8 + d3d9 installed into game folder"
fi

# ----------------------------- 7. registry ---------------------------------
regset () { # $1=key $2=value('' = default) $3=type $4=data
  local v a
  if [ -n "$2" ]; then a=(/v "$2"); else a=(/ve); fi
  "$WINE_BIN" reg add "$1" "${a[@]}" /t "$3" /d "$4" /f >/dev/null 2>&1 \
    || warn "reg add failed: $1 \\ $2"
}
regset_mirrored () { # writes key under both SOFTWARE\ and SOFTWARE\WOW6432Node\
  regset "$1" "$2" "$3" "$4"
  local m; m="$(printf '%s' "$1" | sed 's|^HKLM\\SOFTWARE\\|HKLM\\SOFTWARE\\WOW6432Node\\|')"
  [ "$m" != "$1" ] && regset "$m" "$2" "$3" "$4"
}

# language: flag > vendored .reg > filesystem guess
EA_REG="$VENDOR/ea-generals-windows.reg"
if [ -z "$LANGUAGE" ]; then
  if [ -f "$EA_REG" ]; then
    TXT="$(iconv -f UTF-16 -t UTF-8 "$EA_REG" 2>/dev/null || cat "$EA_REG")"
    LANGUAGE="$(printf '%s\n' "$TXT" | awk '
      /\[HKEY_LOCAL_MACHINE\\SOFTWARE\\Electronic Arts\\EA Games\\Command and Conquer Generals Zero Hour\]/{s=1;next}
      s&&/"Language"/{gsub(/"/,""); sub(/^Language=/,""); print; exit}')"
  fi
fi
if [ -z "$LANGUAGE" ]; then
  if [ -d "$GAME_DIR/Data/Chinese" ] && [ ! -d "$GAME_DIR/Data/English" ]; then LANGUAGE="chinese"; else LANGUAGE="english"; fi
fi
ok "language: $LANGUAGE"

GKEY='HKLM\SOFTWARE\Electronic Arts\EA Games\Generals'
ZKEY='HKLM\SOFTWARE\Electronic Arts\EA Games\Command and Conquer Generals Zero Hour'

msg "writing EA registry keys (both 64/32-bit views) ..."
regset_mirrored "$GKEY" 'InstallPath'      REG_SZ   'G:\'
regset_mirrored "$GKEY" 'Language'         REG_SZ   'english'
regset_mirrored "$GKEY" 'Version'          REG_DWORD 65543
regset_mirrored "$GKEY" 'MapPackVersion'   REG_DWORD 65536
regset_mirrored "$ZKEY" 'InstallPath'      REG_SZ   'G:\'
regset_mirrored "$ZKEY" 'Language'         REG_SZ   "$LANGUAGE"
regset_mirrored "$ZKEY" 'UserDataLeafName' REG_SZ   'Command and Conquer Generals Zero Hour Data'
regset_mirrored "$ZKEY" 'Version'          REG_DWORD 65540
regset_mirrored "$ZKEY" 'MapPackVersion'   REG_DWORD 65536

# serial (from Windows export) - needed for LAN/online, harmless for SP
if [ "$NO_SERIAL" != "1" ] && [ -f "$EA_REG" ]; then
  TXT="$(iconv -f UTF-16 -t UTF-8 "$EA_REG" 2>/dev/null || cat "$EA_REG")"
  GEN_S="$(printf '%s\n' "$TXT" | awk '/\\Generals\\ergc\]/{f=1;next} f&&/^@=/{gsub(/@="|"/,""); print; exit}')"
  ZH_S="$(printf '%s\n'  "$TXT" | awk '/Zero Hour\\ergc\]/{f=1;next} f&&/^@=/{gsub(/@="|"/,""); print; exit}')"
  [ -n "$GEN_S" ] && regset_mirrored "$GKEY\\ergc" '' REG_SZ "$GEN_S"
  [ -n "$ZH_S"  ] && regset_mirrored "$ZKEY\\ergc" '' REG_SZ "$ZH_S"
  [ -n "$GEN_S" ] && ok "game key imported from Windows registry"
fi

# dll overrides for the chosen renderer
set_renderer_overrides () {
  # Dec-2026 build ships app-local x64 MSVC runtime DLLs (VCRUNTIME140/MSVCP140):
  # let Wine load the native (Microsoft) ones - Wine's builtin UCRT covers their deps
  regset 'HKCU\Software\Wine\DllOverrides' 'msvcp140'             REG_SZ native
  regset 'HKCU\Software\Wine\DllOverrides' 'msvcp140_atomic_wait' REG_SZ native
  regset 'HKCU\Software\Wine\DllOverrides' 'vcruntime140'         REG_SZ native
  regset 'HKCU\Software\Wine\DllOverrides' 'vcruntime140_1'       REG_SZ native
  case "$1" in
    dxvk|wrapper)
      regset 'HKCU\Software\Wine\DllOverrides' 'd3d8'     REG_SZ native
      regset 'HKCU\Software\Wine\DllOverrides' 'd3dx9_43' REG_SZ native
      if [ "$1" = "dxvk" ]; then
        # DXVK d3d8 requires DXVK's own d3d9 (private bridge) - builtin fails
        regset 'HKCU\Software\Wine\DllOverrides' 'd3d9' REG_SZ native
      else
        regset 'HKCU\Software\Wine\DllOverrides' 'd3d9' REG_SZ builtin
      fi ;;
    builtin)
      regset 'HKCU\Software\Wine\DllOverrides' 'd3d8'     REG_SZ builtin
      regset 'HKCU\Software\Wine\DllOverrides' 'd3d9'     REG_SZ builtin ;;
  esac
}
set_renderer_overrides "$RENDERER"

# map game folder as G:
mkdir -p "$PREFIX/dosdevices"
ln -sfn "$GAME_DIR" "$PREFIX/dosdevices/g:"

# Dec-2026 build auto-enables the Windows-only D3D9On12 path on Intel GPUs
# (a HKCU\SOFTWARE\Microsoft\DirectX\d3d9on12 value read by the real Windows d3d9.dll).
# Under Wine that path does not exist; the kill-switch file makes the game skip it.
if [ ! -f "$GAME_DIR/DisableD3D9on12.txt" ]; then
  : > "$GAME_DIR/DisableD3D9on12.txt"
  ok "DisableD3D9on12.txt created (Windows-only D3D9On12 auto-path skipped under Wine)"
fi

# ----------------------------- 8. Options.ini ------------------------------
PFX_USERS="$PREFIX/drive_c/users"
PFX_USER="$(ls -1 "$PFX_USERS" 2>/dev/null | grep -viE '^(public|default.*)$' | head -n1)"
[ -n "$PFX_USER" ] || PFX_USER="$(id -un)"
DOCS="$PFX_USERS/$PFX_USER/Documents"
if [ ! -d "$DOCS" ] && [ -d "$PFX_USERS/$PFX_USER/My Documents" ]; then
  DOCS="$PFX_USERS/$PFX_USER/My Documents"
fi
mkdir -p "$DOCS"
ZDATA="$DOCS/Command and Conquer Generals Zero Hour Data"
mkdir -p "$ZDATA"

OPTS="$ZDATA/Options.ini"
if [ ! -f "$OPTS" ] || [ "$RESET_OPTIONS" = "1" ]; then
  RES_W="1600"; RES_H="900"
  XR="$(xrandr --current 2>/dev/null)"
  # prefer the PRIMARY monitor (dual-monitor setups report a huge combined screen)
  PM="$(printf '%s\n' "$XR" | grep -oE 'connected primary [0-9]+x[0-9]+' | head -n1 | grep -oE '[0-9]+x[0-9]+')"
  if [ -n "$PM" ]; then
    RES_W="${PM%x*}"; RES_H="${PM#*x}"
  else
    CUR="$(printf '%s\n' "$XR" | grep -oE 'current [0-9]+ x [0-9]+' | head -n1)"
    if [ -n "$CUR" ]; then
      RES_W="$(printf '%s' "$CUR" | grep -oE '[0-9]+' | sed -n 1p)"
      RES_H="$(printf '%s' "$CUR" | grep -oE '[0-9]+' | sed -n 2p)"
    fi
  fi
  WOPT="no"
  cat > "$OPTS" <<EOF
Resolution = $RES_W $RES_H
Windowed = $WOPT
UseAlternateMouse = yes
HoldShift = yes
ScrollFactor = 100
CampaignDifficulty = 1
Gamma = 50
MusicVolume = 55
SFXVolume = 80
VoiceVolume = 70
SpeechVolume = 70
MovieVolume = 80
EOF
  ok "Options.ini written ($RES_W x $RES_H, fullscreen) -> $ZDATA"
else
  ok "Options.ini already exists (use --reset-options to rewrite)"
fi

# ----------------------------- 9. launcher + shortcuts ---------------------
cp -f "$SCRIPT_DIR/generals-zh.sh" "$GAME_DIR/play-generals.sh"
if [ -f "$SCRIPT_DIR/zh-filecheck.sh" ]; then
  cp -f "$SCRIPT_DIR/zh-filecheck.sh" "$GAME_DIR/zh-filecheck.sh"
fi
chmod +x "$GAME_DIR/play-generals.sh" "$SCRIPT_DIR/generals-zh.sh" \
         "$SCRIPT_DIR/install-linux.sh" "$SCRIPT_DIR/uninstall-linux.sh" \
         "$SCRIPT_DIR/zh-filecheck.sh" "$GAME_DIR/zh-filecheck.sh" 2>/dev/null || true

WBIN_REL="$WINE_BIN"
cat > "$GAME_DIR/linux-generals.conf" <<EOF
# written by install-linux.sh
RENDERER="$RENDERER"
WINDOWED="0"
WINEPREFIX="$PREFIX"
WINE_BIN="$WBIN_REL"
VDESKTOP="1"
VDESKTOP_SIZE="${RES_W:-1920}x${RES_H:-1080}"
EOF
echo "$RENDERER" > "$GAME_DIR/.renderer-applied"

APPDIR="$HOME/.local/share/applications"
ICOINI="$HOME/.local/share/icons"
if [ "${NO_SHORTCUTS:-0}" != "1" ]; then
  mkdir -p "$APPDIR" "$ICOINI"
  if [ -f "$SCRIPT_DIR/icons/generals-zh.png" ]; then
    cp -f "$SCRIPT_DIR/icons/generals-zh.png" "$ICOINI/generals-zh-x64.png"
    ICON_LINE="Icon=$ICOINI/generals-zh-x64.png"
  else
    ICON_LINE="Icon=applications-games"
  fi
  cat > "$APPDIR/generals-zh-x64.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Generals: Zero Hour (x64)
Comment=Command & Conquer Generals - Zero Hour (64-bit, Wine)
Exec="$GAME_DIR/play-generals.sh"
Path=$GAME_DIR
$ICON_LINE
Terminal=false
Categories=Game;Strategy;
StartupWMClass=generalszh.exe
EOF
  chmod +x "$APPDIR/generals-zh-x64.desktop" 2>/dev/null || true
  update-desktop-database "$APPDIR" 2>/dev/null || true
  if [ -d "$HOME/Desktop" ]; then
    cp -f "$APPDIR/generals-zh-x64.desktop" "$HOME/Desktop/" 2>/dev/null || true
    gio set "$HOME/Desktop/generals-zh-x64.desktop" metadata::trusted true 2>/dev/null || true
  fi
  ok "menu/desktop shortcut created"
fi

# ----------------------------- summary -------------------------------------
hr; printf "${C_G}  INSTALL DONE${C_0}\n"; hr
echo "  game     : $GAME_DIR"
echo "  prefix   : $PREFIX"
echo "  renderer : $RENDERER  (dxvk=Vulkan | wrapper=original win d3d8->d3d9 | builtin=OpenGL)"
echo "  language : $LANGUAGE"
echo
echo "  PLAY:"
echo "     from menu:   'Generals: Zero Hour (x64)'"
echo "     or terminal: '$GAME_DIR/play-generals.sh'"
echo "  fullscreen:   $GAME_DIR/play-generals.sh --fullscreen"
echo "  switch render: $GAME_DIR/play-generals.sh --renderer=wrapper|builtin|dxvk"
echo "  diag logs:    $GAME_DIR/play-generals.sh --diag   (ZH_DIAG=1; off in normal play)"
echo "  file check:   $GAME_DIR/zh-filecheck.sh          (all 23 must say MATCH)"
echo "  logs:         $GAME_DIR/logs/"
hr
printf "  نصب کامل شد! از منوی برنامه‌ها یا دستور بالا بازی رو اجرا کن.\n"
printf "  برای تمام‌صفحه:  play-generals.sh --fullscreen\n"
hr
