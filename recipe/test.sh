#!/usr/bin/env bash

set -euxo pipefail

cd "$(mktemp -d)"

cat > water.xyz <<'XYZ'
3
water
O  0.000  0.000  0.000
H  0.757  0.586  0.000
H -0.757  0.586  0.000
XYZ

cat > box.inp <<'INP'
tolerance 2.0
filetype xyz
output box.xyz
seed 1
structure water.xyz
  number 100
  inside cube 0. 0. 0. 15.
end structure
INP

# the input from the standard input, as with the Fortran Packmol, and as an argument
packmol < box.inp
rm box.xyz
packmol box.inp
test "$(head -1 box.xyz | tr -d ' ')" = "300"
