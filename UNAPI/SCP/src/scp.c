/*
--
-- scp.c
--   Simple SCP client using UNAPI for MSX-DOS 2.
--   Revision 1.00
--
-- Requires SDCC and Fusion-C library to compile
-- Copyright (c) 2026 Oduvaldo Pavan Junior ( ducasp@gmail.com )
-- All rights reserved.
--
-- Redistribution and use of this source code or any derivative works, are
-- permitted provided that the following conditions are met:
--
-- 1. Redistributions of source code must retain the above copyright notice,
--    this list of conditions and the following disclaimer.
-- 2. Redistributions in binary form must reproduce the above copyright
--    notice, this list of conditions and the following disclaimer in the
--    documentation and/or other materials provided with the distribution.
-- 3. Redistributions may not be sold, nor may they be used in a commercial
--    product or activity without specific prior written permission.
-- 4. Source code of derivative works MUST be published to the public.
--
-- THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
-- "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
-- TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
-- PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
-- CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
-- EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
-- PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
-- OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
-- WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
-- OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
-- ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
--
*/

#include "scp.h"
#include "print.h"
#include "UnapiHelper.h"

// Buffer placement: all UNAPI buffers must be outside page 1 (0x4000-0x7FFF).
// Keep them in page 2, above this program's code/data and well below the
// MSX-DOS 2 stack, which grows down from the top of the TPA.
__at 0x8000 unsigned char ucTransferBuffer[2048];
__at 0x8800 unsigned char ucScpParamBlock[256];
__at 0x8D00 unsigned char ucChallengeData[1024];
__at 0x9100 unsigned char ucPromptString[1024];
__at 0x9500 unsigned char ucUser[128];
__at 0x9580 unsigned char ucPwd[512];
__at 0x9780 unsigned char ucServer[128];
__at 0x9800 unsigned char ucPort[8];
__at 0x9810 unsigned char ucLocalPath[128];
__at 0x9890 unsigned char ucRemotePath[128];

// MSX jiffy counter (60 Hz)
__at 0xFC9E unsigned int uiJiffy;

char chTextLine[300];
char chErrMsg[200];
char chProgressVerb[8];
unsigned int uiLastProgress;
unsigned char ucSpinnerIdx;

static const char ucSpinnerChars[] = "|/-\\";

static void FormatULong (unsigned long value, char *buffer)
{
    char temp[12];
    unsigned char count = 0;
    unsigned char i;

    if (value == 0)
    {
        buffer[0] = '0';
        buffer[1] = 0;
        return;
    }

    while (value > 0)
    {
        temp[count++] = (char)('0' + (unsigned char)(value % 10));
        value /= 10;
    }

    for (i = 0; i < count; ++i)
        buffer[i] = temp[count - 1 - i];
    buffer[count] = 0;
}

static unsigned char IsDirection (char *arg, const char *upper)
{
    unsigned char i;
    char c;

    for (i = 0; upper[i] != 0; ++i)
    {
        c = arg[i];
        if (c >= 'a' && c <= 'z')
            c -= 32;
        if (c != upper[i])
            return 0;
    }
    return arg[i] == 0;
}

static unsigned char CopyArgument (unsigned char *dst, unsigned int maxLen, char *src)
{
    unsigned int len = strlen(src);

    if (len >= maxLen)
        return 0;
    memcpy(dst, src, len + 1);
    return 1;
}

static unsigned char ParseServer (char *arg, unsigned char *host, unsigned char *port)
{
    unsigned int i = 0;
    unsigned int len;
    unsigned int portStart;
    unsigned int portLen;
    unsigned long portValue = 0;
    unsigned char j;

    while (arg[i] != 0 && arg[i] != ':')
        ++i;

    len = i;
    if (len == 0 || len >= 128)
        return 0;
    memcpy(host, arg, len);
    host[len] = 0;

    if (arg[i] == ':')
    {
        portStart = i + 1;
        portLen = strlen(&arg[portStart]);
        if (portLen == 0 || portLen >= 8)
            return 0;
        for (j = 0; j < portLen; ++j)
        {
            if (arg[portStart + j] < '0' || arg[portStart + j] > '9')
                return 0;
            portValue = portValue * 10UL + (unsigned long)(arg[portStart + j] - '0');
        }
        if (portValue < 1UL || portValue > 65535UL)
            return 0;
        memcpy(port, &arg[portStart], portLen + 1);
    }
    else
    {
        strcpy((char *)port, "22");
    }

    return 1;
}

