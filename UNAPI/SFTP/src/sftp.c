/*
 * sftp.c
 *   MC-style two-pane SFTP client for MSX-DOS 2 using SSH UNAPI.
 *   Revision 0.90
 *
 * Requires SDCC 4.1.0 and the old Fusion-C ABI.
 * Copyright (c) 2026 Oduvaldo Pavan Junior ( ducasp@gmail.com )
 * All rights reserved.
 */

#include <string.h>
#include "../../fusion-c/header/msx_fusion.h"
#include "../../fusion-c/header/io.h"
#include "../../fusion-c/header/asm.h"
#include "print.h"
#include "screen0.h"
#include "popup.h"
#include "unapi_sftp.h"

#define PANE_WIDTH          40
#define PANE_INNER          38
#define LIST_TOP_SCREEN_ROW 1
#define LIST_ROWS           24
#define LOCAL_HISTORY_MAX   4
#define REMOTE_HISTORY_MAX  4
#define MAX_LOCAL_ENTRIES   64
#define MAX_REMOTE_ENTRIES  64
#define REMOTE_NAME_MAX     127
#define REMOTE_PATH_MAX     255
#define SC0_ROW_TITLE       0
#define SC0_ROW_STATUS      25
#define SC0_ROW_FOOTER      26

#define KEY_ESC             27
#define KEY_TAB             9
#define KEY_ENTER           13
#define KEY_BACKSPACE       8
#define KEY_DELETE          127
#define KEY_SPACE           32
#define KEY_RIGHT           28
#define KEY_LEFT            29
#define KEY_UP              30
#define KEY_DOWN            31
#define KEY_F1              0xF1
#define KEY_F2              0xF2
#define KEY_F3              0xF3
#define KEY_F4              0xF4
#define KEY_F5              0xF5

#define POPUP_TOP           9
#define POPUP_REGION_HEIGHT 8
#define POPUP_HEIGHT        7
#define POPUP_CONFIRM_X     15
#define POPUP_CONFIRM_W     50
#define POPUP_RESULT_X      22
#define POPUP_RESULT_W      36
#define POPUP_MESSAGE_X     20
#define POPUP_MESSAGE_W     40
#define POPUP_CONNECT_X     10
#define POPUP_CONNECT_W     60
#define POPUP_FORM_HEIGHT   8
#define POPUP_RENAME_HEIGHT 5
#define POPUP_MODE_NONE     0
#define POPUP_MODE_CONFIRM  1
#define POPUP_MODE_RESULT   2
#define POPUP_MODE_MESSAGE  3
#define POPUP_MODE_FORM     4
#define POPUP_MODE_HOSTKEY  6
#define POPUP_MODE_EXIT     7
#define POPUP_MODE_RENAME   8

#define CONNECT_SERVER_MAX  127
#define CONNECT_PORT_MAX    5
#define CONNECT_USER_MAX    127
#define CONNECT_PASS_MAX    511
#define CONNECT_FIELD_COUNT 4
#define CONNECT_ACTION_PWD  0
#define CONNECT_ACTION_KEY  1
#define CONNECT_ACTION_CANCEL 2
#define CONNECT_TARGET_MAX  (CONNECT_SERVER_MAX + CONNECT_PORT_MAX + 2)
#define CONNECT_HOSTKEY_SERVER_MAX \
        (CONNECT_SERVER_MAX + CONNECT_PORT_MAX + 12)
#define CONNECT_MASKED_PASS_MAX (POPUP_CONNECT_W - 4 + 1)

#define FNKSTR_ADDRESS      0xF87F
#define FNKSTR_SIZE         160
#define DOS_ERR_NOFIL       0xD7
#define SFTP_LOCAL_END      254

__at 0xFAFC unsigned char ucMODE;

typedef struct {
    char name[16];
    unsigned long size;
    unsigned char isDir;
} LocalEntry;

typedef struct {
    char name[REMOTE_NAME_MAX + 1];
    unsigned char size[8];
    unsigned char type;
} RemoteEntry;

typedef struct {
    unsigned char sel;
    unsigned char top;
    unsigned short hscroll;
} PaneView;

typedef struct {
    char server[CONNECT_SERVER_MAX + 1];
    char port[CONNECT_PORT_MAX + 1];
    char user[CONNECT_USER_MAX + 1];
    char pass[CONNECT_PASS_MAX + 1];
} ConnectFields;

/*
 * Page-2 layout. UNAPI buffers stay outside page 1; all storage is fixed
 * (no heap allocation). Small/medium work buffers are packed after the
 * directory tables to keep the code/data image below 0x8000.
 */
__at 0x85A0 unsigned char ucTransferBuffer[2048];
__at 0x8DA0 unsigned char ucRemotePath[REMOTE_PATH_MAX + 1];
__at 0x8EA0 char chLocalPath[80];
__at 0x8EF0 RemoteEntry remoteEntries[MAX_REMOTE_ENTRIES];
__at 0xB130 LocalEntry localEntries[MAX_LOCAL_ENTRIES];
__at 0xB670 char remoteHistoryPath[REMOTE_HISTORY_MAX][REMOTE_PATH_MAX + 1];

__at 0xBA70 PaneView panes[2];
__at 0xBA78 unsigned short paneMaxH[2];
__at 0xBA7C PaneView localHistory[LOCAL_HISTORY_MAX];
__at 0xBA8C PaneView remoteHistory[REMOTE_HISTORY_MAX];
__at 0xBA9C unsigned char ucLocalDepth;
__at 0xBA9D unsigned char ucRemoteDepth;
__at 0xBA9E unsigned char ucLocalCount;
__at 0xBA9F unsigned char ucRemoteCount;
__at 0xBAA0 unsigned char ucLocalCanGoUp;
__at 0xBAA1 unsigned char ucActivePane;
__at 0xBAA2 Sc0RowBuffer sc0Row;
__at 0xBAFD PopupView popupView;
__at 0xBB33 unsigned char ucPopupMode;
__at 0xBB34 unsigned char ucPopupChoice;
__at 0xBB35 unsigned char ucConnected;
__at 0xBB36 unsigned char ucSshConn;
__at 0xBB37 unsigned char ucPendingConn;
__at 0xBB38 unsigned char ucUnapiReady;
__at 0xBB39 unsigned char ucConnectFocus;
__at 0xBB3A unsigned char ucConnectAction;
__at 0xBB3B unsigned char ucConnectUseKey;
__at 0xBB3C unsigned char ucHostKeyChoice;
__at 0xBB3D ConnectFields connectData;
__at 0xBE43 PopupField connectFields[CONNECT_FIELD_COUNT];
__at 0xBE67 PopupField renameField;
__at 0xBE70 char renameData[REMOTE_NAME_MAX + 1];
__at 0xBEF0 char actionNameBuf[REMOTE_NAME_MAX + 1];
__at 0xBF70 char popupTitleBuf[80];

static unsigned char ucUnapiInitError;

static const char ucStatusDisconnected[] =
        "F1 - Connect F2 - Transfer F3 - Rename F4 - Delete F5 - About";
static const char ucStatusConnected[] =
        "F1 - Disconnect F2 - Transfer F3 - Rename F4 - Delete F5 - About";

/* ------------------------------------------------------------------------- */
/* Small helpers                                                              */
/* ------------------------------------------------------------------------- */

