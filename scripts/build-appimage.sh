#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/pkg dist
root=$PWD
version=$(scripts/version.sh)
runtime=$root/build/pkg/runtime
if [[ ! -s $runtime ]]; then
  curl -fsSL https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64 -o "$runtime"
fi
work=$(mktemp -d "$root/build/linux.XXXXXX")
cd "$work"
qmake6 "$root/pets.pro" CONFIG+=release "PET_VERSION=$version"
make -j"${JOBS:-3}"
app=$work/AppDir
mkdir -p "$app"/usr/{bin,lib,plugins/{platforms,imageformats},share/{applications,icons/hicolor/512x512/apps}}
cp vibepets "$app/usr/bin/"
cp "$root"/packaging/vibepets.{desktop,png} "$app/"
cd "$app"
echo "X-AppImage-Version=$version" >> vibepets.desktop
cp vibepets.desktop usr/share/applications/
cp vibepets.png usr/share/icons/hicolor/512x512/apps/
ln -s vibepets.png .DirIcon
cat >AppRun <<'RUN'
#!/bin/sh
base=$(dirname "$(readlink -f "$0")")/usr
export LD_LIBRARY_PATH="$base/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$base/plugins"
exec "$base/bin/vibepets" "$@"
RUN
chmod +x AppRun
printf '[Paths]\nPrefix=..\nPlugins=plugins\n' >usr/bin/qt.conf
plugins=$(qmake6 -query QT_INSTALL_PLUGINS)
cp "$plugins"/platforms/libq{xcb,offscreen}.so usr/plugins/platforms/
cp "$plugins"/imageformats/libq{webp,svg,jpeg}.so usr/plugins/imageformats/
if [[ -f $plugins/platforms/libqwayland.so ]]; then
  cp "$plugins/platforms/libqwayland.so" usr/plugins/platforms/
  cp -r "$plugins"/wayland*-client "$plugins"/wayland-shell-integration usr/plugins/
fi
ldd usr/bin/vibepets usr/plugins/*/*.so | awk '/=> \// {print $3}' | sort -u > ../libraries
while read -r lib; do
  case ${lib##*/} in
    libc.so.*|libm.so.*|libpthread.so.*|libdl.so.*|librt.so.*|libGL*.so.*|libEGL.so.*) continue ;;
  esac
  cp -L "$lib" usr/lib/
done <../libraries
cp -L "$(qmake6 -query QT_INSTALL_LIBS)/libxcb-shape.so.0" usr/lib/
cd ..
mksquashfs AppDir image.sfs -root-owned -noappend -comp zstd -no-progress
cat "$runtime" image.sfs > VibePets-x86_64.AppImage
chmod +x VibePets-x86_64.AppImage
mv VibePets-x86_64.AppImage "$root/dist/"
