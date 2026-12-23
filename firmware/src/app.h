/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#ifndef APP_H
#define APP_H

#include "uhr.h"

#define STELLEN_ANZAHL 6
#define MELDUNG_MAX    64

#define TASTE_A 1u  /* Modus                              */
#define TASTE_B 2u  /* Stellen / weiter / Stoppuhr auf 0  */
#define TASTE_C 4u  /* Plus / Stoppuhr Start-Stopp        */

enum { M_UHR, M_DATUM, M_WECKER, M_STOPP, M_ANZAHL };

/* Was auf dem LCD stehen soll: 6 Zeichen, punkte Bit i = Punkt hinter i. */
typedef struct {
    char zeichen[STELLEN_ANZAHL];
    uint8_t punkte;
} anzeige_t;

typedef struct {
    uhr_t uhr;
    uint8_t modus;
    uint8_t feld;                   /* 0 = nicht am Stellen, sonst 1..3 */
    uint8_t blink;                  /* 0..99 */
    uint8_t roh, stabil;            /* Entprellen */
    char meldung[MELDUNG_MAX];
    uint8_t meldung_laenge, meldung_pos;
    uint16_t meldung_zeit;
} app_t;

void app_init(app_t *a);
void app_tick(app_t *a, unsigned tasten);   /* alle 1/100 s */
void app_meldung(app_t *a, const char *text, int laenge);
void app_zeichnen(const app_t *a, anzeige_t *z);
int  app_ton(const app_t *a);

#endif