static void CopyStr(char *dst, const char *src, unsigned short maxLen)
{
    unsigned short i = 0;

    while (src[i] != 0 && i < (unsigned short)(maxLen - 1))
    {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = 0;
}

static unsigned short StrLenC(const char *s)
{
    unsigned short n = 0;

    while (s[n] != 0)
        ++n;
    return n;
}

static unsigned short AppendStr(char *dst, const char *src,
                                unsigned short maxLen)
{
    unsigned short len = StrLenC(dst);
    unsigned short i = 0;

    while (src[i] != 0 && len < (unsigned short)(maxLen - 1))
        dst[len++] = src[i++];
    dst[len] = 0;
    return len;
}

static unsigned char FormatU64(const unsigned char *bytes, char *out)
{
    unsigned char work[8];
    char temp[21];
    unsigned char n = 0;
    unsigned char i;
    unsigned char any;
    unsigned int cur;
    unsigned int rem;

    for (i = 0; i < 8; ++i)
        work[i] = bytes[i];

    do
    {
        rem = 0;
        for (i = 8; i > 0; --i)
        {
            cur = (unsigned int)((rem << 8) + work[i - 1]);
            work[i - 1] = (unsigned char)(cur / 10U);
            rem = cur % 10U;
        }
        temp[n++] = (char)('0' + rem);
        any = 0;
        for (i = 0; i < 8; ++i)
            if (work[i] != 0)
                any = 1;
    }
    while (any && n < 20);

    for (i = 0; i < n; ++i)
        out[i] = temp[n - 1 - i];
    out[n] = 0;
    return n;
}

static unsigned char FormatULong(unsigned long value, char *out)
{
    unsigned char bytes[8];

    bytes[0] = (unsigned char)(value & 0xff);
    bytes[1] = (unsigned char)((value >> 8) & 0xff);
    bytes[2] = (unsigned char)((value >> 16) & 0xff);
    bytes[3] = (unsigned char)((value >> 24) & 0xff);
    bytes[4] = 0;
    bytes[5] = 0;
    bytes[6] = 0;
    bytes[7] = 0;
    return FormatU64(bytes, out);
}

static unsigned short SanitizeName(const char *raw, char *out,
                                   unsigned short maxLen)
{
    unsigned short i = 0;
    unsigned char c;

    while (raw[i] != 0 && i < maxLen)
    {
        c = (unsigned char)raw[i];
        if (c < 32 || c > 126)
            c = '?';
        out[i] = (char)c;
        ++i;
    }
    out[i] = 0;
    return i;
}

/* ------------------------------------------------------------------------- */
/* Local MSX-DOS 2 directory pane                                             */
/* ------------------------------------------------------------------------- */

static unsigned char RefreshLocalPath(void)
{
    Z80_registers regs;
    char curDir[80];
    unsigned char drive;
    unsigned char i;
    unsigned short pos = 0;

    regs.Bytes.B = 0;
    regs.UWords.DE = (unsigned int)curDir;
    DosCall(0x59, &regs, REGS_MAIN, REGS_MAIN);
    if (regs.Bytes.A != 0)
        return regs.Bytes.A;

    DosCall(0x19, &regs, REGS_NONE, REGS_AF);
    drive = regs.Bytes.A;

    chLocalPath[pos++] = (char)('A' + drive);
    chLocalPath[pos++] = ':';
    chLocalPath[pos++] = '\\';
    i = 0;
    while (curDir[i] != 0 && pos < 79)
        chLocalPath[pos++] = curDir[i++];
    chLocalPath[pos] = 0;

    ucLocalCanGoUp = (curDir[0] != 0) ? 1 : 0;
    return 0;
}

static void BuildLocalSearchPath(char *search)
{
    unsigned short i = 0;

    while (chLocalPath[i] != 0 && i < 78)
    {
        search[i] = chLocalPath[i];
        ++i;
    }
    if (i == 0 || search[i - 1] != '\\')
        search[i++] = '\\';
    search[i] = 0;
}

static unsigned char LoadLocalDir(void)
{
    Z80_registers regs;
    char searchPath[80];
    unsigned char fib[64];
    unsigned char found;
    unsigned char count = 0;
    unsigned char attr;
    unsigned char i;

    found = RefreshLocalPath();
    if (found != 0)
        return found;

    BuildLocalSearchPath(searchPath);
    for (i = 0; i < 64; ++i)
        fib[i] = 0;
    fib[0] = 0xFF;

    regs.UWords.DE = (unsigned int)searchPath;
    regs.UWords.HL = 0;
    regs.Bytes.B = 0x10; /* include directories */
    regs.UWords.IX = (unsigned int)fib;
    DosCall(0x40, &regs, REGS_ALL, REGS_AF);
    found = regs.Bytes.A;
    if (found == DOS_ERR_NOFIL)
        found = 1; /* empty directory */

    while (found == 0 && count < MAX_LOCAL_ENTRIES)
    {
        attr = fib[14];
        if ((attr & 0x08) == 0 && /* skip volume label */
            !(fib[1] == '.' &&
              (fib[2] == 0 ||
               (fib[2] == '.' && fib[3] == 0))))
        {
            i = 0;
            while (fib[1 + i] != 0 && i < 15)
            {
                localEntries[count].name[i] =
                        (char)fib[1 + i];
                ++i;
            }
            localEntries[count].name[i] = 0;
            localEntries[count].isDir = (attr & 0x10) ? 1 : 0;
            localEntries[count].size =
                ((unsigned long)fib[21]) |
                ((unsigned long)fib[22] << 8) |
                ((unsigned long)fib[23] << 16) |
                ((unsigned long)fib[24] << 24);
            ++count;
        }

        regs.UWords.IX = (unsigned int)fib;
        DosCall(0x41, &regs, REGS_ALL, REGS_AF);
        found = regs.Bytes.A;
        if (found != 0)
            break;
    }

    ucLocalCount = count;
    return 0;
}

static unsigned char LocalChangeDir(const char *path)
{
    return (unsigned char)ChangeDir((char *)path);
}

/* ------------------------------------------------------------------------- */
/* Remote SFTP directory pane                                                 */
/* ------------------------------------------------------------------------- */

static unsigned char LoadRemoteDir(unsigned char conn)
{
    unsigned char handle = 0;
    unsigned char result;
    unsigned char count = 0;
    unsigned char i;
    unsigned int maxBytes = 2048;
    unsigned int entryLen;
    unsigned int retries;
    unsigned char type;
    unsigned char oldCount = ucRemoteCount;

    result = SftpOpenDir(conn, ucRemotePath, &handle);
    if (result != SFTP_ERR_OK)
        return result;

    for (;;)
    {
        retries = 0;
        for (;;)
        {
            entryLen = 0;
            result = SftpReadDir(conn, handle, ucTransferBuffer,
                                 maxBytes, &entryLen);
            if (result == SFTP_ERR_NO_DATA && retries < 1000)
            {
                SftpWait();
                ++retries;
                continue;
            }
            break;
        }

        if (result == SFTP_ERR_BUFFER)
        {
            if (entryLen > maxBytes && entryLen <= 2048)
            {
                maxBytes = entryLen;
                continue;
            }
            break;
        }
        if (result != SFTP_ERR_OK)
            break;
        if (entryLen == 0)
        {
            result = SFTP_ERR_OK;
            break;
        }
        if (entryLen < 17)
            continue;

        if (ucTransferBuffer[16] == '.' &&
            (ucTransferBuffer[17] == 0 ||
             (ucTransferBuffer[17] == '.' &&
              ucTransferBuffer[18] == 0)))
            continue;

        if (count >= MAX_REMOTE_ENTRIES)
            break;

        type = ucTransferBuffer[1];
        remoteEntries[count].type = type;
        for (i = 0; i < 8; ++i)
            remoteEntries[count].size[i] = ucTransferBuffer[2 + i];
        i = 0;
        while (ucTransferBuffer[16 + i] != 0 && i < REMOTE_NAME_MAX)
        {
            remoteEntries[count].name[i] =
                    (char)ucTransferBuffer[16 + i];
            ++i;
        }
        remoteEntries[count].name[i] = 0;
        ++count;
    }

    SftpCloseDir(conn, handle);
    if (result == SFTP_ERR_OK)
        ucRemoteCount = count;
    else
        ucRemoteCount = oldCount;
    return result;
}

/* ------------------------------------------------------------------------- */
/* Pane data access and raw line formatting                                   */
/* ------------------------------------------------------------------------- */

static unsigned char PaneCanGoUp(unsigned char paneIdx)
{
    if (paneIdx == 0)
        return ucLocalCanGoUp;
    return (ucRemoteDepth != 0) ? 1 : 0;
}

static unsigned char PaneCount(unsigned char paneIdx)
{
    unsigned char count = (paneIdx == 0) ? ucLocalCount : ucRemoteCount;

    return (unsigned char)(count + PaneCanGoUp(paneIdx));
}

static unsigned short BuildRawLine(unsigned char paneIdx,
                                   unsigned char displayIdx, char *out)
{
    unsigned char canUp = PaneCanGoUp(paneIdx);
    unsigned char idx;
    unsigned short pos = 0;
    unsigned short target;
    char nameBuf[REMOTE_NAME_MAX + 2];
    char sizeBuf[24];
    unsigned char sizeLen = 0;
    unsigned char i;
    unsigned char isDir;

    if (canUp && displayIdx == 0)
    {
        out[0] = '.';
        out[1] = '.';
        out[2] = 0;
        return 2;
    }

    idx = (unsigned char)(displayIdx - canUp);
    if (paneIdx == 0)
    {
        if (idx >= ucLocalCount)
        {
            out[0] = 0;
            return 0;
        }
        SanitizeName(localEntries[idx].name, nameBuf, 15);
        isDir = localEntries[idx].isDir;
    }
    else
    {
        if (idx >= ucRemoteCount)
        {
            out[0] = 0;
            return 0;
        }
        SanitizeName(remoteEntries[idx].name, nameBuf, REMOTE_NAME_MAX);
        isDir = (remoteEntries[idx].type == 2) ? 1 : 0;
    }

    while (nameBuf[pos] != 0)
    {
        out[pos] = nameBuf[pos];
        ++pos;
    }

    if (isDir)
    {
        out[pos++] = '/';
        out[pos] = 0;
        return pos;
    }

    if (paneIdx == 0)
        sizeLen = FormatULong(localEntries[idx].size, sizeBuf);
    else
        sizeLen = FormatU64(remoteEntries[idx].size, sizeBuf);

    if ((unsigned short)(pos + 1 + sizeLen) <= PANE_INNER)
    {
        target = (unsigned short)(PANE_INNER - sizeLen);
        while (pos < target)
            out[pos++] = ' ';
    }
    else
    {
        out[pos++] = ' ';
        out[pos++] = ' ';
    }

    for (i = 0; i < sizeLen; ++i)
        out[pos++] = sizeBuf[i];
    out[pos] = 0;
    return pos;
}

static void PaneRecalc(unsigned char paneIdx)
{
    PaneView *view = &panes[paneIdx];
    unsigned char count = PaneCount(paneIdx);
    unsigned char i;
    unsigned short maxLen = 0;
    unsigned short len;
    char tmp[160];

    for (i = 0; i < count; ++i)
    {
        len = BuildRawLine(paneIdx, i, tmp);
        if (len > maxLen)
            maxLen = len;
    }

    if (count == 0)
    {
        view->sel = 0;
        view->top = 0;
        view->hscroll = 0;
    }
    else
    {
        if (view->sel >= count)
            view->sel = (unsigned char)(count - 1);
        if (view->top > view->sel)
            view->top = view->sel;
        if ((unsigned int)view->sel >=
            (unsigned int)view->top + LIST_ROWS)
            view->top = (unsigned char)(view->sel - LIST_ROWS + 1);
    }

    {
        unsigned short maxH = (maxLen > PANE_INNER) ?
                (unsigned short)(maxLen - PANE_INNER) : 0;
        paneMaxH[paneIdx] = maxH;
        if (view->hscroll > maxH)
            view->hscroll = maxH;
    }
}

static unsigned char PaneMove(unsigned char paneIdx, unsigned char moveDown)
{
    PaneView *view = &panes[paneIdx];
    unsigned char count = PaneCount(paneIdx);

    if (count == 0)
        return 0;
    if (moveDown)
    {
        if ((unsigned char)(view->sel + 1) >= count)
            return 0;
        ++view->sel;
    }
    else
    {
        if (view->sel == 0)
            return 0;
        --view->sel;
    }

    if (view->sel < view->top)
        view->top = view->sel;
    else if ((unsigned int)view->sel >=
             (unsigned int)view->top + LIST_ROWS)
        view->top = (unsigned char)(view->sel - LIST_ROWS + 1);
    return 1;
}

static unsigned char PaneScrollH(unsigned char paneIdx, unsigned char moveRight)
{
    PaneView *view = &panes[paneIdx];
    unsigned short maxH = paneMaxH[paneIdx];

    if (moveRight)
    {
        if (view->hscroll >= maxH)
            return 0;
        ++view->hscroll;
    }
    else
    {
        if (view->hscroll == 0)
            return 0;
        --view->hscroll;
    }
    return 1;
}

static unsigned char LocalEnterDir(void)
{
    PaneView oldView;
    unsigned char idx;
    unsigned char err;
    unsigned char i;

    oldView = panes[0];

    if (ucLocalCanGoUp && panes[0].sel == 0)
    {
        err = LocalChangeDir("..");
        if (err != 0)
            return err;
        err = LoadLocalDir();
        if (err != 0)
            return err;
        if (ucLocalDepth > 0)
        {
            --ucLocalDepth;
            panes[0] = localHistory[ucLocalDepth];
        }
        else
        {
            panes[0].sel = 0;
            panes[0].top = 0;
            panes[0].hscroll = 0;
        }
        PaneRecalc(0);
        return 0;
    }

    idx = (unsigned char)(panes[0].sel - (ucLocalCanGoUp ? 1 : 0));
    if (panes[0].sel < PaneCanGoUp(0) || idx >= ucLocalCount)
        return 0;
    if (!localEntries[idx].isDir)
        return 0;

    err = LocalChangeDir(localEntries[idx].name);
    if (err != 0)
        return err;

    if (ucLocalDepth < LOCAL_HISTORY_MAX)
        localHistory[ucLocalDepth++] = oldView;
    else
    {
        for (i = 0; i < LOCAL_HISTORY_MAX - 1; ++i)
            localHistory[i] = localHistory[i + 1];
        localHistory[LOCAL_HISTORY_MAX - 1] = oldView;
    }

    err = LoadLocalDir();
    if (err != 0)
        return err;
    panes[0].sel = 0;
    panes[0].top = 0;
    panes[0].hscroll = 0;
    PaneRecalc(0);
    return 0;
}

static unsigned char RemoteEnterDir(unsigned char conn)
{
    PaneView oldView;
    char oldPath[REMOTE_PATH_MAX + 1];
    unsigned char oldDepth;
    unsigned char idx;
    unsigned char err;
    unsigned char i;
    unsigned char nameIdx;
    unsigned short pos;

    oldView = panes[1];
    oldDepth = ucRemoteDepth;

    if (ucRemoteDepth > 0 && panes[1].sel == 0)
    {
        CopyStr(oldPath, (char *)ucRemotePath, REMOTE_PATH_MAX);
        --ucRemoteDepth;
        CopyStr((char *)ucRemotePath,
                remoteHistoryPath[ucRemoteDepth], REMOTE_PATH_MAX);
        panes[1] = remoteHistory[ucRemoteDepth];
        err = LoadRemoteDir(conn);
        if (err != 0)
        {
            CopyStr((char *)ucRemotePath, oldPath, REMOTE_PATH_MAX);
            ucRemoteDepth = oldDepth;
            panes[1] = oldView;
            return err;
        }
        PaneRecalc(1);
        return 0;
    }

    idx = (unsigned char)(panes[1].sel - (ucRemoteDepth ? 1 : 0));
    if (panes[1].sel < PaneCanGoUp(1) || idx >= ucRemoteCount)
        return 0;
    if (remoteEntries[idx].type != 2)
        return 0;

    CopyStr(oldPath, (char *)ucRemotePath, REMOTE_PATH_MAX);

    if (ucRemoteDepth < REMOTE_HISTORY_MAX)
        i = ucRemoteDepth++;
    else
    {
        for (i = 0; i < REMOTE_HISTORY_MAX - 1; ++i)
        {
            CopyStr(remoteHistoryPath[i], remoteHistoryPath[i + 1],
                    REMOTE_PATH_MAX);
            remoteHistory[i] = remoteHistory[i + 1];
        }
        i = REMOTE_HISTORY_MAX - 1;
    }
    CopyStr(remoteHistoryPath[i], (char *)ucRemotePath, REMOTE_PATH_MAX);
    remoteHistory[i] = oldView;

    pos = StrLenC((char *)ucRemotePath);
    if (pos > 0 && ucRemotePath[pos - 1] != '/')
    {
        if (pos < REMOTE_PATH_MAX)
            ucRemotePath[pos++] = '/';
    }
    nameIdx = 0;
    while (remoteEntries[idx].name[nameIdx] != 0 &&
           pos < REMOTE_PATH_MAX)
    {
        ucRemotePath[pos++] =
                (unsigned char)remoteEntries[idx].name[nameIdx];
        ++nameIdx;
    }
    ucRemotePath[pos] = 0;

    err = LoadRemoteDir(conn);
    if (err != 0)
    {
        CopyStr((char *)ucRemotePath, oldPath, REMOTE_PATH_MAX);
        ucRemoteDepth = oldDepth;
        panes[1] = oldView;
        return err;
    }
    panes[1].sel = 0;
    panes[1].top = 0;
    panes[1].hscroll = 0;
    PaneRecalc(1);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Base screen rendering                                                      */
/* ------------------------------------------------------------------------- */

static void RowReset(unsigned char rowNumber)
{
    sc0Row.row = rowNumber;
    memset(sc0Row.text, ' ', SC0_COLS);
    memset(sc0Row.attr, 0, SC0_ATTR_BYTES);
}

static void RowPutString(unsigned char col, const char *text, unsigned char maxLen)
{
    unsigned char i = 0;

    while (i < maxLen && text[i] != 0 && col < SC0_COLS)
        sc0Row.text[col++] = (unsigned char)text[i++];
}

static void RowSetAlt(unsigned char col, unsigned char len)
{
    Sc0SetAlt(&sc0Row, col, len);
}

static unsigned char TitlePutString(unsigned char col,
                                   unsigned char maxCols,
                                   const char *text)
{
    unsigned char i = 0;

    while (i < maxCols && text[i] != 0)
    {
        sc0Row.text[col + i] = (unsigned char)text[i];
        ++i;
    }
    return i;
}

static void BuildTitleRow(void)
{
    char titlePathBuf[80];
    unsigned char paneIdx;
    unsigned char i;
    unsigned char base;
    unsigned char pos;
    unsigned char titleLen;

    RowReset(SC0_ROW_TITLE);

    for (paneIdx = 0; paneIdx < 2; ++paneIdx)
    {
        base = (unsigned char)(paneIdx * PANE_WIDTH);
        sc0Row.text[base] = 0xDA;
        sc0Row.text[base + PANE_WIDTH - 1] = 0xBF;
        for (i = 1; i < PANE_WIDTH - 1; ++i)
            sc0Row.text[base + i] = 0xC4;

        pos = 0;
        if (paneIdx == 0)
            pos = TitlePutString((unsigned char)(base + 2), 36, "Local: ");
        else
            pos = TitlePutString((unsigned char)(base + 2), 36, "Remote: ");

        if (paneIdx == 0)
            pos = (unsigned char)(pos + TitlePutString(
                    (unsigned char)(base + 2 + pos),
                    (unsigned char)(36 - pos), chLocalPath));
        else if (ucConnected)
        {
            SanitizeName((char *)ucRemotePath, titlePathBuf, 70);
            pos = (unsigned char)(pos + TitlePutString(
                    (unsigned char)(base + 2 + pos),
                    (unsigned char)(36 - pos), titlePathBuf));
        }
        else
            pos = (unsigned char)(pos + TitlePutString(
                    (unsigned char)(base + 2 + pos),
                    (unsigned char)(36 - pos), "(not connected)"));

        titleLen = pos;
        sc0Row.text[base + 1] = ' ';
        sc0Row.text[base + 2 + titleLen] = ' ';
        if (paneIdx == ucActivePane)
            RowSetAlt((unsigned char)(base + 2), titleLen);
    }
}

static void RedrawTitleRow(void)
{
    BuildTitleRow();
    Sc0WriteRow(&sc0Row);
}

static void BuildListRow(unsigned char screenRow)
{
    unsigned char visibleIdx = (unsigned char)(screenRow - LIST_TOP_SCREEN_ROW);
    unsigned char paneIdx;
    unsigned char base;
    unsigned char x;
    unsigned char count;
    unsigned char displayIdx;
    unsigned short len;
    unsigned char src;
    char raw[160];

    RowReset(screenRow);

    for (paneIdx = 0; paneIdx < 2; ++paneIdx)
    {
        base = (unsigned char)(paneIdx * PANE_WIDTH);
        sc0Row.text[base] = 0xB3;
        sc0Row.text[base + PANE_WIDTH - 1] = 0xB3;

        count = PaneCount(paneIdx);
        displayIdx = (unsigned char)(panes[paneIdx].top + visibleIdx);
        if (displayIdx < count)
        {
            len = BuildRawLine(paneIdx, displayIdx, raw);
            /* Keep src 8-bit: SDCC 4.1.0 miscompiles adding x to the
               16-bit hscroll field here. Max line length is 149, so
               the scroll offset and index fit in a byte. */
            src = (unsigned char)panes[paneIdx].hscroll;
            for (x = 0; x < PANE_INNER; ++x)
            {
                sc0Row.text[base + 1 + x] =
                        ((unsigned short)src < len) ?
                        (unsigned char)raw[src] : (unsigned char)' ';
                ++src;
            }
            if (paneIdx == ucActivePane &&
                displayIdx == panes[paneIdx].sel)
                RowSetAlt((unsigned char)(base + 1), PANE_INNER);
        }
    }
}

static void RedrawListRow(unsigned char screenRow)
{
    BuildListRow(screenRow);
    Sc0WriteRow(&sc0Row);
}

static void RedrawListAll(void)
{
    unsigned char r;

    for (r = 0; r < LIST_ROWS; ++r)
        RedrawListRow((unsigned char)(LIST_TOP_SCREEN_ROW + r));
}

static void BuildStatusRow(void)
{
    RowReset(SC0_ROW_STATUS);
    RowPutString(0, ucConnected ?
                 ucStatusConnected : ucStatusDisconnected, SC0_COLS);
    memset(sc0Row.attr, 0xFF, SC0_ATTR_BYTES);
}

static void RedrawStatusRow(void)
{
    BuildStatusRow();
    Sc0WriteRow(&sc0Row);
}

static void BuildFooterRow(void)
{
    unsigned char paneIdx;
    unsigned char base;
    unsigned char i;
    unsigned char count;
    unsigned char slot;

    RowReset(SC0_ROW_FOOTER);

    for (paneIdx = 0; paneIdx < 2; ++paneIdx)
    {
        base = (unsigned char)(paneIdx * PANE_WIDTH);
        count = PaneCount(paneIdx);

        if (paneIdx == ucActivePane)
            sc0Row.text[base] = SC0_ICON_ACTIVE;

        sc0Row.text[base + 2] = (paneIdx == 0) ?
                SC0_ICON_LEFT_PANE : SC0_ICON_RIGHT_PANE;

        if (panes[paneIdx].top > 0)
            sc0Row.text[base + 4] = SC0_ICON_UP;
        if ((unsigned int)panes[paneIdx].top + LIST_ROWS < count)
            sc0Row.text[base + 6] = SC0_ICON_DOWN;
        if (panes[paneIdx].hscroll > 0)
            sc0Row.text[base + 8] = SC0_ICON_LEFT;
        else
            sc0Row.text[base + 8] = ' ';
        if (panes[paneIdx].hscroll < paneMaxH[paneIdx])
            sc0Row.text[base + 9] = SC0_ICON_RIGHT;

        for (i = 0; i < 16; ++i)
            sc0Row.text[base + 12 + i] = SC0_ICON_TRACK_DOT;

        if (count > 0)
        {
            if (count > 1)
                slot = (unsigned char)(((unsigned int)panes[paneIdx].sel *
                        15U) / (unsigned int)(count - 1));
            else
                slot = 0;
            if (slot > 15)
                slot = 15;
            sc0Row.text[base + 12 + slot] = SC0_ICON_TRACK_MARK;
        }

        if (paneIdx == ucActivePane)
            RowSetAlt(base, PANE_WIDTH);
    }
}

static void RedrawFooterRow(void)
{
    BuildFooterRow();
    Sc0WriteRow(&sc0Row);
}

static void RedrawBaseRow(unsigned char row)
{
    if (row == SC0_ROW_TITLE)
        BuildTitleRow();
    else if (row >= LIST_TOP_SCREEN_ROW &&
             row < (unsigned char)(LIST_TOP_SCREEN_ROW + LIST_ROWS))
        BuildListRow(row);
    else if (row == SC0_ROW_STATUS)
        BuildStatusRow();
    else if (row == SC0_ROW_FOOTER)
        BuildFooterRow();
    else
        RowReset(row);
}

static void RedrawAll(void)
{
    RedrawTitleRow();
    RedrawListAll();
    RedrawStatusRow();
    RedrawFooterRow();
}

static void RedrawSelectionChange(unsigned char paneIdx, unsigned char oldSel)
{
    PaneView *view = &panes[paneIdx];
    unsigned char rowOld = 0xFF;
    unsigned char rowNew = 0xFF;

    if (oldSel >= view->top &&
        oldSel < (unsigned char)(view->top + LIST_ROWS))
    {
        rowOld = (unsigned char)(LIST_TOP_SCREEN_ROW + oldSel - view->top);
        RedrawListRow(rowOld);
    }
    if (view->sel >= view->top &&
        view->sel < (unsigned char)(view->top + LIST_ROWS))
        rowNew = (unsigned char)(LIST_TOP_SCREEN_ROW + view->sel - view->top);
    if (rowNew != rowOld && rowNew != 0xFF)
        RedrawListRow(rowNew);
}

/* ------------------------------------------------------------------------- */
/* Local/remote file actions                                                  */
/* ------------------------------------------------------------------------- */

static unsigned char PaneSelectedEntry(unsigned char paneIdx,
                                       unsigned char *idxOut,
                                       unsigned char *isDirOut,
                                       const char **nameOut)
{
    unsigned char count = PaneCount(paneIdx);
    unsigned char canUp = PaneCanGoUp(paneIdx);
    unsigned char displaySel = panes[paneIdx].sel;
    unsigned char idx;

    if (displaySel >= count)
        return 0;
    if (canUp && displaySel == 0)
        return 0;
    idx = (unsigned char)(displaySel - canUp);
    if (paneIdx == 0)
    {
        if (idx >= ucLocalCount)
            return 0;
        *isDirOut = localEntries[idx].isDir;
        *nameOut = localEntries[idx].name;
    }
    else
    {
        if (idx >= ucRemoteCount)
            return 0;
        *isDirOut = (remoteEntries[idx].type == 2) ? 1 : 0;
        *nameOut = remoteEntries[idx].name;
    }
    *idxOut = idx;
    return 1;
}

static unsigned char StrEqual(const char *a, const char *b)
{
    while (*a != 0 && *a == *b)
    {
        ++a;
        ++b;
    }
    return (unsigned char)(*a == *b);
}

static unsigned char LocalNameEqualCI(const char *a, const char *b)
{
    unsigned char ca;
    unsigned char cb;

    while (*a != 0 && *b != 0)
    {
        ca = (unsigned char)*a++;
        cb = (unsigned char)*b++;
        if (ca >= 'a' && ca <= 'z')
            ca = (unsigned char)(ca - 32);
        if (cb >= 'a' && cb <= 'z')
            cb = (unsigned char)(cb - 32);
        if (ca != cb)
            return 0;
    }
    return (unsigned char)(*a == 0 && *b == 0);
}

static unsigned char PaneNameExists(unsigned char paneIdx, const char *name,
                                    unsigned char excludeIdx)
{
    unsigned char count = (paneIdx == 0) ? ucLocalCount : ucRemoteCount;
    unsigned char i;

    for (i = 0; i < count; ++i)
    {
        if (i == excludeIdx)
            continue;
        if (paneIdx == 0)
        {
            if (LocalNameEqualCI(localEntries[i].name, name))
                return 1;
        }
        else if (StrEqual(remoteEntries[i].name, name))
            return 1;
    }
    return 0;
}

static unsigned char RemoteChildPathFits(const char *base, const char *name)
{
    unsigned short len = StrLenC(base);
    unsigned short nameLen;

    if (len > REMOTE_PATH_MAX)
        return 0;
    if (len > 0 && base[len - 1] != '/')
    {
        if (len >= REMOTE_PATH_MAX)
            return 0;
        ++len;
    }
    nameLen = StrLenC(name);
    return (unsigned char)(nameLen <= (unsigned short)(REMOTE_PATH_MAX - len));
}

static unsigned char BuildRemoteChildPath(char *dst, const char *base,
                                          const char *name)
{
    unsigned short pos = 0;
    unsigned short i = 0;

    while (base[pos] != 0)
    {
        if (pos >= REMOTE_PATH_MAX)
            return 0;
        dst[pos] = base[pos];
        ++pos;
    }
    if (pos > 0 && dst[pos - 1] != '/')
    {
        if (pos >= REMOTE_PATH_MAX)
            return 0;
        dst[pos++] = '/';
    }
    while (name[i] != 0)
    {
        if (pos >= REMOTE_PATH_MAX)
            return 0;
        dst[pos++] = name[i++];
    }
    dst[pos] = 0;
    return 1;
}

static unsigned char DeletePaneEntry(unsigned char paneIdx,
                                     unsigned char idx,
                                     unsigned char isDir)
{
    unsigned char err;

    if (paneIdx == 0)
    {
        if (isDir)
            err = (unsigned char)RemoveDir(localEntries[idx].name);
        else
            err = (unsigned char)Remove(localEntries[idx].name);
        return err;
    }
    if (!ucConnected || ucSshConn == 0)
        return SFTP_ERR_CONN_STATE;
    if (!BuildRemoteChildPath((char *)ucTransferBuffer,
                              (const char *)ucRemotePath,
                              remoteEntries[idx].name))
        return SFTP_ERR_INV_PARAM;
    if (isDir)
        err = SftpRmdir(ucSshConn, ucTransferBuffer);
    else
        err = SftpRemove(ucSshConn, ucTransferBuffer);
    return err;
}

static unsigned char RenamePaneEntry(unsigned char paneIdx,
                                     unsigned char idx,
                                     const char *newName)
{
    unsigned char err;
    Z80_registers regs;
    char savedDir[REMOTE_PATH_MAX + 1];

    if (paneIdx == 0)
    {
        regs.UWords.DE = (unsigned int)localEntries[idx].name;
        regs.UWords.HL = (unsigned int)newName;
        DosCall(0x4E, &regs, REGS_MAIN, REGS_AF);
        err = regs.Bytes.A;
        return err;
    }
    if (!ucConnected || ucSshConn == 0)
        return SFTP_ERR_CONN_STATE;
    CopyStr(savedDir, (char *)ucRemotePath, REMOTE_PATH_MAX);
    if (!BuildRemoteChildPath((char *)ucTransferBuffer,
                              savedDir,
                              remoteEntries[idx].name) ||
        !BuildRemoteChildPath((char *)ucRemotePath,
                              savedDir,
                              newName))
    {
        CopyStr((char *)ucRemotePath, savedDir, REMOTE_PATH_MAX);
        return SFTP_ERR_INV_PARAM;
    }
    err = SftpRename(ucSshConn, ucTransferBuffer, ucRemotePath);
    CopyStr((char *)ucRemotePath, savedDir, REMOTE_PATH_MAX);
    return err;
}

static const char *ActionErrorText(unsigned char paneIdx, unsigned char error)
{
    if (paneIdx == 0)
    {
        if (error == DOS_ERR_NOFIL)
            return "File not found";
        return "Operation failed";
    }
    return SftpErrorText(error);
}

static unsigned char RefreshPaneAfterAction(unsigned char paneIdx)
{
    unsigned char err;

    if (paneIdx == 0)
    {
        err = LoadLocalDir();
        if (err != 0)
            return err;
        PaneRecalc(0);
    }
    else
    {
        if (!ucConnected || ucSshConn == 0)
            return SFTP_ERR_CONN_STATE;
        err = LoadRemoteDir(ucSshConn);
        if (err != 0)
            return err;
        PaneRecalc(1);
    }
    RedrawTitleRow();
    RedrawListAll();
    RedrawFooterRow();
    return 0;
}

/* ------------------------------------------------------------------------- */
/* File transfer                                                              */
/* ------------------------------------------------------------------------- */

static unsigned char LocalFileSize(int handle, unsigned long *size)
{
    Z80_registers regs;

    regs.UWords.HL = 0;
    regs.UWords.DE = 0;
    regs.Bytes.A = 2; /* SEEK_END */
    regs.Bytes.B = (unsigned char)(handle & 0xff);
    DosCall(0x4A, &regs, REGS_ALL, REGS_ALL);
    if (regs.Bytes.A != 0)
        return 0;
    *size = ((unsigned long)regs.UWords.HL & 0xffffUL) |
            (((unsigned long)regs.UWords.DE << 16) & 0xffff0000UL);
    return 1;
}

static unsigned int LocalRead(int handle, unsigned char *buffer,
                              unsigned int len)
{
    Z80_registers regs;

    regs.UWords.DE = (unsigned int)buffer;
    regs.UWords.HL = len;
    regs.Bytes.B = (unsigned char)(handle & 0xff);
    DosCall(0x48, &regs, REGS_MAIN, REGS_MAIN);
    if (regs.Bytes.A == 0)
        return regs.UWords.HL;
    return 0;
}

static unsigned int SftpTransferChunk(void)
{
    unsigned int chunk = uiSftpMaxData;

    if (chunk == 0 || chunk > (unsigned int)sizeof(ucTransferBuffer))
        chunk = (unsigned int)sizeof(ucTransferBuffer);
    return chunk;
}

#define TRANSFER_BAR_CELLS 30

typedef struct {
    char bar[TRANSFER_BAR_CELLS + 8];
    unsigned long step;       /* total >> 7 (128 logical progress blocks) */
    unsigned long next;       /* next byte threshold */
    unsigned char blocks;     /* 0..128 */
    unsigned char lastPercent;
    Sc0RowBuffer baseRow;
} TransferProgress;

static void ProgressBuildBar(TransferProgress *p)
{
    unsigned int percent;
    unsigned int filled;
    unsigned char t;
    unsigned char i;

    percent = ((unsigned int)p->blocks * 100U) >> 7;
    filled = ((unsigned int)p->blocks * TRANSFER_BAR_CELLS) >> 7;
    p->bar[0] = '[';
    for (i = 0; i < TRANSFER_BAR_CELLS; ++i)
        p->bar[1 + i] = (i < filled) ? (char)0xDB : ' ';
    p->bar[1 + TRANSFER_BAR_CELLS] = ']';
    p->bar[2 + TRANSFER_BAR_CELLS] = ' ';
    if (percent >= 100U)
    {
        p->bar[3 + TRANSFER_BAR_CELLS] = '1';
        p->bar[4 + TRANSFER_BAR_CELLS] = '0';
        p->bar[5 + TRANSFER_BAR_CELLS] = '0';
    }
    else
    {
        p->bar[3 + TRANSFER_BAR_CELLS] = ' ';
        p->bar[4 + TRANSFER_BAR_CELLS] = ' ';
        t = 0;
        while (percent >= 10U)
        {
            percent -= 10U;
            ++t;
        }
        if (t != 0)
            p->bar[4 + TRANSFER_BAR_CELLS] = (char)('0' + t);
        p->bar[5 + TRANSFER_BAR_CELLS] = (char)('0' + percent);
    }
    p->bar[6 + TRANSFER_BAR_CELLS] = '%';
    p->bar[7 + TRANSFER_BAR_CELLS] = 0;
}

static void ProgressInit(TransferProgress *p)
{
    memset(p, 0, 48);
    ProgressBuildBar(p);
}

static void ProgressSetTotal(TransferProgress *p, unsigned long total)
{
    p->step = total >> 7;
    p->next = p->step;
}

static void ProgressDraw(TransferProgress *p)
{
    ProgressBuildBar(p);
    memcpy(&sc0Row, &p->baseRow, sizeof(Sc0RowBuffer));
    PopupDrawView(&sc0Row, (unsigned char)(POPUP_TOP + 4),
                  POPUP_TOP, &popupView);
    Sc0WriteRow(&sc0Row);
}

static void ProgressAdvance(TransferProgress *p, unsigned long value)
{
    unsigned char percent;

    if (p->step == 0)
        return;
    while (p->blocks < 128 && value >= p->next)
    {
        ++p->blocks;
        if (p->blocks < 128)
            p->next += p->step;
    }
    percent = (unsigned char)(((unsigned int)p->blocks * 100U) >> 7);
    if (percent != p->lastPercent)
    {
        p->lastPercent = percent;
        ProgressDraw(p);
    }
}

static unsigned char LocalNameChar(unsigned char c)
{
    if (c >= 'a' && c <= 'z')
        c = (unsigned char)(c - 32);
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
        return c;
    return '_';
}

static void RemoteNameToLocal(const char *remote, char *local)
{
    unsigned char len = (unsigned char)StrLenC(remote);
    unsigned char i;
    unsigned char dot = 0xFF;
    unsigned char n = 0;
    unsigned char en = 0;

    for (i = 0; i < len; ++i)
    {
        if (remote[i] == '.' && i > 0 && (unsigned char)(i + 1) < len)
            dot = i;
    }
    if (dot == 0xFF)
        dot = len;
    for (i = 0; i < dot && n < 8; ++i)
        local[n++] = (char)LocalNameChar((unsigned char)remote[i]);
    if (n == 0)
    {
        local[0] = 'F';
        local[1] = 'I';
        local[2] = 'L';
        local[3] = 'E';
        n = 4;
    }
    if (dot < len)
    {
        local[n++] = '.';
        for (i = (unsigned char)(dot + 1); i < len && en < 3; ++i)
        {
            local[n++] = (char)LocalNameChar((unsigned char)remote[i]);
            ++en;
        }
        if (en == 0)
            --n;
    }
    local[n] = 0;
}

static unsigned char MakeUniqueLocalName(char *name)
{
    char trial[16];
    unsigned char len = 0;
    unsigned char dotIdx;
    unsigned char baseLen;
    unsigned char i;
    unsigned char j;
    unsigned char n;

    if (!PaneNameExists(0, name, 0xFF))
        return 1;
    while (name[len] != 0)
        ++len;
    dotIdx = len;
    for (i = 0; i < len; ++i)
    {
        if (name[i] == '.')
            dotIdx = i;
    }
    baseLen = dotIdx;
    if (baseLen > 6)
        baseLen = 6;
    for (i = 0; i < baseLen; ++i)
        trial[i] = name[i];
    trial[baseLen] = '~';
    trial[baseLen + 1] = '1';
    i = (unsigned char)(baseLen + 2);
    for (j = dotIdx; j < len; ++j)
        trial[i++] = name[j];
    trial[i] = 0;
    for (n = '1'; n <= '9'; ++n)
    {
        if (!PaneNameExists(0, trial, 0xFF))
        {
            CopyStr(name, trial, 16);
            return 1;
        }
        trial[baseLen + 1] = (char)(n + 1);
    }
    return 0;
}

static const char *TransferUpload(unsigned char idx, TransferProgress *prog)
{
    int localHandle;
    unsigned char remoteHandle = 0;
    unsigned long size;
    unsigned long sent = 0;
    unsigned int chunk;
    unsigned int readLen;
    unsigned int got;
    unsigned int offset;
    unsigned int written;
    unsigned int retries;
    unsigned char result;
    const char *errText = 0;

    if (!ucConnected || ucSshConn == 0)
        return "Not connected";
    if (!RemoteChildPathFits((const char *)ucRemotePath,
                             localEntries[idx].name))
        return "Path too long";

    localHandle = Open(localEntries[idx].name, O_RDONLY);
    if (localHandle == -1)
        return "Cannot open local file";
    if (!LocalFileSize(localHandle, &size))
    {
        Close(localHandle);
        return "Cannot read local file";
    }
    ProgressSetTotal(prog, size);
    Close(localHandle);
    localHandle = Open(localEntries[idx].name, O_RDONLY);
    if (localHandle == -1)
        return "Cannot reopen local file";

    memset(ucTransferBuffer, 0, 10);
    ucTransferBuffer[0] = (unsigned char)(size & 0xff);
    ucTransferBuffer[1] = (unsigned char)((size >> 8) & 0xff);
    ucTransferBuffer[2] = (unsigned char)((size >> 16) & 0xff);
    ucTransferBuffer[3] = (unsigned char)((size >> 24) & 0xff);
    BuildRemoteChildPath((char *)(ucTransferBuffer + 10),
                         (const char *)ucRemotePath,
                         localEntries[idx].name);

    result = SftpOpenFile(ucSshConn, 0, ucTransferBuffer, &remoteHandle);
    if (result != SFTP_ERR_OK)
    {
        Close(localHandle);
        return SftpErrorText(result);
    }

    chunk = SftpTransferChunk();
    while (sent < size)
    {
        readLen = chunk;
        if ((unsigned long)readLen > (size - sent))
            readLen = (unsigned int)(size - sent);
        got = LocalRead(localHandle, ucTransferBuffer, readLen);
        if (got == 0 || got > readLen)
        {
            errText = "Local file read failed";
            break;
        }
        offset = 0;
        while (offset < got)
        {
            retries = 0;
            written = 0;
            for (;;)
            {
                result = SftpWriteFile(ucSshConn, remoteHandle,
                                       ucTransferBuffer + offset,
                                       (unsigned int)(got - offset), &written);
                if (result == SFTP_ERR_NO_DATA ||
                    result == SFTP_ERR_BUFFER)
                {
                    if (retries >= 1000)
                    {
                        errText = SftpErrorText(result);
                        break;
                    }
                    ++retries;
                    SftpWait();
                    continue;
                }
                if (result != SFTP_ERR_OK)
                {
                    errText = SftpErrorText(result);
                    break;
                }
                if (written == 0)
                {
                    if (retries >= 1000)
                    {
                        errText = SftpErrorText(SFTP_ERR_NO_DATA);
                        break;
                    }
                    ++retries;
                    SftpWait();
                    continue;
                }
                break;
            }
            if (errText != 0)
                break;
            if (written > (unsigned int)(got - offset))
                written = (unsigned int)(got - offset);
            offset += written;
            sent += written;
            ProgressAdvance(prog, sent);
        }
        if (errText != 0)
            break;
    }

    Close(localHandle);
    if (errText == 0 && sent != size)
        errText = "Local file changed";
    if (errText == 0)
    {
        result = SftpCloseFile(ucSshConn, remoteHandle);
        if (result != SFTP_ERR_OK)
            errText = SftpErrorText(result);
    }
    else
    {
        (void)SftpCloseFile(ucSshConn, remoteHandle);
    }
    return errText;
}

static const char *TransferDownload(unsigned char idx, TransferProgress *prog)
{
    int localHandle;
    unsigned char remoteHandle = 0;
    char localName[16];
    unsigned long size;
    unsigned long received = 0;
    unsigned int chunk;
    unsigned int got;
    unsigned int retries;
    unsigned char result;
    const char *errText = 0;

    if (!ucConnected || ucSshConn == 0)
        return "Not connected";
    if (!RemoteChildPathFits((const char *)ucRemotePath,
                             remoteEntries[idx].name))
        return "Path too long";

    memset(ucTransferBuffer, 0, 10);
    BuildRemoteChildPath((char *)(ucTransferBuffer + 10),
                         (const char *)ucRemotePath,
                         remoteEntries[idx].name);

    result = SftpOpenFile(ucSshConn, 1, ucTransferBuffer, &remoteHandle);
    if (result != SFTP_ERR_OK)
        return SftpErrorText(result);

    if (ucTransferBuffer[4] != 0 || ucTransferBuffer[5] != 0 ||
        ucTransferBuffer[6] != 0 || ucTransferBuffer[7] != 0)
    {
        (void)SftpCloseFile(ucSshConn, remoteHandle);
        return "Remote file too large";
    }
    size = ((unsigned long)ucTransferBuffer[0]) |
           (((unsigned long)ucTransferBuffer[1]) << 8) |
           (((unsigned long)ucTransferBuffer[2]) << 16) |
           (((unsigned long)ucTransferBuffer[3]) << 24);
    ProgressSetTotal(prog, size);

    RemoteNameToLocal(remoteEntries[idx].name, localName);
    if (!MakeUniqueLocalName(localName))
    {
        (void)SftpCloseFile(ucSshConn, remoteHandle);
        return "Local name exists";
    }
    localHandle = Create(localName);
    if (localHandle == -1)
    {
        (void)SftpCloseFile(ucSshConn, remoteHandle);
        return "Cannot create local file";
    }

    chunk = SftpTransferChunk();
    while (errText == 0)
    {
        retries = 0;
        got = 0;
        for (;;)
        {
            result = SftpReadFile(ucSshConn, remoteHandle, ucTransferBuffer,
                                  chunk, &got);
            if (result == SFTP_ERR_NO_DATA)
            {
                if (retries >= 1000)
                {
                    errText = SftpErrorText(result);
                    break;
                }
                ++retries;
                SftpWait();
                continue;
            }
            if (result != SFTP_ERR_OK)
            {
                errText = SftpErrorText(result);
                break;
            }
            break;
        }
        if (errText != 0)
            break;
        if (got == 0)
            break;
        if (got > chunk)
            got = chunk;
        if (Write(localHandle, ucTransferBuffer, got) != (int)got)
        {
            errText = "Local file write failed";
            break;
        }
        received += got;
        ProgressAdvance(prog, received);
    }

    Close(localHandle);
    if (errText == 0 && received != size)
        errText = "Incomplete transfer";
    result = SftpCloseFile(ucSshConn, remoteHandle);
    if (errText == 0 && result != SFTP_ERR_OK)
        errText = SftpErrorText(result);
    return errText;
}

static unsigned char RenameCharAllowed(unsigned char paneIdx,
                                       unsigned char ch)
{
    if (ch == '/' || ch == '\\')
        return 0;
    if (paneIdx == 0 &&
        (ch == ':' || ch == '*' || ch == '?'))
        return 0;
    return 1;
}

static const char *RenameValidate(unsigned char paneIdx, unsigned char idx,
                                  const char *name)
{
    unsigned short i = 0;

    if (name[0] == 0)
        return "Name cannot be empty";
    if (name[0] == '.' &&
        (name[1] == 0 || (name[1] == '.' && name[2] == 0)))
        return "Invalid file name";
    while (name[i] != 0)
    {
        if (!RenameCharAllowed(paneIdx, (unsigned char)name[i]))
            return "Invalid file name";
        ++i;
    }
    if (PaneNameExists(paneIdx, name, idx))
        return "Name already exists";
    if (paneIdx == 1 &&
        !RemoteChildPathFits((const char *)ucRemotePath, name))
        return "Path too long";
    return 0;
}

static void RenameCopyName(const char *name, unsigned short maxLen)
{
    unsigned short i = 0;

    while (name[i] != 0 && i < maxLen)
    {
        renameData[i] = name[i];
        ++i;
    }
    renameData[i] = 0;
}

/* ------------------------------------------------------------------------- */
/* Popup dialogs                                                              */
/* ------------------------------------------------------------------------- */

static void RedrawPopupRow(unsigned char row)
{
    RedrawBaseRow(row);
    PopupDrawView(&sc0Row, row, POPUP_TOP, &popupView);
    Sc0WriteRow(&sc0Row);
}

static void RedrawPopupAll(void)
{
    unsigned char row;

    for (row = POPUP_TOP;
         row < (unsigned char)(POPUP_TOP + POPUP_REGION_HEIGHT); ++row)
        RedrawPopupRow(row);
}

static void ClosePopupAndRedraw(void)
{
    unsigned char row;

    ucPopupMode = POPUP_MODE_NONE;
    for (row = POPUP_TOP;
         row < (unsigned char)(POPUP_TOP + POPUP_REGION_HEIGHT); ++row)
    {
        RedrawBaseRow(row);
        Sc0WriteRow(&sc0Row);
    }
}

static void ShowMessagePopup(unsigned char mode, unsigned char x,
                             unsigned char w, const char *title,
                             const char *message)
{
    PopupViewInit(&popupView, x, w, POPUP_HEIGHT, title);
    PopupAddLine(&popupView, 2, 0, 1, message);
    PopupAddButton(&popupView, "[ OK ]");
    popupView.buttonRow = 4;
    popupView.buttonSelected = 0;
    ucPopupMode = mode;
    RedrawPopupAll();
}

static void WaitForCloseKey(void)
{
    unsigned char key;

    for (;;)
    {
        key = Inkey();
        if (key == KEY_ENTER || key == KEY_SPACE || key == KEY_ESC)
        {
            ClosePopupAndRedraw();
            return;
        }
    }
}

static void InfoDialog(const char *title, const char *message)
{
    ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X, POPUP_MESSAGE_W,
                     title, message);
    WaitForCloseKey();
}

static void ConnectViewSyncFocus(void);

static void SetupConnectFormView(void)
{
    PopupViewInit(&popupView, POPUP_CONNECT_X, POPUP_CONNECT_W,
                  POPUP_FORM_HEIGHT, " Connect ");
    PopupAddField(&popupView, "Server:   ", &connectFields[0]);
    PopupAddField(&popupView, "Port:     ", &connectFields[1]);
    PopupAddField(&popupView, "Username: ", &connectFields[2]);
    PopupAddField(&popupView, "Password: ", &connectFields[3]);
    PopupAddButton(&popupView, "[ Connect PWD ]");
    PopupAddButton(&popupView, "[ Connect KEY ]");
    PopupAddButton(&popupView, "[ Cancel ]");
    popupView.buttonRow = 6;
    popupView.buttonGap = 2;
    ConnectViewSyncFocus();
}

static void ConnectShowConnecting(char *connectTarget, char *maskedPassBuf)
{
    unsigned short len = 0;
    unsigned short passLen = 0;
    unsigned char i;

    while (connectData.server[len] != 0 && len < CONNECT_SERVER_MAX)
    {
        connectTarget[len] = connectData.server[len];
        ++len;
    }
    connectTarget[len++] = ':';
    for (i = 0; connectData.port[i] != 0 &&
                len < (unsigned short)(CONNECT_TARGET_MAX - 1); ++i)
        connectTarget[len++] = connectData.port[i];
    connectTarget[len] = 0;

    while (connectData.pass[passLen] != 0)
        ++passLen;
    if (passLen > (unsigned short)(POPUP_CONNECT_W - 4))
        passLen = (unsigned short)(POPUP_CONNECT_W - 4);
    for (i = 0; i < (unsigned char)passLen; ++i)
        maskedPassBuf[i] = '*';
    maskedPassBuf[passLen] = 0;

    PopupViewInit(&popupView, POPUP_CONNECT_X, POPUP_CONNECT_W,
                  5, " Connecting ");
    PopupAddLine(&popupView, 1, 3, 0, connectTarget);
    PopupAddLine(&popupView, 2, 3, 0, connectData.user);
    PopupAddLine(&popupView, 3, 3, 0, ucConnectUseKey ?
                 "Using Pre-Loaded User Key" : maskedPassBuf);
    popupView.buttonRow = 0;
    popupView.buttonSelected = 0xFF;
}

static void ConnectShowHostKey(unsigned char choice,
                               const char *connectTarget,
                               char *hostKeyServer)
{
    CopyStr(hostKeyServer, "Server: ", CONNECT_HOSTKEY_SERVER_MAX);
    AppendStr(hostKeyServer, connectTarget, CONNECT_HOSTKEY_SERVER_MAX);

    PopupViewInit(&popupView, POPUP_CONNECT_X, POPUP_CONNECT_W,
                  POPUP_HEIGHT, " Unknown Host Key ");
    PopupAddLine(&popupView, 1, 2, 0, hostKeyServer);
    PopupAddLine(&popupView, 2, 0, 1, "SHA-256 fingerprint:");
    PopupAddLine(&popupView, 3, 0, 1, ucTransferBuffer[0] ?
                 (char *)ucTransferBuffer : "(no fingerprint)");
    PopupAddLine(&popupView, 4, 0, 1, "Accept this host key?");
    PopupAddButton(&popupView, "[ Reject ]");
    PopupAddButton(&popupView, "[ Accept ]");
    popupView.buttonRow = 5;
    popupView.buttonGap = 4;
    popupView.buttonSelected = choice;
    ucPopupMode = POPUP_MODE_HOSTKEY;
}

static void ConnectViewSyncFocus(void)
{
    if (ucConnectFocus < CONNECT_FIELD_COUNT)
    {
        popupView.focusField = ucConnectFocus;
        popupView.buttonSelected = 0xFF;
    }
    else
    {
        popupView.focusField = 0xFF;
        popupView.buttonSelected = ucConnectAction;
    }
}

static unsigned char ConnectControlRow(unsigned char focus)
{
    if (focus < CONNECT_FIELD_COUNT)
        return (unsigned char)(POPUP_TOP + 1 + focus);
    return (unsigned char)(POPUP_TOP + 6);
}

static void ConnectSetFocus(unsigned char newFocus)
{
    unsigned char oldRow;
    unsigned char newRow;

    if (ucConnectFocus == newFocus)
        return;
    oldRow = ConnectControlRow(ucConnectFocus);
    ucConnectFocus = newFocus;
    ConnectViewSyncFocus();
    newRow = ConnectControlRow(ucConnectFocus);
    RedrawPopupRow(oldRow);
    if (newRow != oldRow)
        RedrawPopupRow(newRow);
}

static void InitConnectData(void)
{
    connectData.server[0] = 0;
    connectData.port[0] = '2';
    connectData.port[1] = '2';
    connectData.port[2] = 0;
    connectData.user[0] = 0;
    connectData.pass[0] = 0;
    PopupFieldInit(&connectFields[0], connectData.server,
                   CONNECT_SERVER_MAX, 0);
    PopupFieldInit(&connectFields[1], connectData.port,
                   CONNECT_PORT_MAX, POPUP_FIELD_NUMERIC);
    PopupFieldInit(&connectFields[2], connectData.user,
                   CONNECT_USER_MAX, 0);
    PopupFieldInit(&connectFields[3], connectData.pass,
                   CONNECT_PASS_MAX, POPUP_FIELD_MASKED);
    ucConnectFocus = 0;
    ucConnectAction = CONNECT_ACTION_PWD;
    ucConnectUseKey = 0;
}

static unsigned char ConnectFieldsValid(unsigned char requirePassword)
{
    if (connectData.server[0] == 0)
        return 0;
    if (connectData.port[0] == 0)
        return 0;
    if (connectData.user[0] == 0)
        return 0;
    if (requirePassword && connectData.pass[0] == 0)
        return 0;
    return 1;
}

static const char *ConnectErrorText(unsigned char error)
{
    if (error == SFTP_LOCAL_END)
        return SftpInitErrorText(ucUnapiInitError);
    return SftpErrorText(error);
}

static unsigned char ConnectPerform(void)
{
    unsigned char ip[4];
    unsigned char result;
    unsigned char conn;

    if (!ucUnapiReady)
        return SFTP_LOCAL_END;

    CopyStr((char *)ucTransferBuffer, connectData.server, 128);
    result = SftpResolveHost(ucTransferBuffer, ip);
    if (result != SFTP_ERR_OK)
        return result;

    result = SftpOpenConnection(ip, connectData.port, connectData.user,
                                connectData.pass, ucConnectUseKey,
                                ucTransferBuffer, &conn,
                                (char *)ucTransferBuffer);
    if (result == SFTP_ERR_OK)
    {
        ucSshConn = conn;
    }
    else if (result == SFTP_ERR_UNKNOWN_HOST)
    {
        ucPendingConn = conn;
    }
    return result;
}

static void ConnectFinishSuccess(void)
{
    unsigned char result;

    ucConnected = 1;
    ucRemoteDepth = 0;
    ucRemoteCount = 0;
    ucRemotePath[0] = '.';
    ucRemotePath[1] = 0;
    panes[1].sel = 0;
    panes[1].top = 0;
    panes[1].hscroll = 0;

    result = SFTP_ERR_OK;
    RedrawStatusRow();
    if (ucSshConn != 0)
    {
        result = LoadRemoteDir(ucSshConn);
        if (result != SFTP_ERR_OK)
            ucRemoteCount = 0;
    }
    PaneRecalc(1);
    RedrawTitleRow();
    RedrawListAll();
    RedrawFooterRow();

    if (result != SFTP_ERR_OK)
        InfoDialog(" Remote ", SftpErrorText(result));
}

static void ConnectDialog(void)
{
    unsigned char key;
    unsigned char newFocus;
    unsigned char field;
    unsigned char changed;
    unsigned char result;
    char connectTarget[CONNECT_TARGET_MAX];
    char hostKeyServer[CONNECT_HOSTKEY_SERVER_MAX];
    char maskedPassBuf[CONNECT_MASKED_PASS_MAX];

    InitConnectData();
    SetupConnectFormView();
    ucPopupMode = POPUP_MODE_FORM;
    RedrawPopupAll();

    for (;;)
    {
        key = Inkey();
        if (key == 0)
            continue;

        if (ucPopupMode == POPUP_MODE_MESSAGE)
        {
            if (key == KEY_ENTER || key == KEY_SPACE || key == KEY_ESC)
            {
                SetupConnectFormView();
                ucPopupMode = POPUP_MODE_FORM;
                RedrawPopupAll();
            }
            continue;
        }

        if (ucPopupMode == POPUP_MODE_HOSTKEY)
        {
            if (key == KEY_LEFT || key == KEY_UP)
            {
                if (ucHostKeyChoice != 0)
                {
                    ucHostKeyChoice = 0;
                    popupView.buttonSelected = 0;
                    RedrawPopupRow((unsigned char)(POPUP_TOP + 5));
                }
            }
            else if (key == KEY_RIGHT || key == KEY_DOWN)
            {
                if (ucHostKeyChoice != 1)
                {
                    ucHostKeyChoice = 1;
                    popupView.buttonSelected = 1;
                    RedrawPopupRow((unsigned char)(POPUP_TOP + 5));
                }
            }
            else if (key == KEY_ENTER || key == KEY_SPACE)
            {
                if (ucHostKeyChoice == 0)
                {
                    if (ucUnapiReady && ucPendingConn != 0)
                        SftpCloseConnection(ucPendingConn);
                    ucPendingConn = 0;
                    SetupConnectFormView();
                    ucPopupMode = POPUP_MODE_FORM;
                    RedrawPopupAll();
                }
                else
                {
                    result = SftpAcceptKnownHost(ucPendingConn);
                    if (result == SFTP_ERR_OK)
                    {
                        ucSshConn = ucPendingConn;
                        ucPendingConn = 0;
                        ClosePopupAndRedraw();
                        ConnectFinishSuccess();
                        return;
                    }
                    if (ucUnapiReady && ucPendingConn != 0)
                        SftpCloseConnection(ucPendingConn);
                    ucPendingConn = 0;
                    ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X,
                                     POPUP_MESSAGE_W, " Connect ",
                                     SftpErrorText(result));
                }
            }
            else if (key == KEY_ESC)
            {
                if (ucUnapiReady && ucPendingConn != 0)
                    SftpCloseConnection(ucPendingConn);
                ucPendingConn = 0;
                SetupConnectFormView();
                ucPopupMode = POPUP_MODE_FORM;
                RedrawPopupAll();
            }
            continue;
        }

        /* Connect form */
        if (key == KEY_ESC)
        {
            ClosePopupAndRedraw();
            return;
        }

        if (key == KEY_TAB || key == KEY_DOWN)
        {
            newFocus = (ucConnectFocus < 4) ?
                    (unsigned char)(ucConnectFocus + 1) : 0;
            ConnectSetFocus(newFocus);
            continue;
        }

        if (key == KEY_UP)
        {
            newFocus = (ucConnectFocus > 0) ?
                    (unsigned char)(ucConnectFocus - 1) : 4;
            ConnectSetFocus(newFocus);
            continue;
        }

        if (ucConnectFocus == 4)
        {
            if (key == KEY_LEFT)
            {
                if (ucConnectAction > CONNECT_ACTION_PWD)
                {
                    --ucConnectAction;
                    popupView.buttonSelected = ucConnectAction;
                    RedrawPopupRow((unsigned char)(POPUP_TOP + 6));
                }
                continue;
            }
            if (key == KEY_RIGHT)
            {
                if (ucConnectAction < CONNECT_ACTION_CANCEL)
                {
                    ++ucConnectAction;
                    popupView.buttonSelected = ucConnectAction;
                    RedrawPopupRow((unsigned char)(POPUP_TOP + 6));
                }
                continue;
            }
            if (key == KEY_ENTER || key == KEY_SPACE)
            {
                if (ucConnectAction == CONNECT_ACTION_CANCEL)
                {
                    ClosePopupAndRedraw();
                    return;
                }
                if (ucConnectAction == CONNECT_ACTION_PWD)
                {
                    if (!ConnectFieldsValid(1))
                    {
                        ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X,
                                         POPUP_MESSAGE_W, " Connect ",
                                         "All fields are required");
                        continue;
                    }
                    ucConnectUseKey = 0;
                }
                else
                {
                    if (!ConnectFieldsValid(0))
                    {
                        ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X,
                                         POPUP_MESSAGE_W, " Connect ",
                                         "Server, Port and Username required");
                        continue;
                    }
                    ucConnectUseKey = 1;
                }
                ConnectShowConnecting(connectTarget, maskedPassBuf);
                RedrawPopupAll();
                result = ConnectPerform();
                if (result == SFTP_ERR_OK)
                {
                    ClosePopupAndRedraw();
                    ConnectFinishSuccess();
                    return;
                }
                if (result == SFTP_ERR_UNKNOWN_HOST)
                {
                    ucHostKeyChoice = 0;
                    ConnectShowHostKey(ucHostKeyChoice, connectTarget,
                                       hostKeyServer);
                    RedrawPopupAll();
                }
                else
                {
                    ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X,
                                     POPUP_MESSAGE_W, " Connect ",
                                     ConnectErrorText(result));
                }
                continue;
            }
            continue;
        }

        /* Text field editing */
        field = ucConnectFocus;
        if (key == KEY_ENTER)
        {
            ConnectSetFocus((unsigned char)(field + 1));
            continue;
        }
        changed = 0;
        if (key == KEY_LEFT)
            changed = PopupFieldLeft(&connectFields[field]);
        else if (key == KEY_RIGHT)
            changed = PopupFieldRight(&connectFields[field]);
        else if (key == KEY_BACKSPACE)
            changed = PopupFieldBackspace(&connectFields[field]);
        else if (key == KEY_DELETE)
        {
            changed = PopupFieldDelete(&connectFields[field]);
            if (!changed)
                changed = PopupFieldBackspace(&connectFields[field]);
        }
        else if (key >= 32 && key <= 126)
            changed = PopupFieldInsert(&connectFields[field], key);
        if (changed)
            RedrawPopupRow(ConnectControlRow(field));
    }
}

