/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#include "hw.h"

void hw_lcd_pins(unsigned pins)
{
    REG_LCD = pins;
}
