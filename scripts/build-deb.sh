#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build dist
work=$(mktemp -d "$PWD/build/debian.XXXXXX")
version=$(scripts/version.sh)
deb=$(scripts/version.sh --debian)
src=$work/vibepets-$deb
mkdir -p "$src/debian"
cp -r assets packaging scripts *.cpp *.h *.json *.pro *.qrc README.md "$src/"
cp -r debian/{control,changelog,rules,source} "$src/debian/"
echo "$version" > "$src/VERSION"
sed -i "1s/([^)]*)/($deb)/" "$src/debian/changelog"
(cd "$src" && dpkg-buildpackage -us -uc -j"${JOBS:-3}")
cp "$work"/vibepets_*.{deb,dsc,tar.xz} dist/
