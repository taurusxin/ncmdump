#!/usr/bin/env bash
set -euo pipefail
mkdir -p dist stage/bin/licenses
cp LICENSE.txt stage/bin/
for notice in build/vcpkg_installed/"$TRIPLET"/share/*/copyright; do
  port=$(basename "$(dirname "$notice")")
  cp "$notice" "stage/bin/licenses/$port.txt"
done

pack() {
  local kind=$1
  local name="ncmdump-$kind-$VERSION-$PLATFORM-$ARCH"
  shift
  mkdir -p "check/$kind"
  if [[ $PLATFORM == windows ]]; then
    (cd stage/bin && cmake -E tar cf "../../dist/$name.zip" --format=zip "$@" LICENSE.txt licenses)
    (cd "check/$kind" && cmake -E tar xf "../../dist/$name.zip")
  else
    tar czf "dist/$name.tar.gz" -C stage/bin "$@" LICENSE.txt licenses
    tar xzf "dist/$name.tar.gz" -C "check/$kind"
  fi
}

verify() {
  local binary=$1 deps
  if [[ $ARCH == arm64 ]]; then
    file "$binary" | grep -Ei 'arm64|aarch64'
  else
    file "$binary" | grep -Ei 'x86[-_]64'
  fi
  if [[ $PLATFORM == linux ]]; then
    deps=$(ldd "$binary")
    if grep -Ei 'libtag\.|not found' <<< "$deps"; then exit 1; fi
  elif [[ $PLATFORM == macos ]]; then
    deps=$(otool -L "$binary")
    if grep -E '/opt/|/usr/local/|@rpath|libtag\.' <<< "$deps"; then exit 1; fi
  fi
}

if [[ $PLATFORM == windows ]]; then
  pack cli ncmdump.exe libncmdump.dll
  verify check/cli/ncmdump.exe
  verify check/cli/libncmdump.dll
else
  pack cli ncmdump
  verify check/cli/ncmdump
fi
[[ $(check/cli/ncmdump -v | tr -d '\r') == "ncmdump version $VERSION" ]]
check/cli/ncmdump -o check/cli test/test.ncm
test -s check/cli/test.flac

cp stage/licenses/KerneTile*.txt stage/bin/licenses/
case "$PLATFORM" in
  windows) pack gui ncmdump-gui.exe; verify check/gui/ncmdump-gui.exe ;;
  linux)   pack gui ncmdump-gui; verify check/gui/ncmdump-gui ;;
  macos)   pack gui ncmdump-gui.app; verify check/gui/ncmdump-gui.app/Contents/MacOS/ncmdump-gui ;;
esac
