/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

/* HT1621 über drei Leitungen. Daten werden mit der steigenden Flanke von WR
   übernommen. Bei 12 MHz und einer bitseriellen oder kleinen CPU ist jede
   Flanke langsam genug; bei einem schnellen Kern gegen das Datenblatt
   prüfen.
   UNGEPRÜFT: Segmentbelegung und Stellenadressen hängen vom LCD-Modul ab.
   Stimmt die Anzeige nicht, nur die Tabellen hier ändern. */
#include "hw.h"
#include "ht1621.h"

static void bit(int b)
{
    unsigned d = b ? LCD_DATA : 0;
    hw_lcd_pins(d);                 /* CS low, WR low */
    hw_lcd_pins(d | LCD_WR);
}

static void bits(unsigned wert, int anzahl)     /* höchstes Bit zuerst */
{
    while (anzahl--)
        bit((wert >> anzahl) & 1u);
}

static void ende(void)
{
    hw_lcd_pins(LCD_CS | LCD_WR);
}

static void befehl(unsigned cmd)
{
    bits(4, 3);                     /* 100 */
    bits(cmd, 8);
    bit(0);
    ende();
}

static void schreiben(unsigned adresse, unsigned segmente)
{
    int i;
    bits(5, 3);                     /* 101 */
    bits(adresse, 6);
    for (i = 0; i < 8; i++)         /* zwei Nibbles, je D0 zuerst */
        bit((segmente >> ((i & 4) + (i & 3))) & 1u);
    ende();
}

static uint8_t segmente(char c)
{
    static const uint8_t ziffer[10] = {
        0x7D,0x60,0x3E,0x7A,0x63,0x5B,0x5F,0x70,0x7F,0x7B };
    static const uint8_t buchstabe[26] = {
        /* A..Z, so gut 7 Segmente es zulassen */
        0x77,0x4F,0x1D,0x6E,0x1F,0x17,0x5D,0x47,0x05,0x68,0x57,0x0D,0x54,
        0x75,0x4E,0x37,0x73,0x06,0x5B,0x0F,0x6D,0x4C,0x29,0x67,0x6B,0x3E };

    if (c >= '0' && c <= '9') return ziffer[c - '0'];
    if (c >= 'A' && c <= 'Z') return buchstabe[c - 'A'];
    if (c >= 'a' && c <= 'z') return buchstabe[c - 'a'];
    if (c == '-') return 0x02;
    return 0;
}

void lcd_init(void)
{
    ende();
    befehl(0x29);                   /* 1/3 Bias, 4 COM */
    befehl(0x18);                   /* interner RC-Takt */
    befehl(0x01);                   /* System an */
    befehl(0x03);                   /* LCD an */
}

/* Stelle 0 ist links. */
static const uint8_t adresse[STELLEN_ANZAHL] = {10, 8, 6, 4, 2, 0};

void lcd_zeigen(const anzeige_t *z)
{
    int i;
    for (i = 0; i < STELLEN_ANZAHL; i++) {
        unsigned s = segmente(z->zeichen[i]);
        if (z->punkte & (1u << i))
            s |= 0x80;
        schreiben(adresse[i], s);
    }
}

void lcd_test(void)
{
    int i;
    for (i = 0; i < STELLEN_ANZAHL; i++)
        schreiben(adresse[i], 0xFF);
}
