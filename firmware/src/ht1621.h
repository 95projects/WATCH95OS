/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#ifndef HT1621_H
#define HT1621_H

#include "app.h"

void lcd_init(void);
void lcd_zeigen(const anzeige_t *z);
void lcd_test(void);        /* alle Segmente an (Selbsttest) */

#endif
