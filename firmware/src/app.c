/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#include "app.h"

#define MELDUNG_SCHRITT 40  /* 0,4 s je Zeichen */

void app_init(app_t *a)
{
    *a = (app_t){0};
    uhr_init(&a->uhr);
}

static uint8_t plus(uint8_t wert, int min, int max)
{
    return (uint8_t)(wert >= max ? min : wert + 1);
}

/* Nach Jahr/Monat kann der Tag zu groß sein (31.02.). */
static void tag_begrenzen(zeit_t *z)
{
    int max = uhr_tage_im_monat(z->jahr, z->monat);
    if (z->tag > max)
        z->tag = (uint8_t)max;
}

static void feld_plus(app_t *a)
{
    zeit_t *z = &a->uhr.zeit;
    wecker_t *w = &a->uhr.wecker;

    if (a->modus == M_UHR) {
        if (a->feld == 1) z->stunde = plus(z->stunde, 0, 23);
        if (a->feld == 2) z->minute = plus(z->minute, 0, 59);
        if (a->feld == 3) { z->sekunde = 0; z->hundertstel = 0; }
        z->gestellt = 1;
    } else if (a->modus == M_DATUM) {
        if (a->feld == 1) z->tag = plus(z->tag, 1, uhr_tage_im_monat(z->jahr, z->monat));
        if (a->feld == 2) z->monat = plus(z->monat, 1, 12);
        if (a->feld == 3) z->jahr = plus(z->jahr, 0, 99);
        tag_begrenzen(z);
    } else if (a->modus == M_WECKER) {
        if (a->feld == 1) w->stunde = plus(w->stunde, 0, 23);
        if (a->feld == 2) w->minute = plus(w->minute, 0, 59);
        if (a->feld == 3) w->an = !w->an;
        w->da = 1;
    }
}

static void gedrueckt(app_t *a, unsigned neu)
{
    /* Klingelt es, schaltet jede Taste nur den Ton ab. */
    if (a->uhr.wecker.klingelt) {
        a->uhr.wecker.klingelt = 0;
        return;
    }
    if (a->meldung_laenge) {
        a->meldung_laenge = 0;
        return;
    }
    if (neu & TASTE_A) {
        if (a->feld)
            a->feld = 0;
        else
            a->modus = (uint8_t)(a->modus + 1 >= M_ANZAHL ? 0 : a->modus + 1);
    } else if (neu & TASTE_B) {
        if (a->modus == M_STOPP) {
            if (!a->uhr.stopp.laeuft)
                stopp_null(&a->uhr);
        } else {
            a->feld = (uint8_t)(a->feld >= 3 ? 0 : a->feld + 1);
        }
    } else if (neu & TASTE_C) {
        if (a->modus == M_STOPP)
            stopp_start_stopp(&a->uhr);
        else if (a->feld)
            feld_plus(a);
    }
}

void app_tick(app_t *a, unsigned tasten)
{
    uhr_tick(&a->uhr);
    a->blink = (uint8_t)(a->blink >= 99 ? 0 : a->blink + 1);

    /* Entprellen: zwei gleiche Messungen im Abstand von 10 ms. */
    if ((uint8_t)tasten == a->roh) {
        unsigned neu = a->roh & ~a->stabil;
        a->stabil = a->roh;
        if (neu)
            gedrueckt(a, neu);
    }
    a->roh = (uint8_t)tasten;

    if (a->meldung_laenge && ++a->meldung_zeit >= MELDUNG_SCHRITT) {
        a->meldung_zeit = 0;
        /* Durchlaufen, danach noch 6 Schritte leer, dann weg. */
        if (++a->meldung_pos >= a->meldung_laenge + STELLEN_ANZAHL)
            a->meldung_laenge = 0;
    }
}

void app_meldung(app_t *a, const char *text, int laenge)
{
    int i;
    if (laenge < 0)
        laenge = 0;
    if (laenge > MELDUNG_MAX)
        laenge = MELDUNG_MAX;
    for (i = 0; i < laenge; i++)
        a->meldung[i] = text[i];
    a->meldung_laenge = (uint8_t)laenge;
    a->meldung_pos = 0;
    a->meldung_zeit = 0;
}

static void zwei(char *z, int wert)
{
    int zehner = 0;
    while (wert >= 10) {
        wert -= 10;
        zehner++;
    }
    z[0] = (char)('0' + zehner);
    z[1] = (char)('0' + wert);
}

static void drei_paare(anzeige_t *z, int a, int b, int c)
{
    zwei(z->zeichen, a);
    zwei(z->zeichen + 2, b);
    zwei(z->zeichen + 4, c);
    z->punkte = 0x0A; /* hinter Stelle 1 und 3 */
}

void app_zeichnen(const app_t *a, anzeige_t *z)
{
    const zeit_t *t = &a->uhr.zeit;
    const wecker_t *w = &a->uhr.wecker;
    const stoppuhr_t *s = &a->uhr.stopp;
    int aus = a->blink >= 50;
    int i;

    if (a->meldung_laenge) {
        for (i = 0; i < STELLEN_ANZAHL; i++) {
            int p = a->meldung_pos + i;
            z->zeichen[i] = p < a->meldung_laenge ? a->meldung[p] : ' ';
        }
        z->punkte = 0;
        return;
    }

    switch (a->modus) {
    case M_DATUM:
        drei_paare(z, t->tag, t->monat, t->jahr);
        break;
    case M_WECKER:
        drei_paare(z, w->stunde, w->minute, 0);
        z->zeichen[4] = w->an ? 'O' : '-';
        z->zeichen[5] = w->an ? 'N' : '-';
        z->punkte = 0x02;
        break;
    case M_STOPP:
        /* unter 1 h: MM.SS.hh, danach HH.MM.SS */
        if (s->stunde)
            drei_paare(z, s->stunde, s->minute, s->sekunde);
        else
            drei_paare(z, s->minute, s->sekunde, s->hundertstel);
        break;
    default:
        drei_paare(z, t->stunde, t->minute, t->sekunde);
        break;
    }

    if (a->feld && aus) {
        int erste = (a->feld - 1) << 1;
        z->zeichen[erste] = ' ';
        z->zeichen[erste + 1] = ' ';
    } else if (a->modus == M_UHR && !a->feld && !t->gestellt && aus) {
        /* Nie gestellt: die Uhr zeigt das, statt eine Zeit vorzutäuschen. */
        for (i = 0; i < STELLEN_ANZAHL; i++)
            z->zeichen[i] = ' ';
        z->punkte = 0;
    }
}

int app_ton(const app_t *a)
{
    /* Zwei Pieptöne je Sekunde. */
    if (!a->uhr.wecker.klingelt)
        return 0;
    return a->blink < 10 || (a->blink >= 20 && a->blink < 30);
}
