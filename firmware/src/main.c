/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#include "hw.h"
#include "app.h"
#include "ht1621.h"
#include "proto.h"

static app_t app;
static proto_t proto;

static void uart_senden(uint8_t b)
{
    while (!(REG_UART_STAT & 2u))
        ;
    REG_UART_DATA = b;
}

static int anders(const anzeige_t *x, const anzeige_t *y)
{
    int i;
    for (i = 0; i < STELLEN_ANZAHL; i++)
        if (x->zeichen[i] != y->zeichen[i])
            return 1;
    return x->punkte != y->punkte;
}

int main(void)
{
    anzeige_t neu, alt = {{0}, 0};
    uint32_t stand;

    REG_PIEZO = 0;
    app_init(&app);
    proto_init(&proto, uart_senden);

    /* Selbsttest ("POST"): 1 s alle Segmente. */
    lcd_init();
    lcd_test();
    stand = REG_TICK100;
    while (REG_TICK100 - stand < 100u)
        ;

    stand = REG_TICK100;
    for (;;) {
        if (REG_UART_STAT & 1u)
            proto_byte(&proto, &app, (uint8_t)REG_UART_DATA);

        /* Verpasste Ticks werden nachgeholt, die Uhr geht nicht nach. */
        if (stand != REG_TICK100) {
            stand++;
            app_tick(&app, REG_BUTTONS & 7u);
            proto_tick(&proto);
            REG_PIEZO = (uint32_t)app_ton(&app);

            app_zeichnen(&app, &neu);
            if (anders(&neu, &alt)) {
                lcd_zeigen(&neu);
                alt = neu;
            }
        }
    }
}
