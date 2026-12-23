# Retro Watch protocol, version 1 / Retro-Watch-Protokoll, Version 1

**This file is the only binding specification.** The firmware in this repository and WIN95OS follow it; WIN95OS only refers to it.

**Diese Datei ist die einzige verbindliche Spezifikation.** Die Firmware in diesem Repository und WIN95OS richten sich danach; WIN95OS verweist nur darauf.

## Frame / Rahmen

| Offset | Bytes | Field / Feld |
|---|---|---|
| 0 | 1 | sync `A5` |
| 1 | 1 | version `01` |
| 2 | 1 | type / Typ |
| 3 | 1 | payload length n / Länge der Nutzdaten n (0…65) |
| 4 | n | payload / Nutzdaten |
| 4+n | 2 | CRC |

**CRC:** CRC-16/CCITT-FALSE: polynomial `0x1021`, start `0xFFFF`, not reflected, no final XOR. Check value of `"123456789"`: `0x29B1`. It covers version, type, length and payload — **not** the sync byte. / Polynom `0x1021`, Start `0xFFFF`, nicht gespiegelt, kein End-XOR. Prüfwert für `"123456789"`: `0x29B1`. Sie geht über Version, Typ, Länge und Nutzdaten — **nicht** über das Sync-Byte.

**Byte order / Byte-Reihenfolge:** little-endian. The only multi-byte value is the CRC: low byte first. / Little-endian. Der einzige Mehrbytewert ist die CRC: niederwertiges Byte zuerst.

## Receiving / Empfangen

- Bytes before a sync byte are skipped. / Bytes vor einem Sync-Byte werden übergangen.
- A started frame expires after **0.5 s without a byte**. A sender must not pause that long inside a frame. / Ein angefangener Rahmen verfällt nach **0,5 s ohne Byte**. Der Sender darf innerhalb eines Rahmens nicht so lange pausieren.
- A length above 65 or a wrong CRC drops the frame; the watch answers with error 3 or 4 and looks for the next sync byte. / Eine Länge über 65 oder eine falsche CRC verwirft den Rahmen; die Uhr antwortet mit Fehler 3 oder 4 und sucht das nächste Sync-Byte.
- `A5` may occur inside a frame; it is not escaped. / `A5` darf im Rahmen vorkommen; es wird nicht maskiert.

## Requests and replies / Anfragen und Antworten

The phone or computer asks, the watch answers with **type + 0x80**. One request at a time; the asking side waits 4 s. / Telefon oder Rechner fragen, die Uhr antwortet mit **Typ + 0x80**. Immer nur eine Anfrage; die fragende Seite wartet 4 s.

| Type / Typ | Name | Request / Anfrage | Reply / Antwort |
|---|---|---|---|
| `01` | ZEIT_SETZEN | time / Zeit (6) | `81`, empty / leer |
| `02` | ZEIT_LESEN | empty / leer | `82`, time / Zeit (6) |
| `03` | MELDUNG | priority / Priorität (1) + text (1…64) | `83`, empty / leer |
| `04` | WECKER_SETZEN | count / Anzahl (1) + count × alarm / Wecker (5) | `84`, empty / leer |
| `05` | WECKER_LESEN | empty / leer | `85`, count / Anzahl (1) + count × alarm / Wecker (5) |
| `06` | STOPPUHR_STATUS | empty / leer | `86`, running / läuft (0/1), h (0…99), min, s, 1/100 s |

The watch may also send `86` on its own. / Die Uhr darf `86` auch von sich aus senden.

**Time / Zeit (6):** year (0…99 = 2000…2099), month, day, hour, minute, second — **local time**; the watch knows no time zone. / Jahr, Monat, Tag, Stunde, Minute, Sekunde — **Ortszeit**; die Uhr kennt keine Zeitzone.

**Message / Meldung:** priority 0 = normal, 1 = high (the current firmware treats both alike). Text is printable ASCII `20`…`7E`; the sending side transliterates anything else (ä → ae). / Priorität 0 = normal, 1 = wichtig (die jetzige Firmware behandelt beide gleich). Der Text ist druckbares ASCII; alles andere schreibt die sendende Seite um (ä → ae).