unsigned int IsValidInput (char **argv, int argc,
                           unsigned char *ucAction,
                           unsigned char *ucAnonymous,
                           unsigned char *ucInteractive,
                           unsigned char *ucPubKey)
{
    int i;
    char *arg;

    if (argc < 4)
        return 0;

    if (IsDirection(argv[0], "PUT"))
        *ucAction = 0;
    else if (IsDirection(argv[0], "GET"))
        *ucAction = 1;
    else
        return 0;

    if (!ParseServer(argv[1], ucServer, ucPort))
        return 0;

    if (*ucAction == 0)
    {
        // PUT server local remote
        if (!CopyArgument(ucLocalPath, sizeof(ucLocalPath), argv[2]))
            return 0;
        if (!CopyArgument(ucRemotePath, sizeof(ucRemotePath), argv[3]))
            return 0;
    }
    else
    {
        // GET server remote local
        if (!CopyArgument(ucRemotePath, sizeof(ucRemotePath), argv[2]))
            return 0;
        if (!CopyArgument(ucLocalPath, sizeof(ucLocalPath), argv[3]))
            return 0;
    }

    *ucAnonymous = 0;
    *ucInteractive = 0;
    *ucPubKey = 0;

    for (i = 4; i < argc; ++i)
    {
        arg = argv[i];
        if (arg[0] == 0 || arg[1] != 0)
            return 0;
        if (arg[0] == 'a' || arg[0] == 'A')
            *ucAnonymous = 1;
        else if (arg[0] == 'k' || arg[0] == 'K')
            *ucInteractive = 1;
        else if (arg[0] == 'p' || arg[0] == 'P')
            *ucPubKey = 1;
        else
            return 0;
    }

    return 1;
}

static unsigned char GetLocalFileSize (int iFile, unsigned long *size)
{
    Z80_registers regs;

    regs.Words.HL = 0;
    regs.Words.DE = 0;
    regs.Bytes.A = 2; // relative to end of file
    regs.Bytes.B = (unsigned char)(iFile & 0xff);
    DosCall(0x4A, &regs, REGS_ALL, REGS_ALL);

    if (regs.Bytes.A != 0)
        return 0;

    *size = ((unsigned long)regs.Words.HL & 0xffffUL) |
            (((unsigned long)regs.Words.DE << 16) & 0xffff0000UL);
    return 1;
}

static unsigned int MyRead (int Handle, unsigned char *Buffer, unsigned int Size)
{
    Z80_registers regs;

    regs.UWords.DE = (unsigned int)Buffer;
    regs.UWords.HL = Size;
    regs.Bytes.B = (unsigned char)(Handle & 0xff);
    DosCall(0x48, &regs, REGS_MAIN, REGS_MAIN);

    if (regs.Bytes.A == 0)
        return regs.UWords.HL;
    return 0;
}

static void ClearStatusLine (void)
{
    unsigned char i;

    printChar('\r');
    for (i = 0; i < 79; ++i)
        printChar(' ');
    printChar('\r');
}

static void UpdateProgress (unsigned long done, unsigned long total)
{
    unsigned int now;
    char numDone[12];
    char numTotal[12];

    now = uiJiffy;
    if ((unsigned int)(now - uiLastProgress) < 30)
        return;
    uiLastProgress = now;

    FormatULong(done, numDone);
    FormatULong(total, numTotal);
    sprintf(chTextLine, "\r%s %s/%s bytes %c",
            chProgressVerb, numDone, numTotal,
            ucSpinnerChars[ucSpinnerIdx & 3]);
    ucSpinnerIdx++;
    print(chTextLine);
}

static void FormatScpError (const char *phase, unsigned char code, char *out)
{
    const char *desc = 0;

    switch (code)
    {
        case ERR_NOT_IMP:
            desc = "operation not implemented";
            break;
        case ERR_NO_DATA:
            desc = "timed out waiting for data";
            break;
        case ERR_INV_PARAM:
            desc = "invalid parameter";
            break;
        case ERR_NO_CONN:
            desc = "connection is not open";
            break;
        case ERR_CONN_STATE:
            desc = "invalid connection or SCP state";
            break;
        case ERR_BUFFER:
            desc = "device buffer unavailable";
            break;
        case ERR_INV_OPER:
            desc = "operation timed out or invalid";
            break;
        case SSH_ERR_FILE_NOT_FOUND:
            desc = "remote file not found";
            break;
        case SSH_ERR_FILE_PERM:
            desc = "permission denied";
            break;
        case SSH_ERR_FILE_IO:
            desc = "remote file transfer or SCP protocol failed";
            break;
        default:
            desc = 0;
            break;
    }

    if (desc)
        sprintf(out, "Error %u during %s: %s\r\n", code, phase, desc);
    else
        sprintf(out, "Error %u during %s\r\n", code, phase);
}

