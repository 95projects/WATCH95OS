/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */
/* Läuft auf dem PC: make test. Prüft die Logik, nicht die Hardware. */
#include <stdio.h>
#include <string.h>
#include "../src/hw.h"
#include "../src/app.h"
#include "../src/ht1621.h"
#include "../src/proto.h"

static int fehlschlaege, pruefungen;
#define OK(x) do { pruefungen++; if (!(x)) { fehlschlaege++; \
    printf("FEHLER Zeile %d: %s\n", __LINE__, #x); } } while (0)

/* LCD-Attrappe: sammelt die Bits je CS-Rahmen. */
static unsigned letzte = LCD_CS | LCD_WR;
static char rahmen[64];
static int n;
static uint8_t lcd[64];

void hw_lcd_pins(unsigned p)
{
    if (!(p & LCD_CS) && (p & LCD_WR) && !(letzte & LCD_WR) && n < 63)
        rahmen[n++] = (p & LCD_DATA) ? '1' : '0';
    if ((p & LCD_CS) && !(letzte & LCD_CS)) {
        if (n == 17 && !strncmp(rahmen, "101", 3)) {
            int i, adr = 0, s = 0;
            for (i = 3; i < 9; i++) adr = adr * 2 + (rahmen[i] - '0');
            for (i = 0; i < 8; i++) s |= (rahmen[9 + i] - '0') << i;
            lcd[adr] = (uint8_t)s;
        }
        n = 0;
    }
    letzte = p;
}

static uint8_t tx[64];
static int ntx;
static void senden(uint8_t b) { if (ntx < 64) tx[ntx++] = b; }

static void sekunden(app_t *a, int s) { for (s *= 100; s > 0; s--) app_tick(a, 0); }

static void druecken(app_t *a, unsigned t)
{
    app_tick(a, t); app_tick(a, t); app_tick(a, 0); app_tick(a, 0);
}

static uint16_t crc16(const uint8_t *d, int n)
{
    uint16_t c = 0xFFFF;
    int i, k;
    for (i = 0; i < n; i++) {
        c = (uint16_t)(c ^ (d[i] << 8));
        for (k = 0; k < 8; k++)
            c = (c & 0x8000) ? (uint16_t)((c << 1) ^ 0x1021) : (uint16_t)(c << 1);
    }
    return c;
}

static void rahmen_senden(proto_t *p, app_t *a, uint8_t ver, uint8_t typ,
                          const uint8_t *d, int len, int kaputt)
{
    uint8_t f[80];
    uint16_t c;
    int i, n = 0;
    f[n++] = P_SYNC; f[n++] = ver; f[n++] = typ; f[n++] = (uint8_t)len;
    for (i = 0; i < len; i++) f[n++] = d[i];
    c = (uint16_t)(crc16(f + 1, n - 1) ^ kaputt);
    f[n++] = (uint8_t)c; f[n++] = (uint8_t)(c >> 8);
    ntx = 0;
    for (i = 0; i < n; i++) proto_byte(p, a, f[i]);
}

/* Ein Beispielrahmen aus docs/protokoll-v1.md, als Hex-Text */
static int hex(const char *s, uint8_t *o)
{
    int n = 0; unsigned v; int k;
    while (sscanf(s, "%2x%n", &v, &k) == 1) { o[n++] = (uint8_t)v; s += k; }
    return n;
}

static int zeigt(const app_t *a, const char *s)
{
    anzeige_t z;
    app_zeichnen(a, &z);
    return memcmp(z.zeichen, s, 6) == 0;
}

int main(void)
{
    app_t a;
    proto_t p;
    uhr_t *u;
    int i;

    app_init(&a);
    u = &a.uhr;

    /* Kalender */
    OK(uhr_tage_im_monat(28, 2) == 29);
    OK(uhr_tage_im_monat(27, 2) == 28);
    OK(uhr_tage_im_monat(27, 13) == 0);
    OK(uhr_stellen(u, 27, 12, 31, 23, 59, 59) == 0);
    sekunden(&a, 1);
    OK(u->zeit.jahr == 28 && u->zeit.monat == 1 && u->zeit.tag == 1);
    OK(u->zeit.stunde == 0 && u->zeit.minute == 0 && u->zeit.sekunde == 0);
    OK(uhr_stellen(u, 28, 2, 28, 23, 59, 59) == 0);
    sekunden(&a, 1);
    OK(u->zeit.tag == 29 && u->zeit.monat == 2);
    OK(uhr_stellen(u, 27, 2, 29, 0, 0, 0) == -1);
    OK(uhr_stellen(u, 27, 1, 1, 24, 0, 0) == -1);
    OK(u->zeit.tag == 29);                      /* unverändert */

    /* Ein ganzer Tag, Tick für Tick */
    uhr_stellen(u, 27, 3, 1, 0, 0, 0);
    sekunden(&a, 86400);
    OK(u->zeit.tag == 2 && u->zeit.stunde == 0 && u->zeit.sekunde == 0);

    /* Wecker */
    uhr_stellen(u, 27, 1, 1, 6, 59, 59);
    OK(uhr_wecker(u, 1, 7, 0, 0x7F, 1) == 0);
    OK(!app_ton(&a));
    sekunden(&a, 1);
    OK(u->wecker.klingelt == 60);
    druecken(&a, TASTE_A);
    OK(u->wecker.klingelt == 0 && a.modus == M_UHR);
    uhr_stellen(u, 27, 1, 1, 6, 59, 59);
    sekunden(&a, 62);
    OK(u->wecker.klingelt == 0);                /* hört von selbst auf */
    OK(uhr_wecker(u, 1, 25, 0, 0, 1) == -1);

    /* Stoppuhr */
    a.modus = M_STOPP;
    druecken(&a, TASTE_C);
    sekunden(&a, 3661);
    druecken(&a, TASTE_C);
    OK(!u->stopp.laeuft && u->stopp.stunde == 1 && u->stopp.minute == 1);
    OK(zeigt(&a, "010101"));
    druecken(&a, TASTE_B);
    OK(zeigt(&a, "000000"));

    /* Tasten: Prellen zählt nicht, Halten zählt einmal */
    a.modus = M_UHR;
    app_tick(&a, TASTE_A); app_tick(&a, 0); app_tick(&a, 0);
    OK(a.modus == M_UHR);
    for (i = 0; i < 300; i++) app_tick(&a, TASTE_A);
    OK(a.modus == M_DATUM);
    app_tick(&a, 0); app_tick(&a, 0);

    /* Stellen: 31.01. -> Monat + 1 ergibt gültigen Tag */
    uhr_stellen(u, 27, 1, 31, 12, 0, 0);
    druecken(&a, TASTE_B); druecken(&a, TASTE_B);       /* Feld Monat */
    druecken(&a, TASTE_C);
    OK(u->zeit.monat == 2 && u->zeit.tag == 28);
    druecken(&a, TASTE_A);
    OK(a.feld == 0 && a.modus == M_DATUM);

    /* Wochentag aus dem Datum: 1.1.2000 Samstag, 23.12.2026 Mittwoch, 29.2.2028 Dienstag, 31.12.2099 Donnerstag */
    {
        zeit_t z = {0};
        z.jahr = 0;  z.monat = 1;  z.tag = 1;  OK(uhr_wochentag(&z) == 5);
        z.jahr = 26; z.monat = 12; z.tag = 23; OK(uhr_wochentag(&z) == 2);
        z.jahr = 28; z.monat = 2;  z.tag = 29; OK(uhr_wochentag(&z) == 1);
        z.jahr = 99; z.monat = 12; z.tag = 31; OK(uhr_wochentag(&z) == 3);
    }

    /* Wecker mit Wochentagen: 25.12.2026 ist ein Freitag */
    app_init(&a);
    OK(uhr_wecker(u, 1, 7, 0, 0x1F, 1) == 0);          /* Mo-Fr */
    uhr_stellen(u, 26, 12, 25, 6, 59, 59); sekunden(&a, 1); OK(u->wecker.klingelt);
    u->wecker.klingelt = 0;
    uhr_stellen(u, 26, 12, 26, 6, 59, 59); sekunden(&a, 1); OK(!u->wecker.klingelt);
    OK(uhr_wecker(u, 1, 7, 0, 0, 1) == 0);             /* einmalig */
    uhr_stellen(u, 26, 12, 26, 6, 59, 59); sekunden(&a, 1); OK(u->wecker.klingelt && !u->wecker.an);

    /* Protokoll */
    app_init(&a);
    proto_init(&p, senden);
    {
        const uint8_t t[6] = {27, 6, 15, 13, 37, 42};
        rahmen_senden(&p, &a, 1, P_ZEIT_SETZEN, t, 6, 0);
        OK(ntx == 6 && tx[0] == P_SYNC && tx[1] == 1 && tx[2] == 0x81 && tx[3] == 0);
        OK(zeigt(&a, "133742"));
        rahmen_senden(&p, &a, 1, P_ZEIT_LESEN, 0, 0, 0);
        OK(ntx == 12 && tx[2] == 0x82 && !memcmp(tx + 4, t, 6));
        OK(crc16(tx + 1, 9) == (uint16_t)(tx[10] | (tx[11] << 8)));
        rahmen_senden(&p, &a, 1, P_ZEIT_SETZEN, t, 6, 1);
        OK(tx[2] == P_FEHLER && tx[5] == F_SUMME);
        rahmen_senden(&p, &a, 0, P_ZEIT_LESEN, 0, 0, 0);
        OK(tx[2] == P_FEHLER && tx[5] == F_VERSION);
        rahmen_senden(&p, &a, 1, 0x33, 0, 0, 0);
        OK(tx[2] == P_FEHLER && tx[5] == F_TYP);
        rahmen_senden(&p, &a, 1, P_ZEIT_SETZEN, t, 5, 0);
        OK(tx[2] == P_FEHLER && tx[5] == F_LAENGE);
    }
    {
        const uint8_t w[6] = {1, 3, 7, 30, 0x41, 1};
        const uint8_t zwei_w[11] = {2, 1, 7, 0, 0, 1, 2, 8, 0, 0, 1};
        const uint8_t leer = 0;
        rahmen_senden(&p, &a, 1, P_WECKER_LESEN, 0, 0, 0);
        OK(ntx == 7 && tx[3] == 1 && tx[4] == 0);       /* noch keiner */
        rahmen_senden(&p, &a, 1, P_WECKER_SETZEN, w, 6, 0);
        OK(tx[2] == 0x84);
        rahmen_senden(&p, &a, 1, P_WECKER_LESEN, 0, 0, 0);
        OK(ntx == 12 && !memcmp(tx + 4, w, 6));
        rahmen_senden(&p, &a, 1, P_WECKER_SETZEN, zwei_w, 11, 0);
        OK(tx[2] == P_FEHLER && tx[4] == P_WECKER_SETZEN && tx[5] == F_WERT);
        OK(u->wecker.stunde == 7 && u->wecker.minute == 30);   /* unverändert */
        rahmen_senden(&p, &a, 1, P_WECKER_SETZEN, &leer, 1, 0);
        OK(tx[2] == 0x84 && !u->wecker.da && !u->wecker.an);
        rahmen_senden(&p, &a, 1, P_STOPPUHR_STATUS, 0, 0, 0);
        OK(ntx == 11 && tx[2] == 0x86);
    }
    /* Abgebrochener Rahmen blockiert nicht; Müll davor wird übergangen */
    proto_byte(&p, &a, P_SYNC); proto_byte(&p, &a, 1);
    for (i = 0; i < 50; i++) proto_tick(&p);
    proto_byte(&p, &a, 0x00); proto_byte(&p, &a, 0x13);
    rahmen_senden(&p, &a, 1, P_ZEIT_LESEN, 0, 0, 0);
    OK(tx[2] == 0x82);

    /* Die Beispielrahmen der Spezifikation werden angenommen und beantwortet */
    {
        static const char *const anfragen[] = {
            "A5 01 02 00 CE 9D",
            "A5 01 01 06 1B 06 0F 0D 25 2A 80 EB",
            "A5 01 03 09 00 48 41 4C 4C 4F 20 39 35 00 49",
            "A5 01 04 06 01 01 07 1E 1F 01 CB B8",
            "A5 01 04 01 00 85 1D",
            "A5 01 06 00 0A 51",
        };
        static const uint8_t erwartet[] = {0x82, 0x81, 0x83, 0x84, 0x84, 0x86};
        uint8_t f[80];
        int k, n;
        for (k = 0; k < 6; k++) {
            n = hex(anfragen[k], f);
            ntx = 0;
            for (i = 0; i < n; i++) proto_byte(&p, &a, f[i]);
            OK(ntx > 0 && tx[2] == erwartet[k]);
        }
    }

    /* Meldung: 64 Zeichen gehen, 65 nicht; sie läuft durch und verschwindet */
    {
        uint8_t m[66];
        m[0] = 0;
        for (i = 1; i < 66; i++) m[i] = (uint8_t)('A' + i % 26);
        rahmen_senden(&p, &a, 1, P_MELDUNG, m, 65, 0);
        OK(tx[2] == 0x83 && a.meldung_laenge == 64);
        a.meldung_laenge = 0;
        rahmen_senden(&p, &a, 1, P_MELDUNG, m, 66, 0);
        OK(tx[2] == P_FEHLER && tx[5] == F_LAENGE);
        rahmen_senden(&p, &a, 1, P_MELDUNG, (const uint8_t *)"\0HALLO 95", 9, 0);
        OK(zeigt(&a, "HALLO "));
        sekunden(&a, 10);
        OK(a.meldung_laenge == 0);
    }

    /* Nie gestellt: Anzeige blinkt */
    app_init(&a);
    OK(zeigt(&a, "000000"));
    for (i = 0; i < 60; i++) app_tick(&a, 0);
    OK(zeigt(&a, "      "));

    /* LCD-Treiber gegen die Attrappe */
    {
        anzeige_t z = {{'1','2','3','4','5','6'}, 0x0A};
        lcd_init();
        lcd_zeigen(&z);
        OK(lcd[10] == 0x60);
        OK(lcd[8] == (0x3E | 0x80));
        OK(lcd[0] == 0x5F);
        lcd_test();
        OK(lcd[4] == 0xFF);
    }

    printf("%d Prüfungen, %d Fehler\n", pruefungen, fehlschlaege);
    return fehlschlaege != 0;
}