static unsigned char ConfirmExitDialog(void)
{
    unsigned char key;
    unsigned char choice = 0;

    PopupViewInit(&popupView, POPUP_CONFIRM_X, POPUP_CONFIRM_W,
                  POPUP_HEIGHT, " Exit ");
    PopupAddLine(&popupView, 2, 0, 1, "Disconnect session and exit?");
    PopupAddButton(&popupView, "[ No ]");
    PopupAddButton(&popupView, "[ Yes ]");
    popupView.buttonRow = 4;
    popupView.buttonGap = 8;
    popupView.buttonSelected = choice;
    ucPopupMode = POPUP_MODE_EXIT;
    RedrawPopupAll();

    for (;;)
    {
        key = Inkey();
        if (key == 0)
            continue;
        if (key == KEY_LEFT || key == KEY_UP)
        {
            if (choice != 0)
            {
                choice = 0;
                popupView.buttonSelected = 0;
                RedrawPopupRow((unsigned char)(POPUP_TOP + 4));
            }
        }
        else if (key == KEY_RIGHT || key == KEY_DOWN)
        {
            if (choice != 1)
            {
                choice = 1;
                popupView.buttonSelected = 1;
                RedrawPopupRow((unsigned char)(POPUP_TOP + 4));
            }
        }
        else if (key == KEY_ENTER || key == KEY_SPACE)
        {
            if (choice == 0)
            {
                ClosePopupAndRedraw();
                return 0;
            }
            if (ucUnapiReady && ucSshConn != 0)
                SftpCloseConnection(ucSshConn);
            ucSshConn = 0;
            ucConnected = 0;
            ClosePopupAndRedraw();
            return 1;
        }
        else if (key == KEY_ESC)
        {
            ClosePopupAndRedraw();
            return 0;
        }
    }
}

