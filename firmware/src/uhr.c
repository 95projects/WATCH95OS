/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#include "uhr.h"

#define KLINGELDAUER 60 /* Sekunden */

void uhr_init(uhr_t *u)
{
    *u = (uhr_t){0};
    u->zeit.jahr = 27;
    u->zeit.monat = 1;
    u->zeit.tag = 1;
    u->wecker.id = 1;
    u->wecker.tage = 0x7F;          /* von Hand gestellt: täglich */
}

int uhr_wochentag(const zeit_t *z)
{
    /* Tage seit dem 1.1.2000 (ein Samstag), nur modulo 7: 365 Tage = 1 Rest.
       Ohne Teilen und Mal. */
    static const uint8_t vor[12] = {0,3,3,6,1,4,6,2,5,0,3,5};
    int w = 5 + z->jahr + ((z->jahr + 3) >> 2) + vor[z->monat - 1] + z->tag - 1;
    if (z->monat > 2 && (z->jahr & 3) == 0)
        w++;
    while (w >= 7)
        w -= 7;
    return w;
}

int uhr_tage_im_monat(int jahr, int monat)
{
    static const uint8_t tage[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (monat < 1 || monat > 12)
        return 0;
    if (monat == 2 && (jahr & 3) == 0)
        return 29;
    return tage[monat - 1];
}

static void naechster_tag(zeit_t *z)
{
    if (z->tag < uhr_tage_im_monat(z->jahr, z->monat)) {
        z->tag++;
        return;
    }
    z->tag = 1;
    if (z->monat < 12) {
        z->monat++;
        return;
    }
    z->monat = 1;
    z->jahr = z->jahr < 99 ? z->jahr + 1 : 0;
}

static void sekunde_weiter(uhr_t *u)
{
    zeit_t *z = &u->zeit;

    if (u->wecker.klingelt)
        u->wecker.klingelt--;

    if (++z->sekunde < 60)
        return;
    z->sekunde = 0;
    if (++z->minute >= 60) {
        z->minute = 0;
        if (++z->stunde >= 24) {
            z->stunde = 0;
            naechster_tag(z);
        }
    }
    /* Nur beim Minutenwechsel prüfen: Stellen löst den Wecker nicht aus. */
    if (u->wecker.an && z->stunde == u->wecker.stunde &&
        z->minute == u->wecker.minute &&
        (!u->wecker.tage || (u->wecker.tage >> uhr_wochentag(z)) & 1)) {
        u->wecker.klingelt = KLINGELDAUER;
        if (!u->wecker.tage)
            u->wecker.an = 0;       /* einmalig */
    }
}

static void stopp_tick(stoppuhr_t *s)
{
    if (++s->hundertstel < 100)
        return;
    s->hundertstel = 0;
    if (++s->sekunde < 60)
        return;
    s->sekunde = 0;
    if (++s->minute < 60)
        return;
    s->minute = 0;
    if (++s->stunde >= 100)
        s->stunde = 0;
}

void uhr_tick(uhr_t *u)
{
    if (u->stopp.laeuft)
        stopp_tick(&u->stopp);
    if (++u->zeit.hundertstel >= 100) {
        u->zeit.hundertstel = 0;
        sekunde_weiter(u);
    }
}

int uhr_stellen(uhr_t *u, int jahr, int monat, int tag,
                int stunde, int minute, int sekunde)
{
    if (jahr < 0 || jahr > 99 || tag < 1 ||
        tag > uhr_tage_im_monat(jahr, monat) ||
        stunde < 0 || stunde > 23 || minute < 0 || minute > 59 ||
        sekunde < 0 || sekunde > 59)
        return -1;
    u->zeit.jahr = (uint8_t)jahr;
    u->zeit.monat = (uint8_t)monat;
    u->zeit.tag = (uint8_t)tag;
    u->zeit.stunde = (uint8_t)stunde;
    u->zeit.minute = (uint8_t)minute;
    u->zeit.sekunde = (uint8_t)sekunde;
    u->zeit.hundertstel = 0;
    u->zeit.gestellt = 1;
    return 0;
}

int uhr_wecker(uhr_t *u, int id, int stunde, int minute, int tage, int flags)
{
    if (id < 0 || id > 255 || stunde < 0 || stunde > 23 ||
        minute < 0 || minute > 59 || tage < 0 || tage > 0x7F ||
        flags < 0 || flags > 1)
        return -1;
    u->wecker.id = (uint8_t)id;
    u->wecker.stunde = (uint8_t)stunde;
    u->wecker.minute = (uint8_t)minute;
    u->wecker.tage = (uint8_t)tage;
    u->wecker.an = (uint8_t)flags;
    u->wecker.da = 1;
    u->wecker.klingelt = 0;
    return 0;
}

void uhr_wecker_loeschen(uhr_t *u)
{
    u->wecker = (wecker_t){0};
    u->wecker.id = 1;
    u->wecker.tage = 0x7F;
}

void stopp_start_stopp(uhr_t *u)
{
    u->stopp.laeuft = !u->stopp.laeuft;
}

void stopp_null(uhr_t *u)
{
    u->stopp = (stoppuhr_t){0};
}
