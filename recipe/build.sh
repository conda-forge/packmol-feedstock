#!/usr/bin/env bash

set -euxo pipefail

# The executable finds its libraries relative to its own location ($ORIGIN/../lib on Linux,
# @loader_path/../lib on macOS), so the bundle is installed whole, in a directory of its own
# (its libjulia must not clash with that of the julia package), and linked from bin/.
src=bundle
if [[ ! -d ${src}/bin ]]; then
    src=$(echo bundle/packmol-*)
fi
mkdir -p ${PREFIX}/lib/packmol ${PREFIX}/bin
cp -R ${src}/bin ${src}/lib ${src}/share ${PREFIX}/lib/packmol/
ln -s ../lib/packmol/bin/packmol ${PREFIX}/bin/packmol
