# WATCH95OS Hardware

Soft-Core für die WATCH95OS-Firmware: PicoRV32, 8 KB Block-RAM, Timer, UART, LCD-Leitungen, Tasten, Piezo.

**Stand:** Die Simulation läuft (12 Prüfungen, 0 Fehler). Ein früherer Stand des Designs ließ sich synthetisieren. Pinzuordnung und Board-Top für das pico-ice fehlen noch, auf Hardware lief nichts.

```
sudo apt install iverilog git python3 gcc-riscv64-unknown-elf
cd hw
make sim        # holt PicoRV32, baut die Firmware, simuliert
```

Lizenz: MPL-2.0 (`../LICENSE`), Copyright (c) 2026 Quadrat. PicoRV32 ist Fremdcode mit eigener Lizenz unter `../Lizenzen/picorv32/`.
