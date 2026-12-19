/*
 * screen0.c
 *   Minimal V9938 TEXT2 80x26.5 row screen API for MSX-DOS.
 *   Revision 1.00
 *
 * Uses V9938 TEXT2 with 212 scan lines (26 full 8-pixel rows plus the top
 * four pixels of row 26). The pattern name table is 80x27 bytes at 0x0000,
 * the pattern generator is at 0x1000, and the colour table is at 0x0A00.
 * Each 10-byte colour-table row is an 80-bit per-character mask selecting
 * the normal colour pair (R#7) or the alternate pair (R#12).
 *
 * Requires SDCC and Fusion-C library to compile.
 * Copyright (c) 2026 Oduvaldo Pavan Junior ( ducasp@gmail.com )
 * All rights reserved.
 *
 * Redistribution and use of this source code or any derivative works, are
 * permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Redistributions may not be sold, nor may they be used in a commercial
 *    product or activity without specific prior written permission.
 * 4. Source code of derivative works MUST be published to the public.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <string.h>
#include "../../fusion-c/header/msx_fusion.h"
#include "screen0.h"
#include "screen0_font.h"

/* Normal: white ink (15) on dark blue paper (4). */
#define SC0_NORMAL_COLOR    0xF4
/* Alternate: black ink (1) on cyan paper (7), used for selection/highlight. */
#define SC0_ALT_COLOR       0x17

__at 0xF3AE unsigned char ucScreen0Lin40;
__at 0xF3AF unsigned char ucScreen0Lin32;
__at 0xF3B0 unsigned char ucScreen0LinLen;
__at 0xFCAF unsigned char ucScreen0ScrMod;

static unsigned char ucSc0OriginalMode;
static unsigned char ucSc0OriginalWidth;

void Sc0Init(void)
{
    ucSc0OriginalMode = ucScreen0ScrMod;
    ucSc0OriginalWidth = ucScreen0LinLen;

    /* Start from a known BIOS text mode, then install the 26.5-row layout. */
    Screen(0);
    Width(80);

    VDPwrite(0, 0x04);          /* TEXT2 mode setup */
    VDPwrite(1, 0x60);          /* display off while loading */
    VDPwrite(2, 0x03);          /* PNT base */
    VDPwrite(3, 0x2F);          /* CT base */
    VDPwrite(4, 0x02);          /* PGT base 0x1000 */
    VDPwrite(7, SC0_NORMAL_COLOR);
    VDPwrite(8, 0x08);          /* 64K x 4-bit VRAM */
    VDPwrite(9, 0x80);          /* 212 scan lines = 26.5 text rows */
    VDPwrite(10, 0x00);
    VDPwrite(12, SC0_ALT_COLOR);
    VDPwrite(13, 0x70);         /* steady alternate colour, no blink */
    VDPwrite(14, 0x00);         /* VRAM page 0 */
    VDPwrite(45, 0x00);         /* V9958 VRAM/ERAM bank 0 */

    CopyRamToVram((void *)sc0Font, 0x1000, 2048);
    Sc0Clear();

    VDPwrite(1, 0x70);          /* display on */
}

void Sc0Finish(void)
{
    /* Restore the original text screen mode and width. Width() relies on
       SCRMOD, so select SCREEN 1 before setting the SCREEN 1 width.
       Both BIOS text mode switches reinitialize the system font. */
    if (ucSc0OriginalMode == 0)
    {
        Width(ucSc0OriginalWidth);
    }
    else if (ucSc0OriginalMode == 1)
    {
        Screen(1);
        Width(ucSc0OriginalWidth);
    }
    else
    {
        Screen(ucSc0OriginalMode);
    }

    /* Keep these mirrors in sync with the restored BIOS work area. */
    if (ucSc0OriginalMode == 0)
        ucScreen0Lin40 = ucSc0OriginalWidth;
    else if (ucSc0OriginalMode == 1)
        ucScreen0Lin32 = ucSc0OriginalWidth;

    Cls();
}

void Sc0SetAlt(Sc0RowBuffer *row, unsigned char col, unsigned char len)
{
    while (len)
    {
        row->attr[col >> 3] |= (unsigned char)(0x80 >> (col & 7));
        ++col;
        --len;
    }
}

void Sc0Clear(void)
{
    Sc0RowBuffer row;
    unsigned char r;
    unsigned char i;

    for (r = 0; r < SC0_TOTAL_ROWS; ++r)
    {
        row.row = r;
        for (i = 0; i < SC0_COLS; ++i)
            row.text[i] = ' ';
        for (i = 0; i < SC0_ATTR_BYTES; ++i)
            row.attr[i] = 0;
        Sc0WriteRow(&row);
    }
}

void Sc0WriteRow(Sc0RowBuffer *row) __z88dk_fastcall
{
    /* Fastcall: HL points to the Sc0RowBuffer. Preserve IX/IY (unused).
       PNT address = row * 80; CT address = 0x0A00 + row * 10.
       The inline assembly leaves all C-visible registers to the compiler. */
    __asm
        ld      a,(hl)
        push    hl
        push    af
        ld      l,a
        ld      h,#0
        add     hl,hl
        add     hl,hl
        add     hl,hl
        add     hl,hl
        push    hl
        add     hl,hl
        add     hl,hl
        pop     de
        add     hl,de
        di
        ld      a,l
        out     (#0x99),a
        ld      a,h
        or      #0x40
        out     (#0x99),a
        pop     af
        pop     hl
        inc     hl
        push    af
        ld      bc,#0x5098
        otir
        pop     af
        push    hl
        ld      l,a
        ld      h,#0
        add     hl,hl
        push    hl
        add     hl,hl
        add     hl,hl
        pop     de
        add     hl,de
        ld      de,#0x0A00
        add     hl,de
        ld      a,l
        out     (#0x99),a
        ld      a,h
        or      #0x40
        out     (#0x99),a
        pop     hl
        ld      bc,#0x0A98
        otir
        ei
    __endasm;
}
