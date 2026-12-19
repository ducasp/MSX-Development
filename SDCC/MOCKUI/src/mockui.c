/*
 * mockui.c
 *   MC-style two-pane mock UI for the MSX UNAPI SFTP client.
 *   Revision 1.00 (phase 3 mockup; no network or transfer operations yet.)
 *
 * Requires SDCC 4.1.0 and the old Fusion-C ABI.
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
#include "../../fusion-c/header/io.h"
#include "../../fusion-c/header/asm.h"
#include "print.h"
#include "screen0.h"
#include "popup.h"

#define PANE_WIDTH          40
#define PANE_INNER          38
#define LIST_TOP_SCREEN_ROW 1
#define LIST_ROWS           24
#define PANE_HISTORY_MAX    4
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
#define POPUP_MODE_CONNECT  5
#define POPUP_MODE_RENAME   6
#define POPUP_MODE_HOSTKEY  7

/* Match the SSH/TELNET client buffers (one extra byte for NUL):
   ucServer[128], ucUser[128], ucPwd[512]; port holds at most 5 digits. */
#define CONNECT_SERVER_MAX  127
#define CONNECT_PORT_MAX    5
#define CONNECT_USER_MAX    127
#define CONNECT_PASS_MAX    511
#define CONNECT_FIELD_COUNT 4
#define CONNECT_ACTION_PWD  0
#define CONNECT_ACTION_KEY  1
#define CONNECT_ACTION_CANCEL 2

/* Unix filename limit, one extra byte for NUL. */
#define RENAME_NAME_MAX     255

#define FNKSTR_ADDRESS      0xF87F
#define FNKSTR_SIZE         160

__at 0xFAFC unsigned char ucMODE;

typedef struct MockDir MockDir;

typedef struct {
    const char *name;
    unsigned long size;
    const MockDir *child;   /* non-NULL means directory */
} MockEntry;

struct MockDir {
    const char *title;
    const MockEntry *entries;
    unsigned char count;
    const MockDir *parent;
};

typedef struct {
    const MockDir *dir;
    unsigned char sel;
    unsigned char top;
    unsigned short hscroll;
} PaneState;

typedef struct {
    PaneState cur;
    PaneState history[PANE_HISTORY_MAX];
    unsigned char depth;
    unsigned short maxHScroll;
} MockPane;

static const MockDir localRoot;
static const MockDir localGames;
static const MockDir localSaves;
static const MockDir localDocs;
static const MockDir localTools;
static const MockDir localDemos;
static const MockDir localMsxgl;
static const MockDir localLong;

static const MockDir remoteRoot;
static const MockDir remoteProjects;
static const MockDir remoteProjectsMsx;
static const MockDir remoteProjectsSftp;
static const MockDir remoteProjectsEsp32;
static const MockDir remoteProjectsPython;
static const MockDir remoteTools;
static const MockDir remoteDownloads;
static const MockDir remoteDocuments;
static const MockDir remotePictures;
static const MockDir remoteMail;
static const MockDir remoteLongDir;

#define COUNT_OF(a) ((unsigned char)(sizeof(a) / sizeof((a)[0])))

/* ------------------------------------------------------------------------- */
/* Local mock tree (MSX-style names)                                         */
/* ------------------------------------------------------------------------- */

static const MockEntry localRootEntries[] = {
    { "GAMES", 0UL, &localGames },
    { "DOCS", 0UL, &localDocs },
    { "TOOLS", 0UL, &localTools },
    { "DEMOS", 0UL, &localDemos },
    { "MSXGL", 0UL, &localMsxgl },
    { "LONGDIRECTORYNAME_EXCEEDS_PANE_WIDTH", 0UL, &localLong },
    { "README.TXT", 2048UL, 0 },
    { "SFTP.COM", 18432UL, 0 },
    { "MOCKUI.COM", 8192UL, 0 },
    { "AUTOEXEC.BAT", 128UL, 0 },
    { "MSXDOS2.SYS", 14320UL, 0 },
    { "COMMAND.COM", 5120UL, 0 },
    { "CONFIG.SYS", 96UL, 0 },
    { "NOTES.TXT", 529UL, 0 },
    { "TODO.TXT", 1170UL, 0 },
    { "VERY_LONG_LOCAL_FILENAME_0123456789.TXT", 4821UL, 0 },
    { "ANOTHER_EXTREMELY_LONG_FILENAME_FOR_SCROLL.DAT", 12345UL, 0 },
    { "DATA01.DAT", 512UL, 0 },
    { "DATA02.DAT", 1024UL, 0 },
    { "DATA03.DAT", 2048UL, 0 },
    { "DATA04.DAT", 4096UL, 0 },
    { "DATA05.DAT", 8192UL, 0 },
    { "DATA06.DAT", 16384UL, 0 },
    { "DATA07.DAT", 32768UL, 0 },
    { "DATA08.DAT", 65535UL, 0 },
    { "SAVE01.BIN", 2048UL, 0 },
    { "SAVE02.BIN", 4096UL, 0 },
    { "SAVE03.BIN", 8192UL, 0 },
    { "SAVE04.BIN", 16384UL, 0 },
    { "LONG_NAME_WITHOUT_EXTENSION_1234567890", 777UL, 0 }
};

