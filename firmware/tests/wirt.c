/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

/* Die Firmware-Logik auf dem Entwicklungsrechner, als Gegenstelle zum
   Testen: Protokoll-Bytes auf stdin, Antworten auf stdout, die Uhr läuft in
   Echtzeit. Nach jedem Schub eine Zeile Stand auf stderr. */

#define _DEFAULT_SOURCE
#include <poll.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "../src/app.h"
#include "../src/proto.h"

/* Die Anzeige gibt es hier nicht. */
void hw_lcd_pins(unsigned pins)
{
    (void)pins;
}

static void senden(uint8_t b)
{
    if (write(1, &b, 1) != 1)
        _exit(1);
}

static long long jetzt_10ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 100LL + t.tv_nsec / 10000000;
}

int main(void)
{
    static app_t a;
    static proto_t p;
    long long stand;
    uint8_t puffer[256];

    app_init(&a);
    proto_init(&p, senden);
    stand = jetzt_10ms();
    for (;;) {
        struct pollfd f = {0, POLLIN, 0};
        int n = 0, i;
        if (poll(&f, 1, 10) > 0) {
            n = (int)read(0, puffer, sizeof puffer);
            if (n <= 0)
                return 0;
        }
        while (stand < jetzt_10ms()) {
            app_tick(&a, 0);
            proto_tick(&p);
            stand++;
        }
        for (i = 0; i < n; i++)
            proto_byte(&p, &a, puffer[i]);
        if (n) {
            const zeit_t *z = &a.uhr.zeit;
            const wecker_t *w = &a.uhr.wecker;
            fprintf(stderr, "Stand: 20%02d-%02d-%02d %02d:%02d:%02d  Wecker %s%02d:%02d Tage %02x  Meldung \"%.*s\"\n",
                    z->jahr, z->monat, z->tag, z->stunde, z->minute, z->sekunde,
                    !w->da ? "keiner " : w->an ? "ein " : "aus ", w->stunde, w->minute, w->tage,
                    a.meldung_laenge, a.meldung);
        }
    }
}
