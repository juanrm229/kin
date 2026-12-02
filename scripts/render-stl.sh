#!/usr/bin/env bash
# Render every printable part of the KIN S1, Saku and Kartu cases to hardware/case/stl/.
# Needs OpenSCAD 2021.01 or newer on PATH (set OPENSCAD=/path/to/openscad to override).
set -euo pipefail

cd "$(dirname "$0")/../hardware/case"
OPENSCAD="${OPENSCAD:-openscad}"
mkdir -p stl

for part in front lid buttons coupon; do
  echo "rendering $part"
  "$OPENSCAD" -q -D "part=\"$part\"" -o "stl/kin_s1_${part}.stl" kin_case.scad
  echo "rendering saku $part"
  "$OPENSCAD" -q -D "part=\"$part\"" -o "stl/kin_saku_${part}.stl" kin_saku.scad
done
for part in front cover sleeve buttons coupon; do
  echo "rendering kartu $part"
  "$OPENSCAD" -q -D "part=\"$part\"" -o "stl/kin_kartu_${part}.stl" kin_kartu.scad
done
echo "done: $(ls stl/*.stl | wc -l) files in hardware/case/stl"