static const MockEntry localGamesEntries[] = {
    { "SAVES", 0UL, &localSaves },
    { "ALESTE.COM", 65536UL, 0 },
    { "PACMAN.COM", 16384UL, 0 },
    { "XAK.COM", 49152UL, 0 },
    { "GALIOUS.BIN", 32768UL, 0 },
    { "KINGSVALLEY.ROM", 65536UL, 0 },
    { "PENGUIN.ROM", 32768UL, 0 },
    { "BUBBLE.BIN", 16384UL, 0 },
    { "GAME_README.TXT", 1024UL, 0 },
    { "GAME_LONG_FILENAME_0123456789.ROM", 131072UL, 0 },
    { "SELECT.COM", 2048UL, 0 },
    { "START.BAT", 96UL, 0 }
};

static const MockEntry localSavesEntries[] = {
    { "SAVE001.DAT", 256UL, 0 },
    { "SAVE002.DAT", 512UL, 0 },
    { "KINGSVAL.SAV", 128UL, 0 },
    { "ALESTE.SAV", 256UL, 0 }
};

static const MockEntry localDocsEntries[] = {
    { "MANUAL.TXT", 8420UL, 0 },
    { "NOTES.TXT", 2300UL, 0 },
    { "A_VERY_LONG_DOCUMENT_NAME_FOR_SCROLL.TXT", 12400UL, 0 },
    { "HARDWARE.TXT", 5900UL, 0 },
    { "LICENSE.TXT", 1100UL, 0 },
    { "CHANGELOG.MD", 3400UL, 0 },
    { "README_LONG_FILENAME_9876543210.MD", 780UL, 0 }
};

static const MockEntry localToolsEntries[] = {
    { "DUMP.COM", 4096UL, 0 },
    { "DISKEDIT.COM", 12288UL, 0 },
    { "BIN2HEX.COM", 2048UL, 0 },
    { "MAKEDSK.COM", 3072UL, 0 },
    { "TM.COM", 512UL, 0 }
};

static const MockEntry localDemosEntries[] = {
    { "DEMO1.BAS", 1024UL, 0 },
    { "DEMO2.BAS", 2048UL, 0 },
    { "INTRO.COM", 8192UL, 0 },
    { "SCROLL.BAS", 900UL, 0 },
    { "LONG_DEMO_NAME_ABCDEFGHIJKLMNOPQRSTUVWXYZ.BAS", 4500UL, 0 }
};

static const MockEntry localMsxglEntries[] = {
    { "MSXGL.LIB", 24576UL, 0 },
    { "FONT.H", 4096UL, 0 },
    { "DEMO.C", 2048UL, 0 },
    { "VERY_LONG_SOURCE_FILE_NAME_IN_LOCAL_MSXGL.C", 1900UL, 0 }
};

static const MockEntry localLongEntries[] = {
    { "THIS_IS_A_LONG_FILE_NAME_INSIDE_A_LONG_DIRECTORY.TXT", 5012UL, 0 },
    { "SHORT.TXT", 42UL, 0 },
    { "SECOND_VERY_LONG_FILE_NAME_FOR_HORIZONTAL_SCROLL.DAT", 9876UL, 0 }
};

static const MockDir localRoot = {
    "A:\\", localRootEntries, COUNT_OF(localRootEntries), 0
};
static const MockDir localGames = {
    "A:\\GAMES", localGamesEntries, COUNT_OF(localGamesEntries), &localRoot
};
static const MockDir localSaves = {
    "A:\\GAMES\\SAVES", localSavesEntries, COUNT_OF(localSavesEntries), &localGames
};
static const MockDir localDocs = {
    "A:\\DOCS", localDocsEntries, COUNT_OF(localDocsEntries), &localRoot
};
static const MockDir localTools = {
    "A:\\TOOLS", localToolsEntries, COUNT_OF(localToolsEntries), &localRoot
};
static const MockDir localDemos = {
    "A:\\DEMOS", localDemosEntries, COUNT_OF(localDemosEntries), &localRoot
};
static const MockDir localMsxgl = {
    "A:\\MSXGL", localMsxglEntries, COUNT_OF(localMsxglEntries), &localRoot
};
static const MockDir localLong = {
    "A:\\LONGDIRECTORYNAME_EXCEEDS_PANE_WIDTH", localLongEntries,
    COUNT_OF(localLongEntries), &localRoot
};

/* ------------------------------------------------------------------------- */
/* Remote mock tree (Unix-style names)                                       */
/* ------------------------------------------------------------------------- */

static const MockEntry remoteRootEntries[] = {
    { "projects", 0UL, &remoteProjects },
    { "downloads", 0UL, &remoteDownloads },
    { "documents", 0UL, &remoteDocuments },
    { "pictures", 0UL, &remotePictures },
    { "mail", 0UL, &remoteMail },
    { "very_long_remote_directory_name_for_scroll_demo", 0UL, &remoteLongDir },
    { ".bashrc", 3771UL, 0 },
    { ".profile", 807UL, 0 },
    { ".bash_history", 12043UL, 0 },
    { "notes.txt", 2345UL, 0 },
    { "todo.md", 1140UL, 0 },
    { "msx-sftp-design.md", 8432UL, 0 },
    { "screenshot.png", 154321UL, 0 },
    { "backup.tar.gz", 1048576UL, 0 },
    { "very_long_remote_filename_that_requires_horizontal_scrolling.txt", 9876UL, 0 },
    { "another_extremely_long_remote_file_name_for_testing.dat", 655360UL, 0 },
    { "file001.log", 120UL, 0 },
    { "file002.log", 240UL, 0 },
    { "file003.log", 360UL, 0 },
    { "file004.log", 480UL, 0 },
    { "file005.log", 600UL, 0 },
    { "file006.log", 720UL, 0 },
    { "file007.log", 840UL, 0 },
    { "file008.log", 960UL, 0 },
    { "image01.bmp", 24576UL, 0 },
    { "image02.bmp", 32768UL, 0 },
    { "image03.bmp", 40960UL, 0 },
    { "image04.bmp", 49152UL, 0 },
    { "this_is_a_very_long_filename_without_spaces_0123456789.log", 20480UL, 0 },
    { "another_long_log_file_name_abcdefghijklmnopqrstuvwxyz.log", 10240UL, 0 },
    { "Makefile", 512UL, 0 },
    { "package.json", 1024UL, 0 }
};

