#!/usr/bin/env bash
set -eu
tag=$1
if [[ $tag =~ ^v[0-9]+\.[0-9]+\.[0-9]+(-(alpha|beta|rc)\.[0-9]+)?$ ]]; then
  echo "version=${tag#v}"
  if [[ $tag == *-* ]]; then
    echo 'prerelease=true'
  else
    echo 'prerelease=false'
  fi
fi
