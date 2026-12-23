# WATCH95OS

**English** | [Deutsch](#deutsch)

Firmware for the Retro Watch: a chunky wrist watch with a segment LCD and a Windows 95 look, built as a companion device for [WIN95OS](https://github.com/95projects/WIN95OS) (and open to Android phones as well).

This repository contains the firmware (`firmware/`, C, RV32) and the soft-core hardware design (`hw/`, Verilog).

## Status

Version 0.1. The logic (clock, date, alarm, stopwatch, three buttons, HT1621 driver, protocol v1) passes its tests on a PC (`make test`). The RV32 build runs on the soft-core (PicoRV32) in simulation. An earlier state of the design synthesizes for the iCE40UP5K. The pin assignment for the pico-ice is still missing, and nothing has run on real hardware.

## Target

- RV32 soft-core on a pico-ice board (iCE40UP5K), C firmware
- HT1621 segment LCD
- Connection to the phone via Bluetooth and via USB-serial
- Calls and SMS only through a connected phone; the watch needs a speaker (and a microphone) for calls

The protocol file is the only binding specification; WIN95OS refers to it.

Memory map: `docs/speicherkarte.md`. Protocol: `docs/protokoll-v1.md`.

## Build

You need a RISC-V bare-metal GCC (for example `riscv64-unknown-elf-gcc` or `riscv-none-elf-gcc`).

```
cd firmware
make                       # CROSS=riscv64-unknown-elf- by default
make CROSS=riscv-none-elf-
```

Output: `firmware/build/watch95os.elf`, `.bin` and `.hex`.

Tests on the PC (only needs `gcc` and `make`): `make test`.

`make wirt` (in `firmware/`) builds `build/wirt`: the firmware logic as a program that speaks the protocol on stdin/stdout, as a counterpart for testing the other side.

Simulation of the soft-core (needs `iverilog`, `git`, `python3`): `cd hw && make sim`.

## License

[MPL-2.0](LICENSE). Copyright (c) 2026 Quadrat. Notices of third-party components go into `Lizenzen/`.

## Contributing

- Issues are open. There is no guarantee that they will be handled, only maybe.
- Pull requests are turned off. I decide what goes into the code.
- Forks, changes, redistribution and selling by others are fine under the MPL-2.0. Changes by others live in their own repositories.

---

## Deutsch

Firmware für die Retro Uhr: eine klobige Armbanduhr mit Segment-LCD im Windows-95-Look, gedacht als Begleitgerät für [WIN95OS](https://github.com/95projects/WIN95OS) (und offen für Android-Telefone).

Dieses Repository enthält die Firmware (`firmware/`, C, RV32) und das Soft-Core-Hardwaredesign (`hw/`, Verilog).

### Stand

Version 0.1. Die Logik (Uhr, Datum, Wecker, Stoppuhr, drei Tasten, HT1621-Treiber, Protokoll v1) besteht ihre Tests auf dem PC (`make test`). Der RV32-Build läuft in der Simulation auf dem Soft-Core (PicoRV32). Ein früherer Stand des Designs ließ sich für den iCE40UP5K synthetisieren. Die Pinzuordnung für das pico-ice fehlt noch, und nichts lief auf echter Hardware.

### Bedienung

| Taste | Wirkung |
|---|---|
| A | Uhr → Datum → Wecker → Stoppuhr; beim Stellen: fertig |
| B | Stellen, nächstes Feld; Stoppuhr angehalten: auf 0 |
| C | Wert +1; Stoppuhr: Start/Stopp |

Klingelt der Wecker oder läuft eine Meldung, beendet jede Taste nur das. Nach dem Einschalten blinkt die Zeit, bis sie einmal gestellt wurde.

Wochentage des Weckers kommen nur übers Protokoll. Ab Werk klingelt er an allen sieben Tagen; wer ihn von Hand stellt, ändert die Wochentage nicht.

### Ziel

- RV32-Soft-Core auf einem pico-ice-Board (iCE40UP5K), C-Firmware
- HT1621-Segment-LCD
- Anbindung ans Telefon per Bluetooth und per USB-seriell
- Anrufe und SMS nur über ein verbundenes Telefon; für Anrufe braucht die Uhr einen Lautsprecher (und ein Mikrofon)

Die Protokolldatei ist die einzige verbindliche Spezifikation; WIN95OS verweist darauf.

Speicherkarte: `docs/speicherkarte.md`. Protokoll: `docs/protokoll-v1.md`.

### Bauen

Du brauchst ein RISC-V-Bare-Metal-GCC (zum Beispiel `riscv64-unknown-elf-gcc` oder `riscv-none-elf-gcc`).

```
cd firmware
make                       # standardmäßig CROSS=riscv64-unknown-elf-
make CROSS=riscv-none-elf-
```

Ergebnis: `firmware/build/watch95os.elf`, `.bin` und `.hex`.

Tests auf dem PC (braucht nur `gcc` und `make`): `make test`.

`make wirt` (in `firmware/`) baut `build/wirt`: die Firmware-Logik als Programm, das das Protokoll auf stdin/stdout spricht, als Gegenstelle zum Testen der anderen Seite.

Simulation des Soft-Cores (braucht `iverilog`, `git`, `python3`): `cd hw && make sim`.

### Lizenz

[MPL-2.0](LICENSE). Copyright (c) 2026 Quadrat. Hinweise zu Fremdkomponenten kommen nach `Lizenzen/`.

### Mitmachen

- Issues sind offen. Es gibt keine Garantie, dass sie bearbeitet werden, nur vielleicht.
- Pull Requests sind abgeschaltet. Ich entscheide selbst, was in den Code kommt.
- Forks, Änderungen, Weitergabe und Verkauf durch andere sind mit der MPL-2.0 in Ordnung. Änderungen anderer leben in ihren eigenen Repositories.
