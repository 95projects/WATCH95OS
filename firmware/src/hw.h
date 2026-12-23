/* SPDX-License-Identifier: MPL-2.0 */
/* Copyright (c) 2026 Quadrat */

#ifndef HW_H
#define HW_H

#include <stdint.h>

/* VORSCHLAG, noch kein echtes Design: Es gibt noch keinen Soft-Core. Das
   Verilog muss genau diese Register bereitstellen, oder diese Datei wird an
   das Verilog angepasst. Beschreibung: docs/speicherkarte.md */

#define HW_REG(a)      (*(volatile uint32_t *)(a))

#define REG_TICK100    HW_REG(0x10000000u) /* nur lesen: zählt 1/100 s       */
#define REG_BUTTONS    HW_REG(0x10000004u) /* nur lesen: Bit 0..2 = A, B, C  */
#define REG_LCD        HW_REG(0x10000008u) /* Bit 0 CS, Bit 1 WR, Bit 2 DATA */
#define REG_PIEZO      HW_REG(0x1000000Cu) /* Bit 0: Ton an                  */
#define REG_UART_DATA  HW_REG(0x10000010u) /* lesen: RX, schreiben: TX       */
#define REG_UART_STAT  HW_REG(0x10000014u) /* Bit 0 RX da, Bit 1 TX frei     */

#define LCD_CS    1u
#define LCD_WR    2u
#define LCD_DATA  4u

/* Setzt die drei LCD-Leitungen. Im Test durch eine Attrappe ersetzt. */
void hw_lcd_pins(unsigned pins);

#endif
