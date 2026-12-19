/*
 * screen0.h
 *   Minimal V9938 TEXT2 80x26.5 row screen API for MSX-DOS.
 *   Revision 1.00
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

#ifndef _SCREEN0_HEADER_INCLUDED
#define _SCREEN0_HEADER_INCLUDED

#define SC0_COLS              80
#define SC0_FULL_ROWS         26
#define SC0_TOTAL_ROWS        27
#define SC0_ATTR_BYTES        10

/* Half-height icon glyphs in the custom font (visible on row 26 only). */
#define SC0_ICON_ACTIVE       0x80
#define SC0_ICON_LEFT_PANE    0x81
#define SC0_ICON_RIGHT_PANE   0x82
#define SC0_ICON_UP           0x83
#define SC0_ICON_DOWN         0x84
#define SC0_ICON_LEFT         0x85
#define SC0_ICON_RIGHT        0x86
#define SC0_ICON_TRACK_DOT    0x87
#define SC0_ICON_TRACK_MARK   0x88

typedef struct {
    unsigned char row;
    unsigned char text[SC0_COLS];
    unsigned char attr[SC0_ATTR_BYTES];
} Sc0RowBuffer;

/* Initialize TEXT2 80x26.5 mode, load the font and clear the screen. */
void Sc0Init(void);

/* Restore the MSX-DOS text screen and clear it. */
void Sc0Finish(void);

/* Clear all 27 PNT rows and their colour tables. */
void Sc0Clear(void);

/* Write one row (0..26): 80 characters and its 80-bit alternate-colour mask. */
void Sc0WriteRow(Sc0RowBuffer *row) __z88dk_fastcall;

/* Set the alternate colour-pair bit for [col, col + len). */
void Sc0SetAlt(Sc0RowBuffer *row, unsigned char col, unsigned char len);

#endif
