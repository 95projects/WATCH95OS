#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Holt PicoRV32 (Fremdcode, ISC-Lizenz) samt Lizenztext, immer denselben Stand.
set -e
# Mit diesem Stand lief die Simulation (23.12.2026). Wer ihn wechselt,
# laesst danach "make sim" laufen.
stand=ef203c2b0a3fb793280f5114941416c425c5b461
ziel=$(dirname "$0")/../../Lizenzen/picorv32
tmp=$(mktemp -d)
git init -q "$tmp"
git -C "$tmp" fetch -q --depth 1 https://github.com/YosysHQ/picorv32 "$stand"
git -C "$tmp" checkout -q FETCH_HEAD
cp "$tmp/picorv32.v" "$tmp/COPYING" "$ziel/"
echo "$stand" > "$ziel/COMMIT"
rm -rf "$tmp"