static unsigned char HandleInteractiveAuth (unsigned char ucConnNumber)
{
    unsigned char ucRet;
    unsigned char ucPrompts;
    unsigned char ucEcho;
    unsigned char ucPrompts2;
    unsigned char ucState;
    unsigned char ucPromptResponseEcho;
    unsigned int uiGetSize;
    unsigned char *ucRcvDataMemoryTmp;
    unsigned char *ucPromptStringTmp;

    do
    {
        uiGetSize = sizeof(ucChallengeData);
        ucRet = GetChallenge(ucConnNumber, ucChallengeData, &uiGetSize,
                             &ucPrompts, &ucEcho);
        if (ucRet != ERR_OK)
            return ucRet;

        sprintf(chTextLine, "Interactive login, %u prompt(s) left... Echo: %u\r\n",
                ucPrompts, ucEcho);
        print(chTextLine);

        ucRcvDataMemoryTmp = ucChallengeData;

        if (ucRcvDataMemoryTmp[0] != 0)
        {
            print((char *)ucRcvDataMemoryTmp);
            do ++ucRcvDataMemoryTmp; while (ucRcvDataMemoryTmp[0] != 0);
            print("\r\n");
        }
        ++ucRcvDataMemoryTmp;

        if (ucRcvDataMemoryTmp[0] != 0)
        {
            print((char *)ucRcvDataMemoryTmp);
            do ++ucRcvDataMemoryTmp; while (ucRcvDataMemoryTmp[0] != 0);
            print("\r\n");
        }
        ++ucRcvDataMemoryTmp;

        ucPromptStringTmp = ucPromptString;
        uiGetSize = 0;
        ucPrompts2 = 0;

        while (ucPrompts)
        {
            switch (ucPrompts2)
            {
                case 0:
                    ucPromptResponseEcho = (ucEcho & 1) != 0 ? 1 : 0;
                    break;
                case 1:
                    ucPromptResponseEcho = (ucEcho & 2) != 0 ? 1 : 0;
                    break;
                case 2:
                    ucPromptResponseEcho = (ucEcho & 4) != 0 ? 1 : 0;
                    break;
                case 3:
                    ucPromptResponseEcho = (ucEcho & 8) != 0 ? 1 : 0;
                    break;
                case 4:
                    ucPromptResponseEcho = (ucEcho & 16) != 0 ? 1 : 0;
                    break;
                case 5:
                    ucPromptResponseEcho = (ucEcho & 32) != 0 ? 1 : 0;
                    break;
                case 6:
                    ucPromptResponseEcho = (ucEcho & 64) != 0 ? 1 : 0;
                    break;
                case 7:
                    ucPromptResponseEcho = (ucEcho & 128) != 0 ? 1 : 0;
                    break;
                default:
                    ucPromptResponseEcho = 0;
                    break;
            }

            print((char *)ucRcvDataMemoryTmp);
            do ++ucRcvDataMemoryTmp; while (ucRcvDataMemoryTmp[0] != 0);
            GetDataFromKeyboard(ucPromptStringTmp, 512, ucPromptResponseEcho);
            print("\r\n");
            uiGetSize += strlen((char *)ucPromptStringTmp) + 1;
            do ++ucPromptStringTmp; while (ucPromptStringTmp[0] != 0);
            ucPromptStringTmp += 2;
            ucPromptStringTmp[0] = 0;
            --ucPrompts;
            ++ucPrompts2;
        }

        ++uiGetSize;
        sprintf(chTextLine, "Interactive login, %u prompt(s) answered...\r\n", ucPrompts2);
        print(chTextLine);

        ucChallengeData[0] = ucPrompts2;
        memcpy(&ucChallengeData[1], ucPromptString, uiGetSize);
        ++uiGetSize;
        ucRet = Respond(ucConnNumber, ucChallengeData, uiGetSize);
        if (ucRet != ERR_OK)
            return ucRet;

        ucState = 0;
        ConnState(ucConnNumber, &ucState);
        if (ucState != 0x05)
            break;
    }
    while (1);

    return ERR_OK;
}

