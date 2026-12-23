# Speicherkarte des Soft-Cores

Der Vertrag zwischen `firmware/src/hw.h` und dem Soft-Core (`hw/rtl/soc.v`). In der Simulation geprüft, noch nicht auf Hardware.

| Adresse | Name | Zugriff | Bedeutung |
|---|---|---|---|
| `0x00000000`–`0x00001FFF` | RAM | RW | 8 KB Block-RAM, Code, Daten und Stack; Start bei 0 |
| `0x10000000` | TICK100 | R | 32-Bit-Zähler, +1 alle 10 ms, läuft frei |
| `0x10000004` | BUTTONS | R | Bit 0..2 = Taste A, B, C (1 = gedrückt, in Hardware synchronisiert) |
| `0x10000008` | LCD | W | Bit 0 CS, Bit 1 WR, Bit 2 DATA (HT1621) |
| `0x1000000C` | PIEZO | W | Bit 0: Ton an (Frequenz erzeugt die Hardware) |
| `0x10000010` | UART_DATA | RW | lesen: empfangenes Byte, schreiben: senden |
| `0x10000014` | UART_STAT | R | Bit 0: Byte da, Bit 1: Sender frei |

- Die Ganggenauigkeit der Uhr hängt allein an TICK100, also an der Taktquelle.
- UART-Empfang braucht einen Puffer von 128 Byte, weil die Firmware beim Senden und beim LCD-Schreiben nicht nachsieht. Vorschlag für die Baudrate: 115200 8N1.
- Die Firmware ist Startinhalt des Block-RAMs und damit Teil des Bitstreams. Ein Lader ist nicht nötig.
