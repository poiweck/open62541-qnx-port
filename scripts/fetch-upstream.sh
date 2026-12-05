#!/bin/sh
# Clones the pinned upstream release into ./upstream (not part of this repo's history).
set -e
TAG=v1.5.10
if [ ! -d upstream/.git ]; then
  git clone --depth 1 --branch "$TAG" https://github.com/open62541/open62541.git upstream
fi
echo "Upstream open62541 $TAG ready in ./upstream"