static unsigned char SendFile (unsigned char ucConnNumber,
                               unsigned char *lpLocal,
                               unsigned char *lpRemote)
{
    int iFile;
    unsigned long uiSize;
    unsigned long uiSent;
    unsigned int uiChunk;
    unsigned int uiRead;
    unsigned int uiOffset;
    unsigned int uiWritten;
    unsigned char ucRet;
    unsigned char ucFailed;
    unsigned char ucCancelled;
    char numSize[12];
    char numSent[12];

    chErrMsg[0] = 0;
    ucFailed = 0;
    ucCancelled = 0;

    if (strlen((char *)lpRemote) + 11 > sizeof(ucScpParamBlock))
    {
        ClearStatusLine();
        print("Remote path too long\r\n");
        return 1;
    }

    iFile = Open((char *)lpLocal, O_RDONLY);
    if (iFile == -1)
    {
        ClearStatusLine();
        print("Error opening local file\r\n");
        return 1;
    }

    if (!GetLocalFileSize(iFile, &uiSize))
    {
        Close(iFile);
        ClearStatusLine();
        print("Error getting local file size\r\n");
        return 1;
    }
    Close(iFile);

    iFile = Open((char *)lpLocal, O_RDONLY);
    if (iFile == -1)
    {
        ClearStatusLine();
        print("Error reopening local file\r\n");
        return 1;
    }

    memset(ucScpParamBlock, 0, 10);
    ucScpParamBlock[0] = (unsigned char)(uiSize & 0xff);
    ucScpParamBlock[1] = (unsigned char)((uiSize >> 8) & 0xff);
    ucScpParamBlock[2] = (unsigned char)((uiSize >> 16) & 0xff);
    ucScpParamBlock[3] = (unsigned char)((uiSize >> 24) & 0xff);
    ucScpParamBlock[4] = 0;
    ucScpParamBlock[5] = 0;
    ucScpParamBlock[6] = 0;
    ucScpParamBlock[7] = 0;
    ucScpParamBlock[8] = 0; // default remote permission mode
    ucScpParamBlock[9] = 0;
    strcpy((char *)&ucScpParamBlock[10], (char *)lpRemote);

    ucRet = ScpOpen(ucConnNumber, 0, ucScpParamBlock);
    if (ucRet != ERR_OK)
    {
        Close(iFile);
        FormatScpError("opening remote file", ucRet, chErrMsg);
        ClearStatusLine();
        print(chErrMsg);
        return 1;
    }

    FormatULong(uiSize, numSize);
    sprintf(chTextLine, "Sending %s to %s (%s bytes)\r\n",
            lpLocal, lpRemote, numSize);
    print(chTextLine);

    uiLastProgress = uiJiffy;
    ucSpinnerIdx = 0;
    strcpy(chProgressVerb, "Sent");
    uiSent = 0;

    while (uiSent < uiSize)
    {
        if (Inkey() == 0x1b)
        {
            ucCancelled = 1;
            break;
        }

        uiChunk = uiScpMaxData;
        if (uiChunk > sizeof(ucTransferBuffer))
            uiChunk = sizeof(ucTransferBuffer);
        if ((uiSize - uiSent) < (unsigned long)uiChunk)
            uiChunk = (unsigned int)(uiSize - uiSent);

        uiRead = MyRead(iFile, ucTransferBuffer, uiChunk);
        if (uiRead == 0)
        {
            strcpy(chErrMsg, "Error reading local file\r\n");
            ucFailed = 1;
            break;
        }
        if (uiRead > uiChunk)
            uiRead = uiChunk;

        uiOffset = 0;
        while (uiOffset < uiRead)
        {
            if (Inkey() == 0x1b)
            {
                ucCancelled = 1;
                break;
            }

            ucRet = ScpWrite(ucConnNumber, ucTransferBuffer + uiOffset,
                             uiRead - uiOffset, &uiWritten);
            if (ucRet == ERR_OK)
            {
                if (uiWritten == 0)
                {
                    UpdateProgress(uiSent, uiSize);
                    Breath();
                }
                else
                {
                    if (uiWritten > (uiRead - uiOffset))
                        uiWritten = uiRead - uiOffset;
                    uiOffset += uiWritten;
                    uiSent += uiWritten;
                    UpdateProgress(uiSent, uiSize);
                }
            }
            else if (ucRet == ERR_NO_DATA || ucRet == ERR_BUFFER)
            {
                UpdateProgress(uiSent, uiSize);
                Breath();
            }
            else
            {
                FormatScpError("writing remote file", ucRet, chErrMsg);
                ucFailed = 1;
                break;
            }
        }

        if (ucFailed || ucCancelled)
            break;
    }

    if (!ucFailed && !ucCancelled && uiSent != uiSize)
    {
        strcpy(chErrMsg, "Local file changed during transfer\r\n");
        ucFailed = 1;
    }

    Close(iFile);

    if (!ucFailed && !ucCancelled)
    {
        ucRet = ScpClose(ucConnNumber);
        if (ucRet != ERR_OK)
        {
            FormatScpError("closing remote file", ucRet, chErrMsg);
            ucFailed = 1;
        }
    }
    else
    {
        (void)ScpClose(ucConnNumber);
    }

    ClearStatusLine();

    if (ucCancelled)
    {
        print("Transfer cancelled.\r\n");
        return 1;
    }
    if (ucFailed)
    {
        print(chErrMsg);
        return 1;
    }

    FormatULong(uiSent, numSent);
    sprintf(chTextLine, "Done: %s bytes sent.\r\n", numSent);
    print(chTextLine);
    return 0;
}

