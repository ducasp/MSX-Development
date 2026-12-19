/*
 * popup.h
 *   Reusable screen-0 popup and editable-field primitives.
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

#ifndef _POPUP_HEADER_INCLUDED
#define _POPUP_HEADER_INCLUDED

#include "screen0.h"

#define POPUP_MAX_LINES      4
#define POPUP_MAX_FIELDS     4
#define POPUP_MAX_BUTTONS    3

/* Form layout: a 10-character label, then a 44-column input box. */
#define POPUP_FIELD_BOX_XOFF   13
#define POPUP_FIELD_BOX_W      44
#define POPUP_FIELD_TEXT_XOFF  14
#define POPUP_FIELD_VIEW_W     42

/* PopupField behavior flags. */
#define POPUP_FIELD_NUMERIC    0x01
#define POPUP_FIELD_MASKED     0x02

typedef struct {
    char *text;
    unsigned short maxLen;
    unsigned short cursor;
    unsigned short scroll;
    unsigned char flags;
} PopupField;

typedef struct {
    unsigned char x;
    unsigned char w;
    unsigned char h;
    const char *title;
} PopupFrame;

typedef struct {
    unsigned char y;
    unsigned char xOff;
    unsigned char centered;
    const char *text;
} PopupLine;

/*
 * Declarative popup "class": frame plus text lines, editable fields and
 * buttons. The caller binds it to a Sc0RowBuffer via PopupDrawView().
 */
typedef struct {
    PopupFrame frame;
    PopupLine lines[POPUP_MAX_LINES];
    unsigned char lineCount;
    const char *fieldLabels[POPUP_MAX_FIELDS];
    PopupField *fields[POPUP_MAX_FIELDS];
    unsigned char fieldCount;
    unsigned char focusField;       /* 0..fieldCount-1, or 0xFF for none */
    const char *buttonLabels[POPUP_MAX_BUTTONS];
    unsigned char buttonCount;
    unsigned char buttonRow;
    unsigned char buttonSelected;   /* 0..buttonCount-1, or 0xFF for none */
    unsigned char buttonGap;
} PopupView;

void PopupViewInit(PopupView *view,
                   unsigned char x, unsigned char w, unsigned char h,
                   const char *title);
void PopupAddLine(PopupView *view, unsigned char y, unsigned char xOff,
                  unsigned char centered, const char *text);
void PopupAddField(PopupView *view, const char *label, PopupField *field);
void PopupAddButton(PopupView *view, const char *label);

/*
 * Format a frame title from a prefix and a name. When prefix + text exceeds
 * maxWidth, the name is shortened with "..." (the prefix is preserved if it
 * fits). outSize includes the terminating NUL.
 */
void PopupBuildTitle(char *out, unsigned short outSize,
                     const char *prefix, const char *text,
                     unsigned char maxWidth);

/* Draw one row of the view, overlaying the already-built base row. */
void PopupDrawView(Sc0RowBuffer *row, unsigned char screenRow,
                   unsigned char top, const PopupView *view);

void PopupFieldInit(PopupField *field, char *text,
                    unsigned short maxLen, unsigned char flags);
unsigned char PopupFieldInsert(PopupField *field, unsigned char ch);
unsigned char PopupFieldBackspace(PopupField *field);
unsigned char PopupFieldDelete(PopupField *field);
unsigned char PopupFieldLeft(PopupField *field);
unsigned char PopupFieldRight(PopupField *field);

#endif
