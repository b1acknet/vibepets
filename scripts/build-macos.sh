#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
version=$(scripts/version.sh)
mkdir -p dist build
work=$(mktemp -d "$root/build/macos.XXXXXX")
if [[ ${1:-} == --ssh ]]; then
  host=${2:?Укажите user@mac}
  echo "$version" > "$work/VERSION"
  tar cf - assets *.qrc *.cpp *.h *.json packaging/{Info.plist,vibepets.icns} scripts/build-macos.sh scripts/version.sh -C "$work" VERSION |
    ssh -T -- "$host" 'set -eu
      tmp=$(mktemp -d)
      trap '\''rm -rf "$tmp"'\'' EXIT
      cd "$tmp"
      tar xf -
      bash scripts/build-macos.sh >&2
      cat dist/VibePets.dmg' > "$work/VibePets.dmg"
  [[ $(tail -c 512 "$work/VibePets.dmg" | head -c 4) == koly ]]
  mv "$work/VibePets.dmg" dist/
  exit
fi
native=false
if [[ $(uname) == Darwin ]]; then
  native=true
  qt=${QT_MACOS:-$HOME/Qt/6.8.3/macos}
  rcc=$qt/libexec/rcc
  lipo=lipo
else
  qt=${QT_MACOS:-$root/build/pkg/6.8.3/macos}
  rcc=$(qmake6 -query QT_HOST_LIBEXECS)/rcc
  lipo=${LIPO:-lipo}
fi
[[ -f $qt/lib/QtCore.framework/QtCore && -f $qt/plugins/imageformats/libqwebp.dylib ]] ||
  { echo "Укажите QT_MACOS с Qt 6, SVG и WebP (см. README.md)" >&2; exit 1; }
if ! "$native"; then
  for tool in o64-clang++ oa64-clang++ "$lipo" rcodesign zip; do
    command -v "$tool" >/dev/null || { echo "Не найден $tool (см. README.md)" >&2; exit 1; }
  done
fi
app=$work/VibePets.app
contents=$app/Contents
mkdir -p "$contents"/{MacOS,Resources,Frameworks,PlugIns/{platforms,imageformats,styles}}
numeric=$(scripts/version.sh --numeric)
sed "s/@NUMERIC@/$numeric/g;s/@VERSION@/$version/g" packaging/Info.plist > "$contents/Info.plist"
cp packaging/vibepets.icns "$contents/Resources/"
printf '[Paths]\nPlugins = PlugIns\n' > "$contents/Resources/qt.conf"
flags=(-F"$qt/lib")
for module in QtCore QtGui QtWidgets QtSvg QtDBus; do
  fw=$module.framework
  dest=$contents/Frameworks/$fw
  mkdir -p "$dest/Versions/A"
  cp -R "$qt/lib/$fw/Versions/A/"{"$module",Resources} "$dest/Versions/A/"
  ln -s A "$dest/Versions/Current"
  ln -s Versions/Current/Resources "$dest/Resources"
  ln -s "Versions/Current/$module" "$dest/$module"
  flags+=(-I"$qt/lib/$fw/Headers" -framework "$module")
done
for plugin in platforms/libqcocoa styles/libqmacstyle imageformats/libq{webp,svg,jpeg}; do
  cp "$qt/plugins/$plugin.dylib" "$contents/PlugIns/$plugin.dylib"
done
for name in pets editor; do
  "$rcc" --no-compress -name "$name" "$name.qrc" -o "$work/$name.cpp"
done
for arch in x86_64 arm64; do
  if "$native"; then
    compiler=(xcrun clang++ -arch "$arch")
  elif [[ $arch == arm64 ]]; then
    compiler=(oa64-clang++)
  else
    compiler=(o64-clang++)
  fi
  "${compiler[@]}" -std=c++17 "-DVIBEPETS_VERSION=\"$version\"" -mmacosx-version-min=12.0 -O2 -DQT_NO_DEBUG \
    main.cpp "$work/"*.cpp "${flags[@]}" -Wl,-rpath,@executable_path/../Frameworks \
    -o "$work/$arch"
done
bin=$contents/MacOS/vibepets
"$lipo" -create "$work/x86_64" "$work/arm64" -output "$bin"
chmod +x "$bin"
cd "$work"
if "$native"; then
  codesign --force --deep -s - "$app"
  codesign --verify --deep --strict "$app"
  mkdir volume
  mv "$app" volume/
  ln -s /Applications volume/Applications
  hdiutil create -volname 'Vibe Pets' -srcfolder volume -format UDZO VibePets.dmg
  hdiutil verify VibePets.dmg
  mv VibePets.dmg "$root/dist/"
else
  rcodesign sign "$app"
  zip -qry VibePets-macOS.zip VibePets.app
  mv VibePets-macOS.zip "$root/dist/"
fi
