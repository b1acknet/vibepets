#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/pkg dist
root=$PWD
version=$(scripts/version.sh)
numeric=$(scripts/version.sh --numeric)
cache=$root/build/pkg
if [[ -d $cache/cross/usr ]]; then
  export PATH="$cache/cross/usr/bin:$PATH" NSISDIR="$cache/cross/usr/share/nsis"
fi
qt=${QT_WINDOWS:-$cache/6.8.3/mingw_64}
if [[ ! -f $qt/bin/Qt6Core.dll ]]; then
  python3 -m venv "$cache/env"
  "$cache/env/bin/pip" install aqtinstall==3.3.0
  (cd "$cache" && env/bin/aqt install-qt windows desktop 6.8.3 win64_mingw -m qtimageformats --archives qtbase qtsvg)
fi
work=$(mktemp -d "$root/build/windows.XXXXXX")
cd "$work"
mkdir -p app/{platforms,imageformats,styles}
cp "$root"/packaging/{portable.nsi,vibepets.ico} .
prefix=x86_64-w64-mingw32
cxx=$prefix-g++-posix
echo '1 ICON "vibepets.ico"' >app.rc
$prefix-windres --preprocessor="$prefix-cpp-posix" app.rc -O coff -o icon.o
for name in pets editor; do
  "$(qmake6 -query QT_HOST_LIBEXECS)/rcc" --no-compress -name "$name" "$root/$name.qrc" -o "$name.cpp"
done
"$cxx" -std=c++17 "-DVIBEPETS_VERSION=\"$version\"" -O2 -s -mwindows -DUNICODE -D_UNICODE -DQT_NO_DEBUG \
  -I"$qt/include" -I"$qt/include/"Qt{Widgets,Gui,Core,Svg} \
  "$root/main.cpp" pets.cpp editor.cpp icon.o -L"$qt/lib" \
  -lmingw32 -lQt6EntryPoint -lshell32 -lQt6Widgets -lQt6Svg -lQt6Gui -lQt6Core -o app/vibepets.exe
cp "$qt/bin/"Qt6{Core,Gui,Widgets,Svg}.dll app/
for dll in libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll; do
  cp "$("$cxx" -print-file-name="$dll")" app/
done
cp "$qt/plugins/platforms/qwindows.dll" app/platforms/
cp "$qt/plugins/imageformats/"q{webp,svg,ico,jpeg}.dll app/imageformats/
cp "$qt/plugins/styles/qmodernwindowsstyle.dll" app/styles/
makensis -V2 "-DVERSION=$version" "-DNUMERIC=$numeric" portable.nsi
mv VibePets.exe "$root/dist/"