static void SetupRenameView(const char *displayName,
                            unsigned char focus, unsigned char action)
{
    PopupBuildTitle(popupTitleBuf, sizeof(popupTitleBuf),
                    " Rename: ", displayName, POPUP_CONNECT_W - 3);
    PopupViewInit(&popupView, POPUP_CONNECT_X, POPUP_CONNECT_W,
                  POPUP_RENAME_HEIGHT, popupTitleBuf);
    PopupAddField(&popupView, "Name:     ", &renameField);
    PopupAddButton(&popupView, "[ OK ]");
    PopupAddButton(&popupView, "[ Cancel ]");
    popupView.buttonRow = 3;
    popupView.buttonGap = 2;
    if (focus == 0)
    {
        popupView.focusField = 0;
        popupView.buttonSelected = 0xFF;
    }
    else
    {
        popupView.focusField = 0xFF;
        popupView.buttonSelected = action;
    }
}

static void DeleteDialog(void)
{
    unsigned char idx;
    unsigned char isDir;
    const char *rawName;
    const char *question;
    unsigned char key;
    unsigned char err;

    if (!PaneSelectedEntry(ucActivePane, &idx, &isDir, &rawName))
        return;

    SanitizeName(rawName, actionNameBuf,
                 (ucActivePane == 0) ? 15 : REMOTE_NAME_MAX);
    question = isDir ? "Delete this directory?" : "Delete this file?";
    PopupBuildTitle(popupTitleBuf, sizeof(popupTitleBuf),
                    " Delete: ", actionNameBuf, POPUP_CONFIRM_W - 3);
    PopupViewInit(&popupView, POPUP_CONFIRM_X, POPUP_CONFIRM_W,
                  POPUP_HEIGHT, popupTitleBuf);
    PopupAddLine(&popupView, 2, 0, 1, question);
    PopupAddButton(&popupView, "[ No ]");
    PopupAddButton(&popupView, "[ Yes ]");
    popupView.buttonRow = 4;
    popupView.buttonGap = 8;
    popupView.buttonSelected = 0;
    ucPopupChoice = 0;
    ucPopupMode = POPUP_MODE_CONFIRM;
    RedrawPopupAll();

    for (;;)
    {
        key = Inkey();
        if (key == 0)
            continue;

        if (ucPopupMode == POPUP_MODE_CONFIRM)
        {
            if (key == KEY_LEFT || key == KEY_UP)
            {
                if (ucPopupChoice != 0)
                {
                    ucPopupChoice = 0;
                    popupView.buttonSelected = 0;
                    RedrawPopupRow((unsigned char)(POPUP_TOP + 4));
                }
            }
            else if (key == KEY_RIGHT || key == KEY_DOWN)
            {
                if (ucPopupChoice != 1)
                {
                    ucPopupChoice = 1;
                    popupView.buttonSelected = 1;
                    RedrawPopupRow((unsigned char)(POPUP_TOP + 4));
                }
            }
            else if (key == KEY_ENTER || key == KEY_SPACE)
            {
                if (ucPopupChoice == 0)
                {
                    ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                                     POPUP_RESULT_W, " Delete ", "Cancelled");
                }
                else
                {
                    err = DeletePaneEntry(ucActivePane, idx, isDir);
                    if (err == 0)
                        err = RefreshPaneAfterAction(ucActivePane);
                    if (err == 0)
                        ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                                         POPUP_RESULT_W, " Delete ",
                                         "Deleted");
                    else
                        ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                                         POPUP_RESULT_W, " Delete ",
                                         ActionErrorText(ucActivePane, err));
                }
            }
            else if (key == KEY_ESC)
            {
                ucPopupChoice = 0;
                ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                                 POPUP_RESULT_W, " Delete ", "Cancelled");
            }
        }
        else if (ucPopupMode == POPUP_MODE_RESULT)
        {
            if (key == KEY_ENTER || key == KEY_SPACE || key == KEY_ESC)
            {
                ClosePopupAndRedraw();
                return;
            }
        }
    }
}

