/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#ifndef PROTO_H
#define PROTO_H

#include "app.h"

/* Protokoll Version 1, siehe docs/protokoll-v1.md (verbindlich) */
#define P_SYNC      0xA5
#define P_VERSION   0x01
#define P_MAX       65          /* Priorität + 64 Zeichen */
#define P_WECKER_LISTE 8        /* höchstens so viele Einträge kennt das Protokoll */

#define P_ZEIT_SETZEN     0x01
#define P_ZEIT_LESEN      0x02
#define P_MELDUNG         0x03
#define P_WECKER_SETZEN   0x04
#define P_WECKER_LESEN    0x05
#define P_STOPPUHR_STATUS 0x06
#define P_ANTWORT         0x80
#define P_FEHLER          0xFF

#define F_VERSION 1
#define F_TYP     2
#define F_LAENGE  3
#define F_SUMME   4
#define F_WERT    5

typedef struct {
    uint8_t stand, version, typ, laenge, pos, crc_tief;
    uint16_t crc;
    uint8_t stille;                 /* 1/100 s seit dem letzten Byte */
    uint8_t daten[P_MAX];
    void (*senden)(uint8_t b);
} proto_t;

void proto_init(proto_t *p, void (*senden)(uint8_t));
void proto_byte(proto_t *p, app_t *a, uint8_t b);
void proto_tick(proto_t *p);

#endif
