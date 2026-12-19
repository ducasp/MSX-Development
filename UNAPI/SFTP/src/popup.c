/*
 * popup.c
 *   Reusable screen-0 popup and editable-field primitives.
 *   All drawing is direct to the Sc0RowBuffer; callers write each row via
 *   Sc0WriteRow() after the popup overlay has been applied.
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

#include "popup.h"

static unsigned short PopupStrLen(const char *text)
{
    unsigned short len = 0;

    while (text[len] != 0)
        ++len;
    return len;
}

static void PopupSetAlt(Sc0RowBuffer *row, unsigned char col, unsigned char len)
{
    while (len)
    {
        row->attr[col >> 3] |= (unsigned char)(0x80 >> (col & 7));
        ++col;
        --len;
    }
}

static void PopupClearAlt(Sc0RowBuffer *row, unsigned char col, unsigned char len)
{
    while (len)
    {
        row->attr[col >> 3] &= (unsigned char)~(0x80 >> (col & 7));
        ++col;
        --len;
    }
}

void PopupViewInit(PopupView *view,
                   unsigned char x, unsigned char w, unsigned char h,
                   const char *title)
{
    unsigned char i;

    view->frame.x = x;
    view->frame.w = w;
    view->frame.h = h;
    view->frame.title = title;
    view->lineCount = 0;
    view->fieldCount = 0;
    view->focusField = 0xFF;
    view->buttonCount = 0;
    view->buttonRow = 0;
    view->buttonSelected = 0xFF;
    view->buttonGap = 2;

    for (i = 0; i < POPUP_MAX_LINES; ++i)
    {
        view->lines[i].y = 0;
        view->lines[i].xOff = 0;
        view->lines[i].centered = 0;
        view->lines[i].text = 0;
    }
    for (i = 0; i < POPUP_MAX_FIELDS; ++i)
    {
        view->fieldLabels[i] = 0;
        view->fields[i] = 0;
    }
    for (i = 0; i < POPUP_MAX_BUTTONS; ++i)
        view->buttonLabels[i] = 0;
}

void PopupAddLine(PopupView *view, unsigned char y, unsigned char xOff,
                  unsigned char centered, const char *text)
{
    PopupLine *line;

    if (view->lineCount >= POPUP_MAX_LINES)
        return;
    line = &view->lines[view->lineCount++];
    line->y = y;
    line->xOff = xOff;
    line->centered = centered;
    line->text = text;
}

void PopupAddField(PopupView *view, const char *label, PopupField *field)
{
    if (view->fieldCount >= POPUP_MAX_FIELDS)
        return;
    view->fieldLabels[view->fieldCount] = label;
    view->fields[view->fieldCount] = field;
    ++view->fieldCount;
}

void PopupAddButton(PopupView *view, const char *label)
{
    if (view->buttonCount >= POPUP_MAX_BUTTONS)
        return;
    view->buttonLabels[view->buttonCount++] = label;
}

void PopupBuildTitle(char *out, unsigned short outSize,
                     const char *prefix, const char *text,
                     unsigned char maxWidth)
{
    unsigned short prefixLen = PopupStrLen(prefix);
    unsigned short textLen = PopupStrLen(text);
    unsigned short maxOut;
    unsigned short available;
    unsigned short i;

    if (outSize == 0)
        return;
    maxOut = (unsigned short)(outSize - 1);
    if ((unsigned short)maxWidth > maxOut)
        maxWidth = (unsigned char)maxOut;

    if (prefixLen > maxWidth)
        prefixLen = maxWidth;
    for (i = 0; i < prefixLen; ++i)
        out[i] = prefix[i];

    if (prefixLen < maxWidth)
    {
        available = (unsigned short)(maxWidth - prefixLen);
        if (textLen <= available)
        {
            for (i = 0; i < textLen; ++i)
                out[prefixLen + i] = text[i];
            prefixLen = (unsigned short)(prefixLen + textLen);
        }
        else if (available >= 3)
        {
            for (i = 0; i < (unsigned short)(available - 3); ++i)
                out[prefixLen + i] = text[i];
            out[prefixLen + available - 3] = '.';
            out[prefixLen + available - 2] = '.';
            out[prefixLen + available - 1] = '.';
            prefixLen = (unsigned short)(prefixLen + available);
        }
        else
        {
            for (i = 0; i < available; ++i)
                out[prefixLen + i] = text[i];
            prefixLen = (unsigned short)(prefixLen + available);
        }
    }
    out[prefixLen] = 0;
}

static void PopupDrawFrame(Sc0RowBuffer *row, unsigned char relY,
                           const PopupFrame *frame)
{
    unsigned char i;
    unsigned short titleLen;
    unsigned short maxTitle;

    PopupSetAlt(row, frame->x, frame->w);

    for (i = 1; i < (unsigned char)(frame->w - 1); ++i)
    {
        if (relY == 0 || relY == (unsigned char)(frame->h - 1))
            row->text[frame->x + i] = 0xC4;
        else
            row->text[frame->x + i] = ' ';
    }

    if (relY == 0)
    {
        row->text[frame->x] = 0xDA;
        row->text[frame->x + frame->w - 1] = 0xBF;

        if (frame->title != 0)
        {
            maxTitle = (unsigned short)(frame->w - 2);
            titleLen = PopupStrLen(frame->title);
            if (titleLen <= maxTitle)
            {
                for (i = 0; i < (unsigned char)titleLen; ++i)
                    row->text[frame->x + 1 + i] =
                            (unsigned char)frame->title[i];
            }
            else if (maxTitle >= 3)
            {
                unsigned short copy = (unsigned short)(maxTitle - 3);
                unsigned short k;
                for (k = 0; k < copy; ++k)
                    row->text[frame->x + 1 + k] =
                            (unsigned char)frame->title[k];
                row->text[frame->x + 1 + copy] = '.';
                row->text[frame->x + 1 + copy + 1] = '.';
                row->text[frame->x + 1 + copy + 2] = '.';
            }
            else
            {
                for (i = 0; i < (unsigned char)maxTitle; ++i)
                    row->text[frame->x + 1 + i] =
                            (unsigned char)frame->title[i];
            }
        }
    }
    else if (relY == (unsigned char)(frame->h - 1))
    {
        row->text[frame->x] = 0xC0;
        row->text[frame->x + frame->w - 1] = 0xD9;
    }
    else
    {
        row->text[frame->x] = 0xB3;
        row->text[frame->x + frame->w - 1] = 0xB3;
    }
}

static void PopupDrawClippedText(Sc0RowBuffer *row, unsigned char x,
                                 unsigned char maxWidth, const char *text)
{
    unsigned short len = PopupStrLen(text);
    unsigned char i;
    unsigned char copyLen;

    if (len <= maxWidth)
    {
        for (i = 0; i < (unsigned char)len; ++i)
            row->text[x + i] = (unsigned char)text[i];
        return;
    }

    if (maxWidth <= 3)
    {
        for (i = 0; i < maxWidth && i < len; ++i)
            row->text[x + i] = (unsigned char)text[i];
        return;
    }

    copyLen = (unsigned char)(maxWidth - 3);
    for (i = 0; i < copyLen; ++i)
        row->text[x + i] = (unsigned char)text[i];
    row->text[x + copyLen] = '.';
    row->text[x + copyLen + 1] = '.';
    row->text[x + copyLen + 2] = '.';
}

static void PopupDrawLine(Sc0RowBuffer *row, unsigned char relY,
                          const PopupView *view, const PopupLine *line)
{
    unsigned char inner;
    unsigned char maxWidth;
    unsigned short len;
    unsigned short displayLen;
    unsigned char start;
    unsigned char i;
    unsigned char x;

    if (line->text == 0 || relY != line->y)
        return;

    inner = (unsigned char)(view->frame.w - 2);
    if (line->centered)
    {
        len = PopupStrLen(line->text);
        displayLen = (len <= inner) ? len : inner;
        start = (unsigned char)(view->frame.x + 1 +
                (((unsigned int)inner - (unsigned int)displayLen) >> 1));
        if (len <= inner)
        {
            for (i = 0; i < (unsigned char)len; ++i)
                row->text[start + i] = (unsigned char)line->text[i];
        }
        else if (inner > 3)
        {
            x = (unsigned char)(inner - 3);
            for (i = 0; i < x; ++i)
                row->text[start + i] = (unsigned char)line->text[i];
            row->text[start + x] = '.';
            row->text[start + x + 1] = '.';
            row->text[start + x + 2] = '.';
        }
        else
        {
            for (i = 0; i < inner; ++i)
                row->text[start + i] = (unsigned char)line->text[i];
        }
    }
    else
    {
        maxWidth = (unsigned char)(view->frame.w - line->xOff - 1);
        PopupDrawClippedText(row, (unsigned char)(view->frame.x + line->xOff),
                             maxWidth, line->text);
    }
}

static unsigned char PopupFieldChar(const PopupField *field,
                                    unsigned short idx)
{
    if (field->flags & POPUP_FIELD_MASKED)
        return (unsigned char)'*';
    return (unsigned char)field->text[idx];
}

static void PopupFieldAdjust(PopupField *field)
{
    unsigned short len = PopupStrLen(field->text);

    if (field->cursor > len)
        field->cursor = len;

    if (len < POPUP_FIELD_VIEW_W ||
        field->cursor < POPUP_FIELD_VIEW_W)
    {
        field->scroll = 0;
        return;
    }

    field->scroll = (unsigned short)(field->cursor -
            POPUP_FIELD_VIEW_W + 1);
}

static void PopupDrawField(Sc0RowBuffer *row, unsigned char relY,
                           const PopupView *view, unsigned char fieldIdx)
{
    unsigned char y = (unsigned char)(fieldIdx + 1);
    const char *label = view->fieldLabels[fieldIdx];
    PopupField *field = view->fields[fieldIdx];
    unsigned char focused;
    unsigned short len;
    unsigned short idx;
    unsigned char i;
    unsigned char ch;
    unsigned char boxStart;
    unsigned char textStart;
    unsigned char labelX;

    if (field == 0 || label == 0 || relY != y)
        return;

    focused = (unsigned char)(view->focusField == fieldIdx);
    labelX = (unsigned char)(view->frame.x + 2);
    boxStart = (unsigned char)(view->frame.x + POPUP_FIELD_BOX_XOFF);
    textStart = (unsigned char)(view->frame.x + POPUP_FIELD_TEXT_XOFF);

    for (i = 0; i < 10 && label[i] != 0; ++i)
        row->text[labelX + i] = (unsigned char)label[i];

    PopupFieldAdjust(field);
    len = PopupStrLen(field->text);

    if (focused)
    {
        PopupClearAlt(row, boxStart, POPUP_FIELD_BOX_W);
        for (i = 0; i < POPUP_FIELD_VIEW_W; ++i)
        {
            idx = (unsigned short)(field->scroll + i);
            ch = (idx < len) ? PopupFieldChar(field, idx) : (unsigned char)' ';
            row->text[textStart + i] = ch;
            if (idx == field->cursor)
                PopupSetAlt(row, (unsigned char)(textStart + i), 1);
        }
    }
    else if (len <= POPUP_FIELD_VIEW_W)
    {
        for (i = 0; i < (unsigned char)len; ++i)
            row->text[textStart + i] = PopupFieldChar(field, i);
    }
    else
    {
        i = (unsigned char)(POPUP_FIELD_VIEW_W - 3);
        for (idx = 0; idx < i; ++idx)
            row->text[textStart + idx] = PopupFieldChar(field, idx);
        row->text[textStart + i] = '.';
        row->text[textStart + i + 1] = '.';
        row->text[textStart + i + 2] = '.';
    }
}

static void PopupDrawButtons(Sc0RowBuffer *row, unsigned char relY,
                             const PopupView *view)
{
    unsigned char i;
    unsigned short total = 0;
    unsigned char len;
    unsigned char inner;
    unsigned char start;
    unsigned char x;

    if (view->buttonCount == 0 || relY != view->buttonRow)
        return;

    for (i = 0; i < view->buttonCount; ++i)
    {
        len = (unsigned char)PopupStrLen(view->buttonLabels[i]);
        total = (unsigned short)(total + len);
        if (i + 1 < view->buttonCount)
            total = (unsigned short)(total + view->buttonGap);
    }

    inner = (unsigned char)(view->frame.w - 2);
    if (total >= inner)
        start = (unsigned char)(view->frame.x + 1);
    else
        start = (unsigned char)(view->frame.x + 1 +
                (((unsigned int)inner - (unsigned int)total) >> 1));

    x = start;
    for (i = 0; i < view->buttonCount; ++i)
    {
        len = (unsigned char)PopupStrLen(view->buttonLabels[i]);
        if (view->buttonSelected == i)
            PopupClearAlt(row, x, len);
        PopupDrawClippedText(row, x, len, view->buttonLabels[i]);
        x = (unsigned char)(x + len + view->buttonGap);
    }
}

void PopupDrawView(Sc0RowBuffer *row, unsigned char screenRow,
                   unsigned char top, const PopupView *view)
{
    unsigned char relY;
    unsigned char i;

    if (view == 0 || view->frame.h == 0)
        return;
    if (screenRow < top ||
        screenRow >= (unsigned char)(top + view->frame.h))
        return;

    relY = (unsigned char)(screenRow - top);
    PopupDrawFrame(row, relY, &view->frame);

    for (i = 0; i < view->lineCount; ++i)
        PopupDrawLine(row, relY, view, &view->lines[i]);
    for (i = 0; i < view->fieldCount; ++i)
        PopupDrawField(row, relY, view, i);
    PopupDrawButtons(row, relY, view);
}

void PopupFieldInit(PopupField *field, char *text,
                    unsigned short maxLen, unsigned char flags)
{
    unsigned short len = PopupStrLen(text);

    if (len > maxLen)
    {
        text[maxLen] = 0;
        len = maxLen;
    }
    field->text = text;
    field->maxLen = maxLen;
    field->cursor = len;
    field->scroll = 0;
    field->flags = flags;
}

unsigned char PopupFieldInsert(PopupField *field, unsigned char ch)
{
    unsigned short len = PopupStrLen(field->text);
    unsigned short i;

    if (len >= field->maxLen)
        return 0;
    if ((field->flags & POPUP_FIELD_NUMERIC) &&
        (ch < '0' || ch > '9'))
        return 0;

    for (i = len; i > field->cursor; --i)
        field->text[i] = field->text[i - 1];
    field->text[field->cursor] = (char)ch;
    field->text[len + 1] = 0;
    ++field->cursor;
    PopupFieldAdjust(field);
    return 1;
}

unsigned char PopupFieldBackspace(PopupField *field)
{
    unsigned short len = PopupStrLen(field->text);
    unsigned short i;

    if (field->cursor == 0)
        return 0;
    for (i = (unsigned short)(field->cursor - 1); i < len; ++i)
        field->text[i] = field->text[i + 1];
    --field->cursor;
    PopupFieldAdjust(field);
    return 1;
}

unsigned char PopupFieldDelete(PopupField *field)
{
    unsigned short len = PopupStrLen(field->text);
    unsigned short i;

    if (field->cursor >= len)
        return 0;
    for (i = field->cursor; i < len; ++i)
        field->text[i] = field->text[i + 1];
    PopupFieldAdjust(field);
    return 1;
}

unsigned char PopupFieldLeft(PopupField *field)
{
    if (field->cursor == 0)
        return 0;
    --field->cursor;
    PopupFieldAdjust(field);
    return 1;
}

unsigned char PopupFieldRight(PopupField *field)
{
    unsigned short len = PopupStrLen(field->text);

    if (field->cursor >= len)
        return 0;
    ++field->cursor;
    PopupFieldAdjust(field);
    return 1;
}