static void RenameDialog(void)
{
    unsigned char paneIdx = ucActivePane;
    unsigned char idx;
    unsigned char isDir;
    const char *rawName;
    const char *message;
    unsigned char maxLen;
    unsigned char key;
    unsigned char focus = 0;    /* 0 = name field, 1 = buttons */
    unsigned char action = 0;   /* 0 = OK, 1 = Cancel */
    unsigned char changed;
    unsigned char err;

    if (!PaneSelectedEntry(paneIdx, &idx, &isDir, &rawName))
        return;

    maxLen = (paneIdx == 0) ? 15 : REMOTE_NAME_MAX;
    SanitizeName(rawName, actionNameBuf, maxLen);
    RenameCopyName(rawName, maxLen);
    PopupFieldInit(&renameField, renameData, maxLen, 0);
    SetupRenameView(actionNameBuf, focus, action);
    ucPopupMode = POPUP_MODE_RENAME;
    RedrawPopupAll();

    for (;;)
    {
        key = Inkey();
        if (key == 0)
            continue;

        if (ucPopupMode == POPUP_MODE_MESSAGE)
        {
            if (key == KEY_ENTER || key == KEY_SPACE || key == KEY_ESC)
            {
                focus = 0;
                action = 0;
                SetupRenameView(actionNameBuf, focus, action);
                ucPopupMode = POPUP_MODE_RENAME;
                RedrawPopupAll();
            }
            continue;
        }

        if (ucPopupMode == POPUP_MODE_RESULT)
        {
            if (key == KEY_ENTER || key == KEY_SPACE || key == KEY_ESC)
            {
                ClosePopupAndRedraw();
                return;
            }
            continue;
        }

        if (key == KEY_ESC)
        {
            ClosePopupAndRedraw();
            return;
        }

        if (focus == 0)
        {
            if (key == KEY_TAB || key == KEY_DOWN || key == KEY_UP ||
                key == KEY_ENTER)
            {
                focus = 1;
                action = 0;
                SetupRenameView(actionNameBuf, focus, action);
                RedrawPopupRow((unsigned char)(POPUP_TOP + 1));
                RedrawPopupRow((unsigned char)(POPUP_TOP + 3));
                continue;
            }
            changed = 0;
            if (key == KEY_LEFT)
                changed = PopupFieldLeft(&renameField);
            else if (key == KEY_RIGHT)
                changed = PopupFieldRight(&renameField);
            else if (key == KEY_BACKSPACE)
                changed = PopupFieldBackspace(&renameField);
            else if (key == KEY_DELETE)
            {
                changed = PopupFieldDelete(&renameField);
                if (!changed)
                    changed = PopupFieldBackspace(&renameField);
            }
            else if (key >= 32 && key <= 126)
            {
                if (RenameCharAllowed(paneIdx, key))
                    changed = PopupFieldInsert(&renameField, key);
            }
            if (changed)
                RedrawPopupRow((unsigned char)(POPUP_TOP + 1));
            continue;
        }

        /* Buttons focused: Left/Right select, Enter/Space activate. */
        if (key == KEY_TAB || key == KEY_UP || key == KEY_DOWN)
        {
            focus = 0;
            SetupRenameView(actionNameBuf, focus, action);
            RedrawPopupRow((unsigned char)(POPUP_TOP + 1));
            RedrawPopupRow((unsigned char)(POPUP_TOP + 3));
            continue;
        }
        if (key == KEY_LEFT)
        {
            if (action != 0)
            {
                action = 0;
                popupView.buttonSelected = action;
                RedrawPopupRow((unsigned char)(POPUP_TOP + 3));
            }
            continue;
        }
        if (key == KEY_RIGHT)
        {
            if (action != 1)
            {
                action = 1;
                popupView.buttonSelected = action;
                RedrawPopupRow((unsigned char)(POPUP_TOP + 3));
            }
            continue;
        }
        if (key == KEY_ENTER || key == KEY_SPACE)
        {
            if (action == 1)
            {
                ClosePopupAndRedraw();
                return;
            }
            message = RenameValidate(paneIdx, idx, renameData);
            if (message != 0)
            {
                ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X,
                                 POPUP_MESSAGE_W, " Rename ", message);
                continue;
            }
            if (!StrEqual(renameData, rawName))
            {
                err = RenamePaneEntry(paneIdx, idx, renameData);
                if (err != 0)
                {
                    ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X,
                                     POPUP_MESSAGE_W, " Rename ",
                                     ActionErrorText(paneIdx, err));
                    continue;
                }
                err = RefreshPaneAfterAction(paneIdx);
                if (err != 0)
                {
                    ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                                     POPUP_RESULT_W, " Rename ",
                                     ActionErrorText(paneIdx, err));
                    continue;
                }
            }
            ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                             POPUP_RESULT_W, " Rename ", "Renamed");
        }
    }
}