static const MockEntry remoteProjectsEntries[] = {
    { "msx", 0UL, &remoteProjectsMsx },
    { "esp32-ssh", 0UL, &remoteProjectsEsp32 },
    { "python-scripts", 0UL, &remoteProjectsPython },
    { "README.md", 3000UL, 0 },
    { "Makefile", 900UL, 0 },
    { "notes.txt", 1200UL, 0 },
    { "build.sh", 512UL, 0 },
    { "project_with_a_really_long_name_for_scroll_test.c", 4096UL, 0 },
    { "main.c", 2048UL, 0 },
    { "test.c", 1024UL, 0 },
    { "config.h", 512UL, 0 },
    { "changelog.md", 2600UL, 0 },
    { "ANOTHER_LONG_FILE_NAME_TO_TEST_HORIZONTAL_SCROLL.txt", 7444UL, 0 }
};

static const MockEntry remoteProjectsMsxEntries[] = {
    { "sftp-client", 0UL, &remoteProjectsSftp },
    { "tools", 0UL, &remoteTools },
    { "firmware.asm", 18432UL, 0 },
    { "screen0.c", 4500UL, 0 },
    { "mockui.c", 6200UL, 0 },
    { "sftp.c", 3200UL, 0 },
    { "Makefile", 800UL, 0 },
    { "README.md", 2200UL, 0 },
    { "very_long_source_filename_for_the_msx_sftp_client_project.asm", 9000UL, 0 },
    { "build.bat", 400UL, 0 }
};

static const MockEntry remoteProjectsSftpEntries[] = {
    { "main.c", 2100UL, 0 },
    { "ui.c", 3100UL, 0 },
    { "Makefile", 400UL, 0 }
};

static const MockEntry remoteProjectsEsp32Entries[] = {
    { "README.md", 4200UL, 0 },
    { "ssh.c", 22000UL, 0 },
    { "sftp.c", 14000UL, 0 },
    { "long_esp32_source_file_name_for_scroll_test.c", 3100UL, 0 },
    { "Makefile", 700UL, 0 }
};

static const MockEntry remoteProjectsPythonEntries[] = {
    { "upload.py", 1800UL, 0 },
    { "list.py", 1100UL, 0 },
    { "config.ini", 300UL, 0 },
    { "test_upload.py", 2300UL, 0 }
};

static const MockEntry remoteToolsEntries[] = {
    { "makedsk.py", 1800UL, 0 },
    { "font2bin.py", 950UL, 0 },
    { "README.txt", 640UL, 0 }
};

static const MockEntry remoteDownloadsEntries[] = {
    { "msx-tools.zip", 245760UL, 0 },
    { "some_very_long_downloaded_archive_name_0123456789.tar.gz", 5242880UL, 0 },
    { "manual.pdf", 1200000UL, 0 },
    { "font.fnt", 2048UL, 0 },
    { "sdk.zip", 999999UL, 0 },
    { "disk.dsk", 737280UL, 0 },
    { "readme.txt", 2000UL, 0 },
    { "another_downloaded_file_with_a_really_long_name.bin", 32768UL, 0 }
};

static const MockEntry remoteDocumentsEntries[] = {
    { "notes.txt", 1234UL, 0 },
    { "plan.md", 3421UL, 0 },
    { "very_long_document_filename_for_horizontal_scroll_test.txt", 6000UL, 0 },
    { "old.txt", 100UL, 0 },
    { "manual.pdf", 880000UL, 0 },
    { "README.md", 2100UL, 0 }
};

static const MockEntry remotePicturesEntries[] = {
    { "screenshot01.png", 154321UL, 0 },
    { "screenshot02.png", 165432UL, 0 },
    { "msx_setup.jpg", 84321UL, 0 },
    { "sftp_mock_title.png", 111111UL, 0 },
    { "logo.bmp", 24576UL, 0 }
};

static const MockEntry remoteMailEntries[] = {
    { "inbox.mbx", 65536UL, 0 },
    { "sent.mbx", 32000UL, 0 },
    { "draft.txt", 1200UL, 0 }
};

static const MockEntry remoteLongDirEntries[] = {
    { "remote_file_inside_the_very_long_directory_name.txt", 4096UL, 0 },
    { "second_long_remote_file_in_long_directory.dat", 8888UL, 0 },
    { "tiny.txt", 12UL, 0 }
};