static unsigned char ReceiveFile (unsigned char ucConnNumber,
                                  unsigned char *lpLocal,
                                  unsigned char *lpRemote)
{
    int iFile;
    unsigned long uiSize;
    unsigned long uiReceived;
    unsigned int uiChunk;
    unsigned int uiGot;
    unsigned char ucRet;
    unsigned char ucFailed;
    unsigned char ucCancelled;
    char numSize[12];
    char numReceived[12];

    chErrMsg[0] = 0;
    ucFailed = 0;
    ucCancelled = 0;

    if (strlen((char *)lpRemote) + 11 > sizeof(ucScpParamBlock))
    {
        ClearStatusLine();
        print("Remote path too long\r\n");
        return 1;
    }

    memset(ucScpParamBlock, 0, 10);
    ucScpParamBlock[0] = 0;
    ucScpParamBlock[1] = 0;
    ucScpParamBlock[2] = 0;
    ucScpParamBlock[3] = 0;
    ucScpParamBlock[4] = 0;
    ucScpParamBlock[5] = 0;
    ucScpParamBlock[6] = 0;
    ucScpParamBlock[7] = 0;
    ucScpParamBlock[8] = 0;
    ucScpParamBlock[9] = 0;
    strcpy((char *)&ucScpParamBlock[10], (char *)lpRemote);

    ucRet = ScpOpen(ucConnNumber, 1, ucScpParamBlock);
    if (ucRet != ERR_OK)
    {
        FormatScpError("opening remote file", ucRet, chErrMsg);
        ClearStatusLine();
        print(chErrMsg);
        return 1;
    }

    // Remote size is 64-bit little endian; local MSX-DOS 2 files are 32-bit.
    if (ucScpParamBlock[4] != 0 || ucScpParamBlock[5] != 0 ||
        ucScpParamBlock[6] != 0 || ucScpParamBlock[7] != 0)
    {
        (void)ScpClose(ucConnNumber);
        ClearStatusLine();
        print("Remote file is too large for MSX-DOS\r\n");
        return 1;
    }

    uiSize = ((unsigned long)ucScpParamBlock[0]) |
             (((unsigned long)ucScpParamBlock[1]) << 8) |
             (((unsigned long)ucScpParamBlock[2]) << 16) |
             (((unsigned long)ucScpParamBlock[3]) << 24);

    iFile = Create((char *)lpLocal);
    if (iFile == -1)
    {
        (void)ScpClose(ucConnNumber);
        ClearStatusLine();
        print("Error creating local file\r\n");
        return 1;
    }

    FormatULong(uiSize, numSize);
    sprintf(chTextLine, "Receiving %s to %s (%s bytes)\r\n",
            lpRemote, lpLocal, numSize);
    print(chTextLine);

    uiLastProgress = uiJiffy;
    ucSpinnerIdx = 0;
    strcpy(chProgressVerb, "Recv");
    uiReceived = 0;

    while (1)
    {
        if (Inkey() == 0x1b)
        {
            ucCancelled = 1;
            break;
        }

        uiChunk = uiScpMaxData;
        if (uiChunk > sizeof(ucTransferBuffer))
            uiChunk = sizeof(ucTransferBuffer);

        ucRet = ScpRead(ucConnNumber, ucTransferBuffer, uiChunk, &uiGot);
        if (ucRet == ERR_OK)
        {
            if (uiGot == 0)
                break; // End of file

            if (uiGot > uiChunk)
                uiGot = uiChunk;

            if (Write(iFile, ucTransferBuffer, uiGot) != (int)uiGot)
            {
                strcpy(chErrMsg, "Error writing local file\r\n");
                ucFailed = 1;
                break;
            }
            uiReceived += uiGot;
            UpdateProgress(uiReceived, uiSize);
        }
        else if (ucRet == ERR_NO_DATA)
        {
            UpdateProgress(uiReceived, uiSize);
            Breath();
        }
        else
        {
            FormatScpError("reading remote file", ucRet, chErrMsg);
            ucFailed = 1;
            break;
        }
    }

    if (!ucFailed && !ucCancelled && uiReceived != uiSize)
    {
        strcpy(chErrMsg, "Remote file transfer incomplete\r\n");
        ucFailed = 1;
    }

    Close(iFile);

    if (!ucFailed && !ucCancelled)
    {
        ucRet = ScpClose(ucConnNumber);
        if (ucRet != ERR_OK)
        {
            FormatScpError("closing remote file", ucRet, chErrMsg);
            ucFailed = 1;
        }
    }
    else
    {
        (void)ScpClose(ucConnNumber);
    }

    ClearStatusLine();

    if (ucCancelled)
    {
        print("Transfer cancelled. Partial local file kept.\r\n");
        return 1;
    }
    if (ucFailed)
    {
        print(chErrMsg);
        return 1;
    }

    FormatULong(uiReceived, numReceived);
    sprintf(chTextLine, "Done: %s bytes received.\r\n", numReceived);
    print(chTextLine);
    return 0;
}