static void TransferDialog(void)
{
    unsigned char paneIdx = ucActivePane;
    unsigned char idx;
    unsigned char isDir;
    const char *rawName;
    const char *errText;
    const char *verb;
    unsigned char maxLen;
    unsigned char result;
    TransferProgress prog;

    if (!ucConnected)
    {
        InfoDialog(" Transfer ", "Not connected");
        return;
    }
    if (!PaneSelectedEntry(paneIdx, &idx, &isDir, &rawName) || isDir)
    {
        InfoDialog(" Transfer ", "Select a file");
        return;
    }

    maxLen = (paneIdx == 0) ? 15 : REMOTE_NAME_MAX;
    SanitizeName(rawName, actionNameBuf, maxLen);
    verb = (paneIdx == 0) ? "Uploading..." : "Downloading...";
    ProgressInit(&prog);
    PopupViewInit(&popupView, POPUP_MESSAGE_X, POPUP_MESSAGE_W, 6,
                  " Transfer ");
    PopupAddLine(&popupView, 1, 0, 1, verb);
    PopupAddLine(&popupView, 2, 0, 1, actionNameBuf);
    PopupAddLine(&popupView, 4, 0, 1, prog.bar);
    popupView.buttonRow = 0;
    popupView.buttonSelected = 0xFF;
    ucPopupMode = POPUP_MODE_NONE;
    RedrawPopupAll();
    RedrawBaseRow((unsigned char)(POPUP_TOP + 4));
    memcpy(&prog.baseRow, &sc0Row, sizeof(Sc0RowBuffer));

    if (paneIdx == 0)
        errText = TransferUpload(idx, &prog);
    else
        errText = TransferDownload(idx, &prog);

    ClosePopupAndRedraw();
    if (errText != 0)
    {
        InfoDialog(" Transfer ", errText);
        return;
    }

    if (paneIdx == 0)
    {
        result = RefreshPaneAfterAction(1);
        if (result != 0)
            InfoDialog(" Transfer ", ActionErrorText(1, result));
    }
    else
    {
        result = RefreshPaneAfterAction(0);
        if (result != 0)
            InfoDialog(" Transfer ", ActionErrorText(0, result));
    }
}

