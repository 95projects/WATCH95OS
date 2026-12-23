/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#include "proto.h"

enum { S_SYNC, S_VERSION, S_TYP, S_LAENGE, S_DATEN, S_CRC1, S_CRC2 };

#define ZEITLIMIT 50 /* 0,5 s Stille: angefangenen Rahmen verwerfen */

/* CRC-16/CCITT-FALSE, bitweise: RV32I ohne Tabelle und ohne Multiplikation */
static uint16_t crc16(uint16_t c, uint8_t b)
{
    int i;
    c = (uint16_t)(c ^ ((uint16_t)b << 8));
    for (i = 0; i < 8; i++)
        c = (c & 0x8000u) ? (uint16_t)((c << 1) ^ 0x1021u) : (uint16_t)(c << 1);
    return c;
}

void proto_init(proto_t *p, void (*senden)(uint8_t))
{
    *p = (proto_t){0};
    p->senden = senden;
}

static uint16_t raus(proto_t *p, uint16_t c, uint8_t b)
{
    p->senden(b);
    return crc16(c, b);
}

static void antworten(proto_t *p, uint8_t typ, const uint8_t *d, int n)
{
    uint16_t c = 0xFFFF;
    int i;
    p->senden(P_SYNC);
    c = raus(p, c, P_VERSION);
    c = raus(p, c, typ);
    c = raus(p, c, (uint8_t)n);
    for (i = 0; i < n; i++)
        c = raus(p, c, d[i]);
    p->senden((uint8_t)c);
    p->senden((uint8_t)(c >> 8));
}

static void fehler(proto_t *p, uint8_t code)
{
    uint8_t d[2];
    d[0] = p->typ;
    d[1] = code;
    antworten(p, P_FEHLER, d, 2);
}

/* Diese Uhr hat genau einen Wecker: eine Liste mit 0 oder 1 Eintrag. */
static void wecker_setzen(proto_t *p, app_t *a)
{
    const uint8_t *d = p->daten;
    int n;
    if (p->laenge < 1) { fehler(p, F_LAENGE); return; }
    n = d[0];
    if (n > P_WECKER_LISTE) { fehler(p, F_WERT); return; }
    if (p->laenge != 1 + (n << 2) + n) { fehler(p, F_LAENGE); return; }
    if (n > 1) { fehler(p, F_WERT); return; }
    if (n == 0)
        uhr_wecker_loeschen(&a->uhr);
    else if (uhr_wecker(&a->uhr, d[1], d[2], d[3], d[4], d[5])) {
        fehler(p, F_WERT); return;
    }
    antworten(p, P_WECKER_SETZEN | P_ANTWORT, 0, 0);
}

static void ausfuehren(proto_t *p, app_t *a)
{
    const uint8_t *d = p->daten;
    const wecker_t *w = &a->uhr.wecker;
    uint8_t r[6];
    uint8_t ok = p->typ | P_ANTWORT;
    int i;

    switch (p->typ) {
    case P_ZEIT_SETZEN:
        if (p->laenge != 6) { fehler(p, F_LAENGE); return; }
        if (uhr_stellen(&a->uhr, d[0], d[1], d[2], d[3], d[4], d[5])) {
            fehler(p, F_WERT); return;
        }
        antworten(p, ok, 0, 0);
        return;
    case P_ZEIT_LESEN:
        if (p->laenge != 0) { fehler(p, F_LAENGE); return; }
        r[0] = a->uhr.zeit.jahr;   r[1] = a->uhr.zeit.monat;
        r[2] = a->uhr.zeit.tag;    r[3] = a->uhr.zeit.stunde;
        r[4] = a->uhr.zeit.minute; r[5] = a->uhr.zeit.sekunde;
        antworten(p, ok, r, 6);
        return;
    case P_MELDUNG:
        if (p->laenge < 2 || p->laenge > 1 + MELDUNG_MAX) { fehler(p, F_LAENGE); return; }
        if (d[0] > 1) { fehler(p, F_WERT); return; }
        for (i = 1; i < p->laenge; i++)
            if (d[i] < 0x20 || d[i] > 0x7E) { fehler(p, F_WERT); return; }
        app_meldung(a, (const char *)d + 1, p->laenge - 1);
        antworten(p, ok, 0, 0);
        return;
    case P_WECKER_SETZEN:
        wecker_setzen(p, a);
        return;
    case P_WECKER_LESEN:
        if (p->laenge != 0) { fehler(p, F_LAENGE); return; }
        r[0] = w->da;
        r[1] = w->id;    r[2] = w->stunde; r[3] = w->minute;
        r[4] = w->tage;  r[5] = w->an;
        antworten(p, ok, r, w->da ? 6 : 1);
        return;
    case P_STOPPUHR_STATUS:
        if (p->laenge != 0) { fehler(p, F_LAENGE); return; }
        r[0] = a->uhr.stopp.laeuft;  r[1] = a->uhr.stopp.stunde;
        r[2] = a->uhr.stopp.minute;  r[3] = a->uhr.stopp.sekunde;
        r[4] = a->uhr.stopp.hundertstel;
        antworten(p, ok, r, 5);
        return;
    default:
        fehler(p, F_TYP);
    }
}

void proto_byte(proto_t *p, app_t *a, uint8_t b)
{
    p->stille = 0;
    switch (p->stand) {
    case S_SYNC:
        if (b == P_SYNC) {
            p->crc = 0xFFFF;
            p->stand = S_VERSION;
        }
        return;
    case S_VERSION:
        p->version = b;
        p->crc = crc16(p->crc, b);
        p->stand = S_TYP;
        return;
    case S_TYP:
        p->typ = b;
        p->crc = crc16(p->crc, b);
        p->stand = S_LAENGE;
        return;
    case S_LAENGE:
        if (b > P_MAX) {
            fehler(p, F_LAENGE);
            p->stand = S_SYNC;
            return;
        }
        p->laenge = b;
        p->pos = 0;
        p->crc = crc16(p->crc, b);
        p->stand = b ? S_DATEN : S_CRC1;
        return;
    case S_DATEN:
        p->daten[p->pos++] = b;
        p->crc = crc16(p->crc, b);
        if (p->pos >= p->laenge)
            p->stand = S_CRC1;
        return;
    case S_CRC1:
        p->crc_tief = b;
        p->stand = S_CRC2;
        return;
    default:
        p->stand = S_SYNC;
        if ((uint16_t)(p->crc_tief | (b << 8)) != p->crc)
            fehler(p, F_SUMME);
        else if (p->version != P_VERSION)
            fehler(p, F_VERSION);
        else
            ausfuehren(p, a);
    }
}

void proto_tick(proto_t *p)
{
    if (p->stand != S_SYNC && ++p->stille >= ZEITLIMIT)
        p->stand = S_SYNC;
}