static const MockDir remoteRoot = {
    "/home/ducasp", remoteRootEntries, COUNT_OF(remoteRootEntries), 0
};
static const MockDir remoteProjects = {
    "/home/ducasp/projects", remoteProjectsEntries,
    COUNT_OF(remoteProjectsEntries), &remoteRoot
};
static const MockDir remoteProjectsMsx = {
    "/home/ducasp/projects/msx", remoteProjectsMsxEntries,
    COUNT_OF(remoteProjectsMsxEntries), &remoteProjects
};
static const MockDir remoteProjectsSftp = {
    "/home/ducasp/projects/msx/sftp-client", remoteProjectsSftpEntries,
    COUNT_OF(remoteProjectsSftpEntries), &remoteProjectsMsx
};
static const MockDir remoteProjectsEsp32 = {
    "/home/ducasp/projects/esp32-ssh", remoteProjectsEsp32Entries,
    COUNT_OF(remoteProjectsEsp32Entries), &remoteProjects
};
static const MockDir remoteProjectsPython = {
    "/home/ducasp/projects/python-scripts", remoteProjectsPythonEntries,
    COUNT_OF(remoteProjectsPythonEntries), &remoteProjects
};
static const MockDir remoteTools = {
    "/home/ducasp/projects/msx/tools", remoteToolsEntries,
    COUNT_OF(remoteToolsEntries), &remoteProjectsMsx
};
static const MockDir remoteDownloads = {
    "/home/ducasp/downloads", remoteDownloadsEntries,
    COUNT_OF(remoteDownloadsEntries), &remoteRoot
};
static const MockDir remoteDocuments = {
    "/home/ducasp/documents", remoteDocumentsEntries,
    COUNT_OF(remoteDocumentsEntries), &remoteRoot
};
static const MockDir remotePictures = {
    "/home/ducasp/pictures", remotePicturesEntries,
    COUNT_OF(remotePicturesEntries), &remoteRoot
};
static const MockDir remoteMail = {
    "/home/ducasp/mail", remoteMailEntries,
    COUNT_OF(remoteMailEntries), &remoteRoot
};
static const MockDir remoteLongDir = {
    "/home/ducasp/very_long_remote_directory_name_for_scroll_demo",
    remoteLongDirEntries, COUNT_OF(remoteLongDirEntries), &remoteRoot
};

/* ------------------------------------------------------------------------- */
/* UI state and rendering                                                    */
/* ------------------------------------------------------------------------- */

static MockPane panes[2];
static unsigned char ucActivePane;
static Sc0RowBuffer sc0Row;
static PopupView popupView;
static unsigned char ucPopupMode;
static unsigned char ucPopupChoice;
static unsigned char ucDeleteIsDir;
static const char *ucDeleteName;
static unsigned char ucFnkBackup[FNKSTR_SIZE];
static unsigned char ucConnected;
static unsigned char ucConnectFocus;
static unsigned char ucConnectAction;
static unsigned char ucConnectUseKey;

typedef struct {
    char server[CONNECT_SERVER_MAX + 1];
    char port[CONNECT_PORT_MAX + 1];
    char user[CONNECT_USER_MAX + 1];
    char pass[CONNECT_PASS_MAX + 1];
} ConnectFields;

static ConnectFields connectData;
static PopupField connectFields[CONNECT_FIELD_COUNT];
static PopupField renameField;
static char renameData[RENAME_NAME_MAX + 1];
static char popupTitleBuf[80];
static char connectTarget[CONNECT_SERVER_MAX + CONNECT_PORT_MAX + 2];
static char hostKeyServer[CONNECT_SERVER_MAX + CONNECT_PORT_MAX + 12];
static char maskedPassBuf[POPUP_CONNECT_W - 4 + 1];

static const char ucMockFingerprint[] =
        "47DEQpj8HBSa+/TImW+5JCeuQeRkm5NMpJWZG3hSuFU";
static const char ucStatusDisconnected[] = "F1 - Connect F2 - Transfer F3 - Rename F4 - Delete";
static const char ucStatusConnected[] = "F1 - Disconnect F2 - Transfer F3 - Rename F4 - Delete";

static unsigned char FormatULong(unsigned long value, char *out)
{
    char temp[12];
    unsigned char n = 0;
    unsigned char i;

    if (value == 0)
    {
        out[0] = '0';
        out[1] = 0;
        return 1;
    }

    while (value > 0)
    {
        temp[n++] = (char)('0' + (unsigned char)(value % 10UL));
        value /= 10UL;
    }

    for (i = 0; i < n; ++i)
        out[i] = temp[n - 1 - i];
    out[n] = 0;
    return n;
}

static unsigned char PaneCount(const MockPane *pane)
{
    return (unsigned char)(pane->cur.dir->count +
            (pane->cur.dir->parent != 0 ? 1 : 0));
}

static const MockEntry *PaneEntryAt(const MockPane *pane, unsigned char idx)
{
    if (pane->cur.dir->parent != 0)
    {
        if (idx == 0)
            return 0;
        --idx;
    }
    if (idx >= pane->cur.dir->count)
        return 0;
    return &pane->cur.dir->entries[idx];
}

