# SPDX-License-Identifier: MPL-2.0
# Copyright (c) 2026 Quadrat
"""Firmware-.bin in eine Hex-Datei für $readmemh wandeln (32 Bit je Zeile)."""
import sys

WORTE = 2048  # 8 KB, muss zu rtl/soc.v und link.ld passen

daten = open(sys.argv[1], "rb").read()
if len(daten) > WORTE * 4:
    sys.exit(f"Firmware zu groß: {len(daten)} Byte, Platz sind {WORTE * 4}")
daten += bytes(WORTE * 4 - len(daten))
with open(sys.argv[2], "w") as aus:
    for i in range(0, len(daten), 4):
        aus.write(f"{int.from_bytes(daten[i:i + 4], 'little'):08x}\n")