/* ------------------------------------------------------------------------- */
/* Keys, function keys and main loop                                          */
/* ------------------------------------------------------------------------- */

static void AboutDialog(void)
{
    PopupViewInit(&popupView, POPUP_MESSAGE_X, POPUP_MESSAGE_W, 7,
                  " About ");
    PopupAddLine(&popupView, 1, 0, 1, "SFTP SSH UNAPI CLIENT v0.90");
    PopupAddLine(&popupView, 2, 0, 1, "2026 Oduvaldo Pavan Junior");
    PopupAddLine(&popupView, 3, 0, 1, "github.com/ducasp");
    PopupAddButton(&popupView, "[ OK ]");
    popupView.buttonRow = 5;
    popupView.buttonSelected = 0;
    ucPopupMode = POPUP_MODE_MESSAGE;
    RedrawPopupAll();
    WaitForCloseKey();
}

static void DisconnectSession(void)
{
    if (ucUnapiReady && ucSshConn != 0)
        SftpCloseConnection(ucSshConn);
    ucSshConn = 0;
    ucPendingConn = 0;
    ucConnected = 0;
    ucRemoteDepth = 0;
    ucRemoteCount = 0;
    ucRemotePath[0] = '.';
    ucRemotePath[1] = 0;
    panes[1].sel = 0;
    panes[1].top = 0;
    panes[1].hscroll = 0;
    PaneRecalc(1);
    RedrawStatusRow();
    RedrawTitleRow();
    RedrawListAll();
    RedrawFooterRow();
}