static unsigned short BuildRawLine(const MockPane *pane,
                                   unsigned char displayIdx,
                                   char *out)
{
    const MockEntry *entry;
    unsigned short pos = 0;
    unsigned short target;
    char sizeBuf[12];
    unsigned char sizeLen;
    unsigned char i;

    if (pane->cur.dir->parent != 0 && displayIdx == 0)
    {
        out[0] = '.';
        out[1] = '.';
        out[2] = 0;
        return 2;
    }

    entry = PaneEntryAt(pane, displayIdx);
    if (!entry)
    {
        out[0] = 0;
        return 0;
    }

    while (entry->name[pos] != 0)
    {
        out[pos] = entry->name[pos];
        ++pos;
    }

    if (entry->child != 0)
    {
        out[pos++] = '/';
        out[pos] = 0;
        return pos;
    }

    sizeLen = FormatULong(entry->size, sizeBuf);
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

static void PaneRecalc(MockPane *pane)
{
    unsigned char count = PaneCount(pane);
    unsigned char i;
    unsigned short maxLen = 0;
    unsigned short len;
    char tmp[96];

    for (i = 0; i < count; ++i)
    {
        len = BuildRawLine(pane, i, tmp);
        if (len > maxLen)
            maxLen = len;
    }

    if (maxLen > PANE_INNER)
        pane->maxHScroll = (unsigned short)(maxLen - PANE_INNER);
    else
        pane->maxHScroll = 0;

    if (count == 0)
    {
        pane->cur.sel = 0;
        pane->cur.top = 0;
    }
    else
    {
        if (pane->cur.sel >= count)
            pane->cur.sel = (unsigned char)(count - 1);
        if (pane->cur.top > pane->cur.sel)
            pane->cur.top = pane->cur.sel;
        if ((unsigned int)pane->cur.sel >=
            (unsigned int)pane->cur.top + LIST_ROWS)
            pane->cur.top = (unsigned char)(pane->cur.sel - LIST_ROWS + 1);
    }

    if (pane->cur.hscroll > pane->maxHScroll)
        pane->cur.hscroll = pane->maxHScroll;
}

static void PaneReset(MockPane *pane, const MockDir *dir)
{
    pane->cur.dir = dir;
    pane->cur.sel = 0;
    pane->cur.top = 0;
    pane->cur.hscroll = 0;
    pane->depth = 0;
    PaneRecalc(pane);
}

static unsigned char PaneMove(MockPane *pane, unsigned char moveDown)
{
    unsigned char count = PaneCount(pane);

    if (count == 0)
        return 0;

    if (moveDown)
    {
        if ((unsigned char)(pane->cur.sel + 1) >= count)
            return 0;
        ++pane->cur.sel;
    }
    else
    {
        if (pane->cur.sel == 0)
            return 0;
        --pane->cur.sel;
    }

    if (pane->cur.sel < pane->cur.top)
        pane->cur.top = pane->cur.sel;
    else if ((unsigned int)pane->cur.sel >=
             (unsigned int)pane->cur.top + LIST_ROWS)
        pane->cur.top = (unsigned char)(pane->cur.sel - LIST_ROWS + 1);
    return 1;
}

static unsigned char PaneScrollH(MockPane *pane, unsigned char moveRight)
{
    if (moveRight)
    {
        if (pane->cur.hscroll >= pane->maxHScroll)
            return 0;
        ++pane->cur.hscroll;
    }
    else
    {
        if (pane->cur.hscroll == 0)
            return 0;
        --pane->cur.hscroll;
    }
    return 1;
}

static unsigned char PaneEnter(MockPane *pane)
{
    unsigned char count = PaneCount(pane);
    const MockEntry *entry;
    unsigned char i;

    if (count == 0 || pane->cur.sel >= count)
        return 0;

    if (pane->cur.dir->parent != 0 && pane->cur.sel == 0)
    {
        if (pane->depth > 0)
        {
            --pane->depth;
            pane->cur = pane->history[pane->depth];
        }
        else
        {
            pane->cur.dir = pane->cur.dir->parent;
            pane->cur.sel = 0;
            pane->cur.top = 0;
            pane->cur.hscroll = 0;
        }
        PaneRecalc(pane);
        return 1;
    }

    entry = PaneEntryAt(pane, pane->cur.sel);
    if (!entry || entry->child == 0)
        return 0;   /* Enter on a file does nothing. */

    if (pane->depth < PANE_HISTORY_MAX)
        pane->history[pane->depth++] = pane->cur;
    else
    {
        for (i = 0; i < PANE_HISTORY_MAX - 1; ++i)
            pane->history[i] = pane->history[i + 1];
        pane->history[PANE_HISTORY_MAX - 1] = pane->cur;
    }

    pane->cur.dir = entry->child;
    pane->cur.sel = 0;
    pane->cur.top = 0;
    pane->cur.hscroll = 0;
    PaneRecalc(pane);
    return 1;
}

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
    {
        sc0Row.text[col++] = (unsigned char)text[i++];
    }
}

static void RowSetAlt(unsigned char col, unsigned char len)
{
    Sc0SetAlt(&sc0Row, col, len);
}