**Alarm / Wecker (5):** id, hour / Stunde, minute, weekdays / Wochentage (bit 0 Monday … bit 6 Sunday; `0` = once / Bit 0 Montag … Bit 6 Sonntag; `0` = einmalig), flags (bit 0 on / ein). A list holds up to 8 entries. A watch may accept fewer and then answers error 5; **this firmware takes one**. `WECKER_SETZEN` replaces the whole list. / Eine Liste hat höchstens 8 Einträge. Eine Uhr darf weniger annehmen und antwortet dann mit Fehler 5; **diese Firmware nimmt einen**. `WECKER_SETZEN` ersetzt die ganze Liste.

The watch computes the weekday from its date. A one-time alarm switches itself off when it rings. / Den Wochentag berechnet die Uhr aus ihrem Datum. Ein einmaliger Wecker schaltet sich beim Klingeln selbst aus.

## Errors / Fehler

Type `FF`, payload: affected type, code. / Typ `FF`, Nutzdaten: betroffener Typ, Code.

| Code | Meaning / Bedeutung |
|---|---|
| 1 | version |
| 2 | unknown type / unbekannter Typ |
| 3 | length / Länge |
| 4 | CRC |
| 5 | value / Wert |

With codes 3 and 4 the named type may itself be damaged. / Bei Code 3 und 4 kann der genannte Typ selbst verfälscht sein.

## Example frames / Beispielrahmen

| What / Was | Bytes (hex) |
|---|---|
| ZEIT_LESEN, Anfrage / request | `A5 01 02 00 CE 9D` |
| ZEIT_SETZEN 2027-06-15 13:37:42 | `A5 01 01 06 1B 06 0F 0D 25 2A 80 EB` |
| ZEIT_SETZEN, Antwort / reply | `A5 01 81 00 05 D3` |
| MELDUNG, normal, "HALLO 95" | `A5 01 03 09 00 48 41 4C 4C 4F 20 39 35 00 49` |
| WECKER_SETZEN: id 1, 07:30, Mo–Fr, ein / on | `A5 01 04 06 01 01 07 1E 1F 01 CB B8` |
| WECKER_SETZEN: leere Liste / empty list | `A5 01 04 01 00 85 1D` |
| STOPPUHR_STATUS, Anfrage / request | `A5 01 06 00 0A 51` |
| STOPPUHR_STATUS, Antwort: läuft / running, 00:01:23.40 | `A5 01 86 05 01 00 01 17 28 DF 9D` |
| Fehler / error: WECKER_SETZEN, Wert / value (5) | `A5 01 FF 02 04 05 FF 02` |

## Transport / Übertragung

**Serial / Seriell (UART, USB-serial):** the bytes as they are, 115200 8N1. The watch buffers 128 bytes. / Die Bytes, wie sie sind. Die Uhr puffert 128 Bytes.

**Bluetooth LE:** one GATT service; the watch is the peripheral and names the service UUID in its advertising data. A frame longer than MTU − 3 is split across several writes or notifications. / Ein GATT-Dienst; die Uhr ist die Peripherie und nennt die Dienst-UUID in ihren Werbedaten. Ein Rahmen, der länger als MTU − 3 ist, wird auf mehrere Schreibvorgänge oder Benachrichtigungen verteilt.

| Item / Teil | UUID |
|---|---|
| Service / Dienst | `8519cb0e-d7a4-4c31-9d5d-3b2d9a730aba` |
| Write / Schreiben (central → watch) | `880a34cf-5ac8-4141-9892-09f94884eb7a` |
| Notify / Benachrichtigen (watch → central) | `82cd4839-644f-4eea-8ec5-acbf28f8cd1e` |

**Open / Offen:** it is not checked whether the planned radio module (BM83) allows these UUIDs. This has to be settled before buying it; the frame does not depend on it. / Ob das vorgesehene Funkmodul (BM83) diese UUIDs zulässt, ist nicht geprüft. Das muss vor dem Kauf geklärt sein; der Rahmen hängt nicht davon ab.

## Pairing / Kopplung

Only the user starts pairing. How WIN95OS stores keys is described there. The device address is not part of the protocol. / Gekoppelt wird nur, wenn der Nutzer es anstößt. Wie WIN95OS Schlüssel speichert, steht dort. Die Geräteadresse ist nicht Teil des Protokolls.
