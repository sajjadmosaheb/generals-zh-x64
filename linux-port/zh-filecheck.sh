#!/usr/bin/env bash
# ============================================================================
#  zh-filecheck.sh - Linux equivalent of zh-filecheck.ps1 (Dec-2026 build)
#  Verifies generalszh.exe + the 22 .big archives against the reference
#  SHA256 list taken from the Windows package (zh-filecheck.ps1).
#  For LAN play run it on both sides: every line must say MATCH.
#
#  Usage:  ./zh-filecheck.sh [path/to/game dir]
#  Output: console + zh-filecheck-out-linux.txt (in the game folder)
# ============================================================================
set -u
SCRIPT_DIR="$(cd -P "$(dirname "${BASH_SOURCE[0]}")" >/dev/null 2>&1 && pwd)"

GAME_DIR="${1:-}"
if [ -z "$GAME_DIR" ]; then
  for c in "$SCRIPT_DIR" \
           "$SCRIPT_DIR/../Generals Zero Hour x64" \
           "$HOME/Games/Generals-ZH-x64-Package/Generals Zero Hour x64" \
           "$HOME/Games/Generals-ZH-x64"; do
    if [ -f "$c/generalszh.exe" ]; then GAME_DIR="$(cd -P "$c" && pwd)"; break; fi
  done
fi
if [ -z "$GAME_DIR" ] || [ ! -f "$GAME_DIR/generalszh.exe" ]; then
  echo "ERROR: game folder not found (generalszh.exe missing)."
  echo "       Usage: $0 /path/to/game-dir"
  exit 2
fi

OUT="$GAME_DIR/zh-filecheck-out-linux.txt"
LINES=()
add() { LINES+=("$1"); printf '%s\n' "$1"; }

add "ZH x64 file check (Linux) - $(date '+%Y-%m-%d %H:%M:%S')"
add "game dir: $GAME_DIR"
add "reference build: Dec-2026 (22 archives + generalszh.exe)"
add ""

okc=0; badc=0
while IFS='|' read -r name size hash; do
  [ -z "$name" ] && continue
  rel="${name//\\//}"
  p="$GAME_DIR/$rel"
  if [ ! -f "$p" ]; then
    add "$(printf '%-22s %12s  %-8s %s' "$name" "-" "MISSING" "$rel")"
    badc=$((badc + 1)); continue
  fi
  asize="$(stat -c %s -- "$p" 2>/dev/null || echo 0)"
  if [ "$asize" != "$size" ]; then
    add "$(printf '%-22s %12s  %-8s expected size %s' "$name" "$asize" "DIFF" "$size")"
    badc=$((badc + 1)); continue
  fi
  ahash="$(sha256sum -- "$p" | awk '{print $1}')"
  if [ "$ahash" = "$hash" ]; then
    add "$(printf '%-22s %12s  %-8s %s' "$name" "$asize" "MATCH" "$ahash")"
    okc=$((okc + 1))
  else
    add "$(printf '%-22s %12s  %-8s %s' "$name" "$asize" "DIFF" "$ahash")"
    badc=$((badc + 1))
  fi
done <<'REFS'
generalszh.exe|7208960|d10d393be51d0355dbe8bbd8590171c5254de1de1ff2ce3c246379b987856a3b
AudioFix.big|248978765|b5a785a8651d02a75a9df7854f5a629d4a68b488a927320733c111e63d989dec
AudioChineseZH.big|164962188|99c6def02daaec87f637d5b5568de1c542b9303ddfbf35f0356c4877101f4677
AudioZH.BIG|55727244|fd28a59c54b3a902df6c7d5c9cfb9153a422a4ae2c6c2d39cbd799ceaec09b01
ChineseZH.BIG|80268944|06cd518775dd125f239f1eeae447df84aedfa54d30bbce9cae8cf9e758b3b01b
gensecZH.big|787464|ac2aaf5536a2f748dc99178aa431280f26d9d85179e6c2abedf5adfabc971b15
INIZH.big|18764687|1a6d41a7a2cb31e67ad2f868aca9264ad069c275e0074f8a0d970a336071e9a0
MapsZH.big|39749312|35cc8947f34f363d69f5045b9ac65f6ee164b8d5a382a1f7af213dbc2a744b96
Music.big|786724|3f2af9c6dcc2b35852556bdc020c95e43c2f43127c50dbff018e12a2bed6116f
MusicZH.big|14936428|872b13d0b061e23b6ec316a04c958ece03a38771107b924d7dca9a09f3970e46
PatchZH.big|118822|450276fbabd19f79dc0143f70fe755e44a99b22c552bc00c5854fc810e615722
ShadersZH.big|996|6246a6906f93261669c8c19e021c8d3484a6f7449bd5e253c8e998c1a9d31d6e
SpeechChineseZH.big|40478276|bb54d1ccab5ba0aa72443ac8b5725024654534cb13440b610519dfb76f64762c
SpeechZH.big|11109244|624791f5b8c806d39892da3586570b9c8f8b94581a9bfa291973e882c340cc2a
TerrainZH.big|8660432|501ef71d12e7a1398800231f2526d47e8e583607f843a2ebcb0c622e26fc73b3
TexturesZH.big|222753036|aa975400abd70e45e13eacf4ab22505ea322941dfc492097c68245cd35d4b791
W3DChineseZH.big|2376221|73f00e7cea6048f7910cb9698fcf6a40663185e74a33ec81ff11823e00f4b999
W3DZH.big|189741064|e308c3aeb49d023ffd98b50400f24643a782a68ac4d2e53171c17fc45d73fdc6
WindowZH.big|8493653|68b519f28d012cd297fae2663d431a4b0e6e416aa7bb1a57a79e5500ebcc14b4
Textures.big|333031108|1303e92c57c9cf4e24bf85b342bd58799924565796f3a4aef65dd4a9967aad5b
Base\W3D.big|184549391|87727b698089cdc32bc378b1746bf315c2a920d5df33cace0d7085e027b67d36
Base\Terrain.big|48342856|4c203b31ccbf7f4a41ca0288d3e782a356a0f75f3315c05a83d7364e19f86f71
Base\shaders.big|1200|b982d3a99c8fae32a6d07ab0994274c1754a0fb08f69646f96d698b3986fe2a5
REFS

add ""
if [ "$badc" -eq 0 ]; then
  add "RESULT: ALL $okc FILES MATCH the reference Dec-2026 build."
else
  add "RESULT: $okc MATCH, $badc PROBLEM(S) - re-copy the bad/missing files (or the whole folder)."
fi
printf '%s\n' "${LINES[@]}" > "$OUT" 2>/dev/null || true
echo
echo "saved: $OUT"
if [ "$badc" -eq 0 ]; then exit 0; else exit 1; fi
