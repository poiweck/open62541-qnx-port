#!/bin/sh
# Applies the QNX patches in patches/ to the pinned upstream tree in ./upstream.
set -e
cd "$(dirname "$0")/.."
for p in patches/*.patch; do
  echo "Applying $p"
  git -C upstream apply "../$p"
done
echo "All patches applied."
