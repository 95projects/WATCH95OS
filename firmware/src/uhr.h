/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#ifndef UHR_H
#define UHR_H

#include <stdint.h>

/* Uhrzeit, Datum, Wecker, Stoppuhr. Keine Hardware, kein Teilen, kein Mal
   (RV32I hat beides nicht). Jahre 2000..2099: "durch 4 teilbar" genügt. */

typedef struct {
    uint8_t jahr, monat, tag;       /* jahr: 0..99 = 2000..2099 */
    uint8_t stunde, minute, sekunde;
    uint8_t hundertstel;
    uint8_t gestellt;               /* 0 = seit dem Start nie gestellt */
} zeit_t;

typedef struct {
    uint8_t stunde, minute, an;
    uint8_t tage;                   /* Bit 0 Montag .. Bit 6 Sonntag, 0 = einmalig */
    uint8_t id;                     /* vom Protokoll vergeben, sonst 1 */
    uint8_t da;                     /* 0 = es gibt keinen Wecker (leere Liste) */
    uint8_t klingelt;               /* Restsekunden, 0 = still */
} wecker_t;

typedef struct {
    uint8_t laeuft;
    uint8_t stunde, minute, sekunde, hundertstel;
} stoppuhr_t;

typedef struct {
    zeit_t zeit;
    wecker_t wecker;
    stoppuhr_t stopp;
} uhr_t;

void uhr_init(uhr_t *u);
void uhr_tick(uhr_t *u);            /* genau alle 1/100 s */
int  uhr_tage_im_monat(int jahr, int monat);
/* Rückgabe 0 = übernommen, -1 = ungültig (dann ändert sich nichts). */
int  uhr_stellen(uhr_t *u, int jahr, int monat, int tag,
                 int stunde, int minute, int sekunde);
int  uhr_wochentag(const zeit_t *z);   /* 0 = Montag .. 6 = Sonntag, aus dem Datum */
int  uhr_wecker(uhr_t *u, int id, int stunde, int minute, int tage, int flags);
void uhr_wecker_loeschen(uhr_t *u);

void stopp_start_stopp(uhr_t *u);
void stopp_null(uhr_t *u);

#endif
