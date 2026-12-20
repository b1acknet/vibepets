#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
if [[ -e .git ]] && subject=$(git log -1 --format=%s); then
  :
elif [[ -f VERSION ]]; then
  subject=$(cat VERSION)
else
  subject=$(sed -n '1s/^[^(]*(\([^)]*\)).*/\1/p' debian/changelog | tr '+' '-')
fi
version=$(printf '%s\n' "$subject" | sed -E 's/[^A-Za-z0-9.[:space:]-]//g; s/[[:space:]-]+/-/g; s/^[.-]+//; s/[.-]+$//')
[[ -n $version ]] || version=0.0.0
case ${1:-} in
  --numeric)
    echo "$version" | awk -F. '{
      for(i=1;i<=3;i++){
        if(stop || !match($i,/^[0-9]+/)) stop=1
        n=stop?0:substr($i,1,RLENGTH)+0
        if($i !~ /^[0-9]+$/) stop=1
        printf "%s%d", i==1?"":".", (n>65535?0:n)
      }
      print ""
    }' ;;
  --debian)
    [[ $version == [0-9]* ]] || version=0-$version
    echo "$version" | tr '-' '+' ;;
  '') echo "$version" ;;
  *) exit 2 ;;
esac