static void BuildTitleRow(void)
{
    unsigned char paneIdx;
    unsigned char i;
    unsigned char base;
    unsigned char pos;
    unsigned char titleLen;
    char titleBuf[40];
    const char *label;
    const char *path;

    RowReset(SC0_ROW_TITLE);

    for (paneIdx = 0; paneIdx < 2; ++paneIdx)
    {
        base = (unsigned char)(paneIdx * PANE_WIDTH);
        sc0Row.text[base] = 0xDA;
        sc0Row.text[base + PANE_WIDTH - 1] = 0xBF;
        for (i = 1; i < PANE_WIDTH - 1; ++i)
            sc0Row.text[base + i] = 0xC4;

        label = (paneIdx == 0) ? "Local: " : "Remote: ";
        path = panes[paneIdx].cur.dir->title;
        pos = 0;
        for (i = 0; label[i] != 0 && pos < 36; ++i)
            titleBuf[pos++] = label[i];
        for (i = 0; path[i] != 0 && pos < 36; ++i)
            titleBuf[pos++] = path[i];
        titleLen = pos;

        sc0Row.text[base + 1] = ' ';
        for (i = 0; i < titleLen; ++i)
            sc0Row.text[base + 2 + i] = (unsigned char)titleBuf[i];
        sc0Row.text[base + 2 + titleLen] = ' ';

        /* Only the title text uses the alternate colour pair. */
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
    unsigned short src;
    char raw[96];
    MockPane *pane;

    RowReset(screenRow);

    for (paneIdx = 0; paneIdx < 2; ++paneIdx)
    {
        pane = &panes[paneIdx];
        base = (unsigned char)(paneIdx * PANE_WIDTH);
        sc0Row.text[base] = 0xB3;
        sc0Row.text[base + PANE_WIDTH - 1] = 0xB3;

        count = PaneCount(pane);
        displayIdx = (unsigned char)(pane->cur.top + visibleIdx);
        if (displayIdx < count)
        {
            len = BuildRawLine(pane, displayIdx, raw);
            for (x = 0; x < PANE_INNER; ++x)
            {
                src = (unsigned short)(pane->cur.hscroll + x);
                sc0Row.text[base + 1 + x] = (src < len) ?
                        (unsigned char)raw[src] : (unsigned char)' ';
            }
            /* Keep the pane frame columns normal. */
            if (paneIdx == ucActivePane && displayIdx == pane->cur.sel)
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
    RowPutString(0, ucConnected ? ucStatusConnected : ucStatusDisconnected, SC0_COLS);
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
    MockPane *pane;

    RowReset(SC0_ROW_FOOTER);

    for (paneIdx = 0; paneIdx < 2; ++paneIdx)
    {
        pane = &panes[paneIdx];
        base = (unsigned char)(paneIdx * PANE_WIDTH);
        count = PaneCount(pane);

        if (paneIdx == ucActivePane)
            sc0Row.text[base] = SC0_ICON_ACTIVE;

        sc0Row.text[base + 2] = (paneIdx == 0) ?
                SC0_ICON_LEFT_PANE : SC0_ICON_RIGHT_PANE;

        if (pane->cur.top > 0)
            sc0Row.text[base + 4] = SC0_ICON_UP;
        if ((unsigned int)pane->cur.top + LIST_ROWS < count)
            sc0Row.text[base + 6] = SC0_ICON_DOWN;
        if (pane->cur.hscroll > 0)
            sc0Row.text[base + 8] = SC0_ICON_LEFT;
        if (pane->cur.hscroll < pane->maxHScroll)
            sc0Row.text[base + 9] = SC0_ICON_RIGHT;

        for (i = 0; i < 16; ++i)
            sc0Row.text[base + 12 + i] = SC0_ICON_TRACK_DOT;

        if (count > 0)
        {
            if (count > 1)
                slot = (unsigned char)(((unsigned long)pane->cur.sel * 15UL) /
                                       (unsigned long)(count - 1));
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

static void RedrawSelectionChange(unsigned char oldSel)
{
    MockPane *pane = &panes[ucActivePane];
    unsigned char rowOld = 0xFF;
    unsigned char rowNew = 0xFF;

    if (oldSel >= pane->cur.top &&
        oldSel < (unsigned char)(pane->cur.top + LIST_ROWS))
    {
        rowOld = (unsigned char)(LIST_TOP_SCREEN_ROW + oldSel - pane->cur.top);
        RedrawListRow(rowOld);
    }

    if (pane->cur.sel >= pane->cur.top &&
        pane->cur.sel < (unsigned char)(pane->cur.top + LIST_ROWS))
    {
        rowNew = (unsigned char)(LIST_TOP_SCREEN_ROW + pane->cur.sel - pane->cur.top);
    }
    if (rowNew != rowOld && rowNew != 0xFF)
        RedrawListRow(rowNew);

    RedrawFooterRow();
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

static void ConnectShowConnecting(void)
{
    unsigned short len = 0;
    unsigned short passLen = 0;
    unsigned char i;

    while (connectData.server[len] != 0 &&
           len < CONNECT_SERVER_MAX)
    {
        connectTarget[len] = connectData.server[len];
        ++len;
    }
    connectTarget[len++] = ':';
    for (i = 0; connectData.port[i] != 0 &&
                len < (unsigned short)(sizeof(connectTarget) - 1); ++i)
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
                  POPUP_HEIGHT, " Connecting ");
    PopupAddLine(&popupView, 1, 3, 0, connectTarget);
    PopupAddLine(&popupView, 2, 3, 0, connectData.user);
    PopupAddLine(&popupView, 3, 3, 0, ucConnectUseKey ?
                 "Using Pre-Loaded User Key" : maskedPassBuf);
    PopupAddButton(&popupView, "[ OK ]");
    popupView.buttonRow = 5;
    popupView.buttonSelected = 0;
    ucPopupMode = POPUP_MODE_CONNECT;
}

static void ConnectShowHostKey(unsigned char choice)
{
    const char *prefix = "Server: ";
    unsigned short len = 0;
    unsigned char i;

    for (i = 0; prefix[i] != 0; ++i)
        hostKeyServer[len++] = prefix[i];
    for (i = 0; connectTarget[i] != 0 &&
                len < (unsigned short)(sizeof(hostKeyServer) - 1); ++i)
        hostKeyServer[len++] = connectTarget[i];
    hostKeyServer[len] = 0;

    PopupViewInit(&popupView, POPUP_CONNECT_X, POPUP_CONNECT_W,
                  POPUP_HEIGHT, " Unknown Host Key ");
    PopupAddLine(&popupView, 1, 2, 0, hostKeyServer);
    PopupAddLine(&popupView, 2, 0, 1, "SHA-256 fingerprint:");
    PopupAddLine(&popupView, 3, 0, 1, ucMockFingerprint);
    PopupAddLine(&popupView, 4, 0, 1, "Accept this host key?");
    PopupAddButton(&popupView, "[ Reject ]");
    PopupAddButton(&popupView, "[ Accept ]");
    popupView.buttonRow = 5;
    popupView.buttonGap = 4;
    popupView.buttonSelected = choice;
    ucPopupMode = POPUP_MODE_HOSTKEY;
}

static void RenameCopyName(const char *name)
{
    unsigned short i = 0;

    while (name[i] != 0 && i < RENAME_NAME_MAX)
    {
        renameData[i] = name[i];
        ++i;
    }
    renameData[i] = 0;
}

static unsigned char RenameNameValid(const char *name)
{
    if (name[0] == 0)
        return 0;
    if (name[0] == '.' &&
        (name[1] == 0 || (name[1] == '.' && name[2] == 0)))
        return 0;
    return 1;
}

static void SetupRenameView(const char *originalName,
                            unsigned char focus, unsigned char action)
{
    PopupBuildTitle(popupTitleBuf, sizeof(popupTitleBuf),
                    " Rename: ", originalName, POPUP_CONNECT_W - 3);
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

static void InfoDialog(const char *title, const char *message)
{
    unsigned char key;

    ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X, POPUP_MESSAGE_W,
                     title, message);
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

static void DeleteDialog(void)
{
    MockPane *pane = &panes[ucActivePane];
    unsigned char count = PaneCount(pane);
    const MockEntry *entry;
    unsigned char key;
    const char *question;

    if (pane->cur.sel >= count)
        return;
    entry = PaneEntryAt(pane, pane->cur.sel);
    if (!entry)
        return;     /* Do not offer deletion for the synthetic '..' entry. */

    ucDeleteName = entry->name;
    ucDeleteIsDir = (unsigned char)(entry->child != 0 ? 1 : 0);
    ucPopupChoice = 0;      /* No is the initial choice. */
    question = ucDeleteIsDir ?
            "Delete this directory?" : "Delete this file?";

    PopupBuildTitle(popupTitleBuf, sizeof(popupTitleBuf),
                    " Delete: ", ucDeleteName, POPUP_CONFIRM_W - 3);
    PopupViewInit(&popupView, POPUP_CONFIRM_X, POPUP_CONFIRM_W,
                  POPUP_HEIGHT, popupTitleBuf);
    PopupAddLine(&popupView, 2, 0, 1, question);
    PopupAddButton(&popupView, "[ No ]");
    PopupAddButton(&popupView, "[ Yes ]");
    popupView.buttonRow = 4;
    popupView.buttonGap = 8;
    popupView.buttonSelected = ucPopupChoice;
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
                ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                                 POPUP_RESULT_W, " Delete ",
                                 (ucPopupChoice != 0) ?
                                 "Deleted" : "Cancelled");
            }
            else if (key == KEY_ESC)
            {
                ucPopupChoice = 0;
                ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                                 POPUP_RESULT_W, " Delete ", "Cancelled");
            }
        }
        else
        {
            if (key == KEY_ENTER || key == KEY_SPACE || key == KEY_ESC)
            {
                ClosePopupAndRedraw();
                return;
            }
        }
    }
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

static void ConnectDialog(void)
{
    unsigned char key;
    unsigned char newFocus;
    unsigned char field;
    unsigned char changed;
    unsigned char hostChoice = 0;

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

        if (ucPopupMode == POPUP_MODE_CONNECT)
        {
            if (key == KEY_ENTER || key == KEY_SPACE || key == KEY_ESC)
            {
                hostChoice = 0;
                ConnectShowHostKey(hostChoice);
                RedrawPopupAll();
            }
            continue;
        }

        if (ucPopupMode == POPUP_MODE_HOSTKEY)
        {
            if (key == KEY_LEFT || key == KEY_UP)
            {
                if (hostChoice != 0)
                {
                    hostChoice = 0;
                    popupView.buttonSelected = 0;
                    RedrawPopupRow((unsigned char)(POPUP_TOP + 5));
                }
            }
            else if (key == KEY_RIGHT || key == KEY_DOWN)
            {
                if (hostChoice != 1)
                {
                    hostChoice = 1;
                    popupView.buttonSelected = 1;
                    RedrawPopupRow((unsigned char)(POPUP_TOP + 5));
                }
            }
            else if (key == KEY_ENTER || key == KEY_SPACE)
            {
                ClosePopupAndRedraw();
                if (hostChoice != 0)
                {
                    ucConnected = 1;
                    RedrawStatusRow();
                }
                return;
            }
            else if (key == KEY_ESC)
            {
                ClosePopupAndRedraw();
                return;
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
                    }
                    else
                    {
                        ucConnectUseKey = 0;
                        ConnectShowConnecting();
                        RedrawPopupAll();
                    }
                }
                else
                {
                    if (!ConnectFieldsValid(0))
                    {
                        ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X,
                                         POPUP_MESSAGE_W, " Connect ",
                                         "Server, Port and Username required");
                    }
                    else
                    {
                        ucConnectUseKey = 1;
                        ConnectShowConnecting();
                        RedrawPopupAll();
                    }
                }
                continue;
            }
            continue;
        }

        /* A text field is focused. */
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

static void RenameDialog(void)
{
    MockPane *pane = &panes[ucActivePane];
    unsigned char count = PaneCount(pane);
    const MockEntry *entry;
    const char *originalName;
    const char *message;
    unsigned char key;
    unsigned char focus = 0;    /* 0 = name field, 1 = buttons */
    unsigned char action = 0;   /* 0 = OK, 1 = Cancel */
    unsigned char changed;

    if (pane->cur.sel >= count)
        return;
    entry = PaneEntryAt(pane, pane->cur.sel);
    if (!entry)
        return;     /* Do not offer rename for the synthetic '..' entry. */

    originalName = entry->name;
    RenameCopyName(originalName);
    PopupFieldInit(&renameField, renameData, RENAME_NAME_MAX, 0);
    SetupRenameView(originalName, focus, action);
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
                SetupRenameView(originalName, focus, action);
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
                SetupRenameView(originalName, focus, action);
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
                if (key != '/' && key != '\\')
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
            SetupRenameView(originalName, focus, action);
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
            if (!RenameNameValid(renameData))
            {
                message = (renameData[0] == 0) ?
                        "Name cannot be empty" : "Invalid file name";
                ShowMessagePopup(POPUP_MODE_MESSAGE, POPUP_MESSAGE_X,
                                 POPUP_MESSAGE_W, " Rename ", message);
            }
            else
            {
                ShowMessagePopup(POPUP_MODE_RESULT, POPUP_RESULT_X,
                                 POPUP_RESULT_W, " Rename ", "Renamed");
            }
        }
    }
}