static void HandleKey(unsigned char key)
{
    unsigned char oldPane;
    unsigned char oldRow;
    unsigned char newRow;
    unsigned char oldSel;
    unsigned char oldTop;
    unsigned char result;

    switch (key)
    {
        case KEY_TAB:
            oldPane = ucActivePane;
            oldRow = (unsigned char)(LIST_TOP_SCREEN_ROW +
                     panes[oldPane].sel - panes[oldPane].top);
            ucActivePane ^= 1;
            newRow = (unsigned char)(LIST_TOP_SCREEN_ROW +
                     panes[ucActivePane].sel - panes[ucActivePane].top);
            RedrawTitleRow();
            RedrawListRow(oldRow);
            if (newRow != oldRow)
                RedrawListRow(newRow);
            RedrawFooterRow();
            break;

        case KEY_UP:
        case KEY_DOWN:
            oldSel = panes[ucActivePane].sel;
            oldTop = panes[ucActivePane].top;
            if (!PaneMove(ucActivePane,
                          (unsigned char)(key == KEY_DOWN ? 1 : 0)))
                break;
            if (panes[ucActivePane].top != oldTop)
                RedrawListAll();
            else
                RedrawSelectionChange(ucActivePane, oldSel);
            RedrawFooterRow();
            break;

        case KEY_LEFT:
        case KEY_RIGHT:
            if (!PaneScrollH(ucActivePane,
                             (unsigned char)(key == KEY_RIGHT ? 1 : 0)))
                break;
            RedrawListAll();
            RedrawFooterRow();
            break;

        case KEY_ENTER:
            result = 0;
            if (ucActivePane == 0)
                result = LocalEnterDir();
            else if (ucConnected)
                result = RemoteEnterDir(ucSshConn);
            if (result != 0)
            {
                if (ucActivePane == 0)
                    InfoDialog(" Local ", "Directory error");
                else
                    InfoDialog(" Remote ", SftpErrorText(result));
                RedrawTitleRow();
                RedrawListAll();
                RedrawFooterRow();
                break;
            }
            if (ucActivePane == 0)
            {
                RedrawTitleRow();
                RedrawListAll();
                RedrawFooterRow();
            }
            else if (ucConnected)
            {
                RedrawTitleRow();
                RedrawListAll();
                RedrawFooterRow();
            }
            break;

        case KEY_F1:
            if (ucConnected)
                DisconnectSession();
            else
                ConnectDialog();
            break;

        case KEY_F2:
            TransferDialog();
            break;

        case KEY_F3:
            if (ucActivePane == 1 && !ucConnected)
                InfoDialog(" Rename ", "Not connected");
            else
                RenameDialog();
            break;

        case KEY_F4:
            if (ucActivePane == 1 && !ucConnected)
                InfoDialog(" Delete ", "Not connected");
            else
                DeleteDialog();
            break;

        case KEY_F5:
            AboutDialog();
            break;

        default:
            break;
    }
}

static void InstallFunctionKeys(unsigned char *ucFnkBackup)
{
    unsigned char *fnkStr = (unsigned char *)FNKSTR_ADDRESS;

    memcpy(ucFnkBackup, fnkStr, FNKSTR_SIZE);
    memset(fnkStr, 0, FNKSTR_SIZE);
    fnkStr[0 * 16] = KEY_F1;
    fnkStr[1 * 16] = KEY_F2;
    fnkStr[2 * 16] = KEY_F3;
    fnkStr[3 * 16] = KEY_F4;
    fnkStr[4 * 16] = KEY_F5;
}

static void RestoreFunctionKeys(const unsigned char *ucFnkBackup)
{
    memcpy((unsigned char *)FNKSTR_ADDRESS, ucFnkBackup, FNKSTR_SIZE);
}

static void DrainStartupKeyboard(void)
{
    unsigned char frames = 0;
    unsigned char quiet = 0;
    unsigned char key;

    while (frames < 60 && quiet < 4)
    {
        KillKeyBuffer();
        __asm
            ei
            halt
        __endasm;
        key = Inkey();
        if (key == 0)
            ++quiet;
        else
            quiet = 0;
        ++frames;
    }
    KillKeyBuffer();
}

int main(char **argv, int argc)
{
    unsigned char key;
    char initialLocalPath[80];
    unsigned char fnkBackup[FNKSTR_SIZE];

    (void)argv;
    (void)argc;

    (void)GetOSVersion();

    if (_os_ver < 2)
    {
        print("MSX-DOS 2 is required\r\n");
        return 0;
    }
    if (ReadMSXtype() < 1)
    {
        print("MSX2 or greater is required\r\n");
        return 0;
    }
    if ((ucMODE & 0x06) < 4)
    {
        print("At least 128KB VRAM is required\r\n");
        return 0;
    }

    /* Save initial local directory so it can be restored on exit. */
    CopyStr(initialLocalPath, "", 80);
    if (RefreshLocalPath() == 0)
        CopyStr(initialLocalPath, chLocalPath, 80);

    for (key = 0; key < 2; ++key)
    {
        panes[key].sel = 0;
        panes[key].top = 0;
        panes[key].hscroll = 0;
    }
    ucLocalDepth = 0;
    ucRemoteDepth = 0;
    ucRemoteCount = 0;
    ucRemotePath[0] = '.';
    ucRemotePath[1] = 0;
    ucLocalCount = 0;
    ucConnected = 0;
    ucSshConn = 0;
    ucPendingConn = 0;
    ucUnapiReady = 0;
    ucActivePane = 0;

    (void)LoadLocalDir();
    PaneRecalc(0);
    PaneRecalc(1);

    InitConnectData();

    /* Initialize SSH/TCP-IP UNAPI support. */
    {
        unsigned char initResult;
        initResult = SftpUnapiInit();
        ucUnapiInitError = initResult;
        if (initResult == SFTP_INIT_OK)
            ucUnapiReady = 1;
        else
            ucUnapiReady = 0;
    }

    Sc0Init();
    InstallFunctionKeys(fnkBackup);
    RedrawAll();
    DrainStartupKeyboard();

    while (1)
    {
        key = Inkey();
        if (key == 0)
            continue;

        if (key == KEY_ESC)
        {
            if (ucConnected)
            {
                if (!ConfirmExitDialog())
                    continue;
            }
            break;
        }

        HandleKey(key);
    }

    if (initialLocalPath[0] != 0)
        (void)ChangeDir(initialLocalPath);
    RestoreFunctionKeys(fnkBackup);
    Sc0Finish();
    return 0;
}