int main (char **argv, int argc)
{
    unsigned char ucRet;
    unsigned char ucAction;
    unsigned char ucAnonymous;
    unsigned char ucInteractive;
    unsigned char ucPubKey;
    unsigned char ucHostKeyVerification;
    unsigned char ucConnNumber;

    /* Initialize Fusion-C's DOS version before any file operation.
       The first _iopen path otherwise calls _prep_fcbs with DE still
       holding the DOS version and writes zero into program memory. */
    (void)GetOSVersion();

    if (_os_ver < 2)
    {
        print(ucBanner);
        print("MSX-DOS 2 is required\r\n");
        return 0;
    }

    print(ucBanner);

    if (!IsValidInput(argv, argc, &ucAction, &ucAnonymous, &ucInteractive, &ucPubKey))
    {
        print(ucUsage);
        return 0;
    }

    ucHostKeyVerification = 0;

    if (!InitializeUNAPIS(&ucInteractive, &ucHostKeyVerification, &ucPubKey))
        return 0;

    memset(ucUser, 0, sizeof(ucUser));
    memset(ucPwd, 0, sizeof(ucPwd));

    sprintf(chTextLine, "Will connect to %s:%s\r\n", ucServer, ucPort);
    print(chTextLine);

    if (!ucAnonymous)
    {
        print("Username: ");
        GetDataFromKeyboard(ucUser, sizeof(ucUser), 0);

        if (!ucPubKey && ucInteractive == 0)
        {
            print("Password: ");
            GetDataFromKeyboard(ucPwd, sizeof(ucPwd), 1);
        }
    }

    ucRet = OpenSingleConnection(ucUser, ucPwd, ucServer, ucPort, &ucConnNumber,
                                 ucAnonymous, ucInteractive,
                                 ucHostKeyVerification, ucPubKey);
    if (ucRet == ERR_OK)
    {
        if (ucInteractive != 0)
        {
            ucRet = HandleInteractiveAuth(ucConnNumber);
            if (ucRet != ERR_OK)
            {
                FormatScpError("interactive authentication", ucRet, chErrMsg);
                print(chErrMsg);
            }
        }

        if (ucRet == ERR_OK)
        {
            if (ucAction == 0)
                (void)SendFile(ucConnNumber, ucLocalPath, ucRemotePath);
            else
                (void)ReceiveFile(ucConnNumber, ucLocalPath, ucRemotePath);
        }

        ucRet = CloseConnection(ucConnNumber);
        if (ucRet != ERR_OK)
        {
            sprintf(chTextLine, "Error %u closing SSH connection\r\n", ucRet);
            print(chTextLine);
        }
    }

    return 0;
}