static void InstallFunctionKeys(void)
{
    unsigned char *fnkStr = (unsigned char *)FNKSTR_ADDRESS;

    memcpy(ucFnkBackup, fnkStr, FNKSTR_SIZE);
    memset(fnkStr, 0, FNKSTR_SIZE);

    /* Turn F1-F5 into single-byte keys so BIOS FNKSTR defaults cannot leak
       text or Enter into the UI. F6-F10 (Shift+F1-F5) stay empty. */
    fnkStr[0 * 16] = KEY_F1;
    fnkStr[1 * 16] = KEY_F2;
    fnkStr[2 * 16] = KEY_F3;
    fnkStr[3 * 16] = KEY_F4;
    fnkStr[4 * 16] = KEY_F5;
}

static void RestoreFunctionKeys(void)
{
    memcpy((unsigned char *)FNKSTR_ADDRESS, ucFnkBackup, FNKSTR_SIZE);
}

static void HandleKey(unsigned char key)
{
    MockPane *pane = &panes[ucActivePane];
    unsigned char oldSel;
    unsigned char oldTop;
    unsigned char oldPane;
    unsigned char oldRow;
    unsigned char newRow;

    switch (key)
    {
        case KEY_TAB:
            oldPane = ucActivePane;
            oldRow = (unsigned char)(LIST_TOP_SCREEN_ROW +
                     panes[oldPane].cur.sel - panes[oldPane].cur.top);
            ucActivePane ^= 1;
            newRow = (unsigned char)(LIST_TOP_SCREEN_ROW +
                     panes[ucActivePane].cur.sel - panes[ucActivePane].cur.top);
            RedrawTitleRow();
            RedrawListRow(oldRow);
            if (newRow != oldRow)
                RedrawListRow(newRow);
            RedrawFooterRow();
            break;

        case KEY_UP:
        case KEY_DOWN:
            oldSel = pane->cur.sel;
            oldTop = pane->cur.top;
            if (!PaneMove(pane, (unsigned char)(key == KEY_DOWN ? 1 : 0)))
                break;
            if (pane->cur.top != oldTop)
                RedrawListAll();
            else
                RedrawSelectionChange(oldSel);
            RedrawFooterRow();
            break;

        case KEY_LEFT:
        case KEY_RIGHT:
            if (!PaneScrollH(pane, (unsigned char)(key == KEY_RIGHT ? 1 : 0)))
                break;
            RedrawListAll();
            RedrawFooterRow();
            break;

        case KEY_ENTER:
            if (!PaneEnter(pane))
                break;  /* Enter on a file does nothing. */
            RedrawTitleRow();
            RedrawListAll();
            RedrawFooterRow();
            break;

        case KEY_F1:
            if (ucConnected)
            {
                ucConnected = 0;
                RedrawStatusRow();
            }
            else
            {
                ConnectDialog();
            }
            break;

        case KEY_F2:
            if (ucConnected)
                InfoDialog(" Transfer ", "Transfer not implemented in mock");
            else
                InfoDialog(" Transfer ", "Not connected");
            break;

        case KEY_F3:
            RenameDialog();
            break;

        case KEY_F4:
            DeleteDialog();
            break;

        default:
            /* F5 and other keys are inert. */
            break;
    }
}

static void DrainStartupKeyboard(void)
{
    unsigned char frames = 0;
    unsigned char quiet = 0;
    unsigned char key;

    /* Consume the Enter that launched the client until the keyboard has
       been quiet for a few frames. Also stops after one second. */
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

    (void)argv;
    (void)argc;

    /* Fusion-C needs the DOS version initialized before DOS/TPA helpers. */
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

    PaneReset(&panes[0], &localRoot);
    PaneReset(&panes[1], &remoteRoot);
    ucActivePane = 0;
    ucConnected = 0;
    InitConnectData();

    Sc0Init();
    InstallFunctionKeys();
    RedrawAll();
    DrainStartupKeyboard();

    while (1)
    {
        key = Inkey();
        if (key == 0)
            continue;

        if (key == KEY_ESC)
            break;

        HandleKey(key);
    }

    RestoreFunctionKeys();
    Sc0Finish();
    return 0;
}
