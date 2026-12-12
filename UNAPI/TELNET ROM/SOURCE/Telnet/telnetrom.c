/*
--
-- telnetrom.c
--   Simple TELNET client using UNAPI for MSX.
--   Revision 2.03
--
-- Copyright (c) 2019 - 2026 Oduvaldo Pavan Junior ( ducasp@gmail.com )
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
-- The ROM version is simplified a lot so it can be run on a cartridge:
--
-- 1. For now, MSX2 or greater only, no MSX1 mode.
-- 2. If using on any cartridge, make sure UNAPI device ROM is in an slot that
--    is initialized first.
-- 3. Very likely you won't be able to use this with UNAPI devices that uses
--    a RAM driver unless you do some vodoo (or I'm dumb and it is possible,
--    who knows? :P), anyway if you need to load a driver in DOS environment
--    you are better off with the DOS version of TELNET
-- 4. Sorry, no file transfers using X or Y modem at this moment
*/
#include "MSX/BIOS/msxbios.h"
#include "targetconfig.h"
#include "applicationsettings.h"
#include "printinterface.h"
#include "inkey.h"
#include "asm.h"
#include "UnapiHelper.h"
#include "msx2ansi.h"
#include "Telnet.h"

unsigned char ucRcvDataMemory[RcvMemorySize];


// This will handle CMD negotiation...
// Basically, the first time host send any command our client will send it
// is willing to send the following information:
// Terminal Type (ANSI if on MSX 2 or better or UNKNOWN if plain text / MSX1)
// Window Size (80x25 if ANSI running or 80x24 / 40x24 if MSX1)
//
// Upon receiving a DO CMD_WINDOW_SIZE, respond with Window Size.
// Upon receiving TTYPE SUB OPTION request, respond accordingly whether dumb
// or ANSI.
//
// Upon receiving WILL ECHO, turn off our ECHO (as host will ECHO), otherwise
// if receiving WONT ECHO or no ECHO negotiation, we will ECHO locally.
// Upon receiving TRANSMIT_BINARY, will just acknowledge if enter was not hit
// as some BBSs send it at start negotiations, but after that, invoke the
// file transfer function automatically (this works only on Synchronet BBSs)
//
// Treat the DO for TTYPE with an WILL to tell that we are ready to send the
// information when requested.
//
// Any other negotiation requested will be replied as:
// Host asking us if we can DO something are replied as WONT do it
// Host telling that it WILL do something, we tell it to DO it
void negotiate(unsigned char* ucBuf)
{
    switch (ucBuf[1])
    {
    case DO:
        switch (ucBuf[2])
        {
        case CMD_WINDOW_SIZE:
            //request of our terminal window size
            TxData(ucConnNumber, ucWindowSize1, sizeof(ucWindowSize1)); //80x25
            break;
            //we are willing to negotiate TTYPE and TERMINAL SPEED
        case CMD_TTYPE:
        case CMD_TRANSMIT_BINARY:
            ucBuf[1] = WILL;
            TxData(ucConnNumber, ucBuf, 3);
            break;
        default:
            ucBuf[1] = WONT;
            TxData(ucConnNumber, ucBuf, 3);
            break;
        }
        break;
    case WILL:
        switch (ucBuf[2])
        {
        case CMD_ECHO:
            //Host is going to echo
            ucEcho = 0;
            ucBuf[1] = DO;
            TxData(ucConnNumber, ucBuf, 3); //Ok host, you can echo, I'm not going to echo
            break;
        case CMD_TRANSMIT_BINARY:
            //Ok, can do it
            ucBuf[1] = DO;
            TxData(ucConnNumber, ucBuf, 3);
            break;
        default:
            ucBuf[1] = DO;
            TxData(ucConnNumber, ucBuf, 3);
            break;
        }
        break;
    case SB:
        if (ucBuf[2] == CMD_TTYPE)
        {
            //requesting Terminal Type list
            TxData(ucConnNumber, ucTTYPE2, sizeof(ucTTYPE2)); //ANSI
        }
        break;
    case WONT:
        if (ucBuf[2] == CMD_ECHO)
            //Host is not going to echo
            ucEcho = 1;
        ucBuf[1] = DONT;
        TxData(ucConnNumber, ucBuf, 3);
        break;
    case DONT:
        ucBuf[1] = WONT;
        TxData(ucConnNumber, ucBuf, 3);
        break;
    }
}

// This function will handle a received buffer from a TELNET connection. If
// there are TELNET commands or sub-commands, it will properly remove and not
// print those, as well try to negotiate it using our negotiate function.
// Also clear double FF's (this is how telnet indicate FF) and replace by a
// single FF.
void ParseTelnetData()
{
    unsigned char* chTmp = ucRcvDataMemory;
    unsigned char* chLimit = chTmp + uiGetSize;
    char chHelpStr[80];

    do
    {        
        switch (ucState)
        {
        case TELNET_IDLE:
            //No command is being built, so is the character IAC?
            if (*chTmp == IAC)
            {
                ucRcvData[0] = *chTmp; //copy to command buffer
                ucState = TELNET_CMD_INPROGRESS; // flag a command or sub is in progress
                ucCmdCounter = 1;
                ++chTmp;
            }
            else
            {
                // Do it until IAC or hit the limit
                for (;(chTmp < chLimit) && (*chTmp != IAC);++chTmp)
                    AnsiPutChar(*chTmp);
            }
            break;
        case TELNET_CMD_INPROGRESS:
            // Get the byte in the proper position
            ucRcvData[ucCmdCounter] = *chTmp;
            // Is it the first byte after IAC? If yes and it is IAC again
            if ((ucCmdCounter == 1) && (*chTmp == IAC))
            {
                ++chTmp; //skip current FF
                ucState = TELNET_IDLE; //CMD finished
                AnsiPutChar(0xff);
            }
            // Is it a two byte command? Just ignore, we do not react to those
            else if ((ucCmdCounter == 1) && (*chTmp <= GA) && (*chTmp >= NOP))
            {
                ++chTmp; //jump the CMD
                ucState = TELNET_IDLE; //CMD finished
            }
            // Is it the first byte after IAC and now indicate a sub option?
            else if ((ucCmdCounter == 1) && (*chTmp == SB))
            {
                //ok, it is a sub option, keep going
                ucState = TELNET_SUB_INPROGRESS; //suboption state update
                ++ucCmdCounter; //cmd size update
                ++chTmp;
            }
            else //ok, nothing special, just data for IAC or SUB
            {
                ++ucCmdCounter;
                ++chTmp;
                if (ucCmdCounter == 3)
                {
                    ucState = TELNET_IDLE; //CMD finished
                    //Negotiate the sub option
                    negotiate(ucRcvData);
                }
            }
            break;
        case TELNET_SUB_INPROGRESS:
            // Get the byte in the proper position
            ucRcvData[ucCmdCounter] = *chTmp;
            // If receive IAC processing sub option, it could be the end of sub option
            if (*chTmp == IAC)//need to wait for IAC /SE
            {
                ucState = TELNET_SUB_WAITEND;
                ++ucCmdCounter; //cmd size update
                ++chTmp;
            }
            else //ok, nothing special, just data for IAC or SUB
            {
                ++ucCmdCounter;
                ++chTmp;
            }
            break;
        case TELNET_SUB_WAITEND:
            // Get the byte in the proper position
            ucRcvData[ucCmdCounter] = *chTmp;
            // is the next byte SE?
            if (*chTmp == SE)
            {
                ++chTmp; //skip SE
                ucState = TELNET_IDLE; //CMD finished
                //Negotiate the sub option
                negotiate(ucRcvData);
            }
            // Was processing sub option, received IAC, but now it is not SE
            else
            {
                //Keep processing sub option, not the end
                ucState = TELNET_SUB_WAITEND;
                ++ucCmdCounter; //cmd state update
                ++chTmp;
            }
            break;
        }
    } while (chTmp < chLimit); //While we have data in the buffer
}

// This is a callback function
// MSX2ANSI will call this function when ESC[6n is received
// And we will send the current cursor position over the connection
// This is crucial for quite a few BBSs terminal window size detection routines
// As well Synchronet BBSs that have avatars that will be misplaced without this
void SendCursorPosition(unsigned int uiCursorPosition) __z88dk_fastcall
{
    unsigned char uchPositionResponse[12];
    unsigned char uchRow, uchColumn;

    uchColumn = uiCursorPosition & 0xff;
    uchRow = (uiCursorPosition >> 8) & 0xff;
    //return cursor position
    sprintf(uchPositionResponse, "\x1b[%u;%uR", uchRow, uchColumn);
    TxData(ucConnNumber, uchPositionResponse, strlen((char*)uchPositionResponse));
}

// ----------------------------------------------------------
//	This is the main function for your C MSX APP!
//
//	Your fun starts here!!!
//	Replace the code below with your art.
#ifdef ANSI_TEST
/*
 * Minimal ROM test entry point.
 *
 * Build with -DANSI_TEST to bypass UNAPI/network startup and dump a fixed
 * set of strings. Useful for checking parser state, palette/colour handling,
 * character-cell rendering and the sprite cursor without a UNAPI device.
 */
void main(void)
{
    unsigned char i;

    EnableBlink(1);
    AnsiInit();

    AnsiPrint("\x1b[2J\x1b[H");
    AnsiPrint("\x1b[31m> MSX UNAPI TELNET ROM Client v2.03 <\x1b[0m\r\n");
    AnsiPrint(" (c) 2026 Oduvaldo Pavan Junior - ducasp@gmail.com\r\n\r\n");

    AnsiPrint("Ruler:\r\n");
    AnsiPrint("|.........|.........|.........|.........|.........|.........|.........|.........|\r\n");
    AnsiPrint("01234567890123456789012345678901234567890123456789012345678901234567890123456789\r\n\r\n");

    AnsiPrint("Banner again:\r\n");
    AnsiPrint("> MSX UNAPI TELNET ROM Client v2.03 <\r\n");
    AnsiPrint(" (c) 2026 Oduvaldo Pavan Junior - ducasp@gmail.com\r\n\r\n");

    AnsiPrint("Spaces between words:\r\n");
    AnsiPrint("one two three four five six seven eight nine ten\r\n");
    AnsiPrint("> MSX UNAPI TELNET ROM Client v2.03 <\r\n\r\n");

    AnsiPrint("Space field: [");
    for (i = 0; i < 78; ++i)
    {
        AnsiPutChar(' ');
    }
    AnsiPrint("]\r\n");

    AnsiPrint("Alternating: [");
    for (i = 0; i < 39; ++i)
    {
        AnsiPutChar(' ');
        AnsiPutChar('X');
    }
    AnsiPrint("]\r\n\r\n");

    AnsiPrint("Colours:\r\n");
    AnsiPrint("\x1b[31mRED\x1b[0m \x1b[32mGREEN\x1b[0m \x1b[33mYELLOW\x1b[0m \x1b[34mBLUE\x1b[0m \x1b[35mMAGENTA\x1b[0m \x1b[36mCYAN\x1b[0m \x1b[37mWHITE\x1b[0m\r\n");
    AnsiPrint("\x1b[91mBRED\x1b[0m \x1b[92mBGREEN\x1b[0m \x1b[93mBYELLOW\x1b[0m \x1b[94mBBLUE\x1b[0m \x1b[95mBMAGENTA\x1b[0m \x1b[96mBCYAN\x1b[0m \x1b[97mBWHITE\x1b[0m\r\n");
    AnsiPrint("\x1b[41m  \x1b[42m  \x1b[43m  \x1b[44m  \x1b[45m  \x1b[46m  \x1b[47m  \x1b[0m\r\n\r\n");

    AnsiPrint("Attributes:\r\n");
    AnsiPrint("\x1b[1mBOLD\x1b[22m \x1b[7mREVERSE\x1b[27m \x1b[5mBLINK5\x1b[25m \x1b[6mBLINK6\x1b[25m\r\n\r\n");

    AnsiPrint("ASCII 0x20-0x7E:\r\n");
    for (i = 0x20; i < 0x7F; ++i)
    {
        AnsiPutChar(i);
    }
    AnsiPrint("\r\n\r\nACS G0 (expect box):\r\n");
    AnsiPrint("\x1b(0lqqqqqqqk\r\nx       x\r\nmqqqqqqqj\x1b(B\r\n");
    AnsiPrint("After ESC(B: lqqqk x mqqqj\r\n\r\nACS G1 (expect box):\r\n");
    AnsiPrint("\x1b(B\x1b)0\x0elqqqqqqqk\x0f\r\n\x0ex       x\x0f\r\n\x0emqqqqqqqj\x0f\r\n\x1b)B");
    AnsiPrint("After ESC)B, low glyphs: \x0e \x0f\r\n\r\n");

    AnsiPrint("\x1b[2J\x1b[H");
    AnsiPrint("SGR 11 -> ACS ON (expect box):\r\n");
    AnsiPrint("\x1b[11mlqqqqqqqk\r\nx       x\r\nmqqqqqqqj\x1b[10m\r\n");
    AnsiPrint("After SGR 10 (expect letters): lqqqk x mqqqj\r\n\r\n");
    AnsiPrint("SGR 0;10 -> reset attributes then ACS OFF:\r\n");
    AnsiPrint("\x1b[31;1;11mlqqqqqqqk\r\nx       x\r\nmqqqqqqqj\x1b[0;10m\r\n");
    AnsiPrint("After SGR 0;10: lqqqk x mqqqj\r\n\r\nDone ACS tests. Press any key for ESC M test...\r\n");
    while (Inkey() == 0);

    AnsiPrint("\x1b[2J\x1b[H");
    AnsiPrint("T18RI ROM - ESC M REVERSE INDEX\r\n");
    AnsiPrint("\x1b[3;1H\x1b[33mROW3_BEFORE_SCROLL\x1b[0m");
    AnsiPrint("\x1b[1;1H\x1bM");
    AnsiPrint("\x1b[37mTOP_SCROLL_OK\x1b[0m");
    AnsiPrint("\x1b[10;1H\x1b[33mROW10_BEFORE_UP\x1b[0m");
    AnsiPrint("\x1b[10;1H\x1bM");
    AnsiPrint("\x1b[37mUP_ROW9_OK\x1b[0m");
    AnsiPrint("\x1b[20;1H\x1b[37mPASS IF ROW3 MOVED TO ROW4, TOP IS ROW1, UP IS ROW9.\x1b[0m");
    AnsiPrint("\r\n\r\nPress any key for deferred wrap test...");
    while (Inkey() == 0);

    AnsiPrint("\x1b[2J\x1b[H");
    AnsiPrint("T18WRAP ROM - DEFERRED WRAP DEFAULT\r\n");
    AnsiPrint("\x1b[23;1H\x1b[33mMARKER BELOW MUST BE ROW 24\x1b[0m");
    AnsiPrint("\x1b[24;1H\x1b[33mROW24_MARKER\x1b[0m");
    AnsiPrint("\x1b[25;1H");
    for (i = 0; i < 80; ++i)
        AnsiPutChar('A');

    while (1);
}
#else
// Sends a key typed by the user, echoing it if local echo is on
void SendKey(unsigned char ucKey, unsigned char ucUseCrLf)
{
    if (ucKey == 13) // enter/CR ?
    {
        if (ucUseCrLf)
            TxData(ucConnNumber, (unsigned char*)ucCrLf, 2);
        else
            TxByte(ucConnNumber, ucKey);
    }
    else if ((ucKey == 9)&&(!(ucMT6 & 0x01))) // SHIFT+TAB?
    {
        if (ucProfile == PROFILE_LINUX)
            TxData(ucConnNumber, (unsigned char*)ucKey_ShiftTabLinux, 2);
        else
            TxData(ucConnNumber, (unsigned char*)ucKey_ShiftTab, 3);
    }
    else if ((ucKey == 8)&&(ucProfile == PROFILE_LINUX)) // Backspace in TERM=linux
        TxByte(ucConnNumber, 0x7f);
    else if ((ucKey == 30)&&(!(ucMT7 & 0x40))) // SELECT+UP: Page Up
    {
        if (ucProfile == PROFILE_ANSI)
            TxData(ucConnNumber, (unsigned char*)ucKey_PgUpAnsi, 3);
        else
            TxData(ucConnNumber, (unsigned char*)ucKey_PgUp, 4);
    }
    else if ((ucKey == 31)&&(!(ucMT7 & 0x40))) // SELECT+DOWN: Page Down
    {
        if (ucProfile == PROFILE_ANSI)
            TxData(ucConnNumber, (unsigned char*)ucKey_PgDnAnsi, 3);
        else
            TxData(ucConnNumber, (unsigned char*)ucKey_PgDn, 4);
    }
    else if ((ucKey == 24)&&(!(ucMT7 & 0x40))&&(ucMT6 & 0x02)) // SELECT alone
        return; // consume SELECT, do not send it as CTRL+X
    else if (ucKey == 28) // right?
        TxData(ucConnNumber, ucCursor_Forward, 3);
    else if (ucKey == 29) // left?
        TxData(ucConnNumber, ucCursor_Backward, 3);
    else if (ucKey == 30) // up?
        TxData(ucConnNumber, ucCursor_Up, 3);
    else if (ucKey == 31) // down?
        TxData(ucConnNumber, ucCursor_Down, 3);
    else if ((ucKey == 12)&&(!(ucMT8 & 0x02))) // SHIFT+HOME: BIOS sends 0x0C
    {
        if (ucProfile == PROFILE_ANSI)
            TxData(ucConnNumber, (unsigned char*)ucKey_EndAnsi, 3);
        else if (ucProfile == PROFILE_XTERM)
            TxData(ucConnNumber, (unsigned char*)ucKey_EndXterm, 3);
        else
            TxData(ucConnNumber, (unsigned char*)ucKey_End, 4);
        return; // do not echo 0x0C locally as form feed
    }
    // HOME and INS give the same codes as CTRL+K and CTRL+R. Send them as
    // CTRL+K/R only if CTRL is down and HOME/INS isn't: if a key was let go
    // before we got here, a lost CTRL+K is safer than HOME cutting a line in nano
    else if ((ucKey == 11)&&((ucMT6 & 0x02)||(!(ucMT8 & 0x02)))) // HOME?
    {
        if (ucProfile == PROFILE_ANSI)
            TxData(ucConnNumber, (unsigned char*)ucKey_HomeAnsi, 3);
        else if (ucProfile == PROFILE_XTERM)
            TxData(ucConnNumber, (unsigned char*)ucKey_HomeXterm, 3);
        else
            TxData(ucConnNumber, (unsigned char*)ucKey_Home, 4);
    }
    else if ((ucKey == 18)&&((ucMT6 & 0x02)||(!(ucMT8 & 0x04)))) // INS?
    {
        if (ucProfile == PROFILE_ANSI)
            TxData(ucConnNumber, (unsigned char*)ucKey_InsertAnsi, 3);
        else
            TxData(ucConnNumber, (unsigned char*)ucKey_Insert, 4);
    }
    else if (ucKey == 127) // DEL?
    {
        if (ucProfile == PROFILE_ANSI)
            TxByte(ucConnNumber, 0x7f);
        else
            TxData(ucConnNumber, (unsigned char*)ucKey_Delete, 4);
    }
    else
        TxByte(ucConnNumber, ucKey);

    if (ucEcho)
    {
        if (ucKey != 13)
            AnsiPutChar(ucKey);
        else
            AnsiPrint("\r\n");
    }
}

// If the first ucLen bytes of ucKeySeq start with an F-key sequence, returns
// the key number (1-10) and puts the sequence length in *ucSeqLen, otherwise 0
unsigned char MatchFnKey(unsigned char ucLen, unsigned char *ucSeqLen)
{
    unsigned char i, l;

    for (i = 0; i < 10; ++i)
    {
        l = strlen((char*)ucFnKeySeq[i]);
        if ((l <= ucLen) && (!memcmp(ucKeySeq, ucFnKeySeq[i], l)))
        {
            *ucSeqLen = l;
            return i + 1;
        }
    }
    return 0;
}

// Switches the terminal profile. LINUX uses deferred wrap and custom tabs;
// the BBS ANSI/XTERM profiles keep immediate wrap and fixed 8-column tabs.
void SetProfile(unsigned char ucNewProfile)
{
    ucProfile = ucNewProfile;
    ucWrapMode = (ucNewProfile == PROFILE_LINUX) ? 1 : 0;
    AnsiSetWrapMode(ucWrapMode);
    AnsiSetCustomTabs(ucNewProfile == PROFILE_LINUX);
}

// Sends F1-F5 using the active profile's sequences
void SendProfileFnKey(unsigned char ucKey)
{
    if (ucProfile == PROFILE_LINUX)
    {
        TxData(ucConnNumber, (unsigned char*)"\x1b[[", 3);
        TxByte(ucConnNumber, 'A' + ucKey - 1);
    }
    else if ((ucProfile == PROFILE_XTERM) && (ucKey <= 4))
    {
        TxData(ucConnNumber, (unsigned char*)"\x1bO", 2);
        TxByte(ucConnNumber, 'P' + ucKey - 1);
    }
    else if (ucKey == 5)
        TxData(ucConnNumber, (unsigned char*)"\x1b[15~", 5);
    else
    {
        TxData(ucConnNumber, (unsigned char*)"\x1b[1", 3);
        TxByte(ucConnNumber, '0' + ucKey);
        TxByte(ucConnNumber, '~');
    }
}

// Sends the Linux shell setup line for the LINUX profile
void SendLinuxSetup(void)
{
    TxData(ucConnNumber, (unsigned char*)ucLinuxSetup, sizeof(ucLinuxSetup) - 1);
}

void main(void) {
    char ucTxData = 0; //where our key inputs go
    unsigned char ucRet; //return of functions
    unsigned char ucServer[128]; //will hold the name of the server we will connect
    unsigned char ucPort[6]; //will hold the port that the server accepts connections
    unsigned char ucAliveConnCount = 0; //when this is 0, check if connection is alive
    char chTextLine[128];
    unsigned char* ucFnkStr = (unsigned char*)0xF87F;
    unsigned char ucF5Exit = 0;
    unsigned char ucUseCrLf = 0;
    unsigned char ucFnLock = 0; //a CTRL+F-key command ran: ignore F-keys until all are released
    unsigned char ucKeyLen, ucSeqLen, ucFnKey, i;
    unsigned char ucOption = 0;
    unsigned char ucDataPosition = 0;

	if (ucMSXVer > 0)
	{
        strcpy(ucCursor_Up, "\x1b[A");
        strcpy(ucCursor_Down, "\x1b[B");
        strcpy(ucCursor_Forward, "\x1b[C");
        strcpy(ucCursor_Backward, "\x1b[D");
        // Telnet Protocol Flags
        // Flag that indicates that a SUB OPTION reception is in progress
        ucState = TELNET_IDLE;
        //no bytes received yet
        uiGetSize = 0;
        // If server do not negotiate, we will echo
        ucEcho = 1;

        // F-keys send Linux console sequences (16 bytes per key, zero-padded)
        memset(ucFnkStr, '\0', 160);
        for (i = 0; i < 10; ++i)
            strcpy((char*)(ucFnkStr + i * 16), ucFnKeySeq[i]);
        EnableBlink(1);
        AnsiInit();
        AnsiCallBack((unsigned int)SendCursorPosition);
        // BBS ANSI is the default for TELNET
        SetProfile(PROFILE_ANSI);
        if (!InitializeTCPIP())
        {
            AnsiPrint("Failure initializing UNAPI implementation!");
            while (1);
        }

        do
        {
            // Clear keys
            while (Inkey() != 0);

            AnsiPrint(ucSWInfoANSI);  

            AnsiPrint(ucOptionMenu);

            do
            {
                ucOption = Inkey();
            } while (ucOption != '1' && ucOption != '2' && ucOption != '3' && ucOption != '4');

            switch (ucOption)
            {
                case '1':
                    strcpy(ucServer, "bbs.hispamsx.org");
                    strcpy(ucPort, "23");
                    break;
                case '2':
                    strcpy(ucServer, "sotanomsxbbs.org");
                    strcpy(ucPort, "23");
                    break;
                case '3':
                    strcpy(ucServer, "tbrasilis.ddns.net");
                    strcpy(ucPort, "23000");
                    break;
                default:
                    // If here, manual entry
                    AnsiPrint("Server Name or IP address: ");
                    ucDataPosition = 0;
                    do
                    { 
                        ucOption = Inkey();
                        if (ucOption > 31 && ucOption < 127)
                        {
                            AnsiPutChar(ucOption);
                            ucServer[ucDataPosition] = ucOption;
                            ++ucDataPosition;
                            if (ucDataPosition == 127)
                            {
                                ucServer[ucDataPosition] = 0x00;
                                break;
                            }
                        } 
                        else if (ucOption != 0)
                        {
                            switch (ucOption)
                            {
                                case 13:
                                    ucServer[ucDataPosition] = 0x00;
                                    break;
                                case 8:
                                    if (ucDataPosition > 0)
                                    {
                                        --ucDataPosition;
                                        AnsiPrint("\x08 \x08");
                                    }
                                    break;
                            }
                        }
                    } while (ucOption != 13 || ucDataPosition == 0);

                    AnsiPrint("\r\nPort (only numbers, up to 5 digits, default is 23): ");
                    ucDataPosition = 0;
                    do
                    {
                        ucOption = Inkey();
                        if (ucOption > 47 && ucOption < 58)
                        {
                            AnsiPutChar(ucOption);
                            ucPort[ucDataPosition] = ucOption;
                            ++ucDataPosition;
                            if (ucDataPosition == 5)
                            {
                                ucPort[ucDataPosition] = 0x00;
                                break;
                            }
                        }
                        else if (ucOption != 0)
                        {
                            switch (ucOption)
                            {
                            case 13:
                                ucPort[ucDataPosition] = 0x00;
                                break;
                            case 8:
                                if (ucDataPosition > 0)
                                {
                                    --ucDataPosition;
                                    AnsiPrint("\x08 \x08");
                                }
                                break;
                            }
                        }
                    } while (ucOption != 13 || ucDataPosition == 0);
                    AnsiPrint(ucCrLf);
                    break;
            }                    

            // Clear keys
            while (Inkey() != 0);

            sprintf(chTextLine, "Connecting to server: %s:%s \r\n", ucServer, ucPort);
            AnsiPrint(chTextLine);

            // Open TCP connection to server/port
            ucRet = OpenSingleConnection(ucServer, ucPort, &ucConnNumber);

            if (ucRet == ERR_OK)
            {
                // Ok, we are connected, now we stay looping into this state
                // machine until key assigned to exit is pressed
                do
                {
                    //ok, after 255 loops w/o data, we check for connection state, and this is the counter of loops
                    ++ucAliveConnCount;
                    //UNAPI Breathing just in case adapter need it
                    Breath();

                    // Unlock CTRL+F-key commands once F1-F5 are all released
                    if ((ucFnLock)&&((ucMT6&0xE0)==0xE0)&&((ucMT7&0x03)==0x03))
                        ucFnLock = 0;

                    ucTxData = Inkey();
                    // A key has been hit?
                    if (ucTxData == 0x1b)
                    {
                        // The BIOS puts an F-key's whole sequence (FNKSTR) in the key
                        // buffer in one go, so if this ESC came from an F-key the rest is there
                        ucKeySeq[0] = ucTxData;
                        ucKeyLen = 1;
                        while ((ucKeyLen < sizeof(ucKeySeq))&&(ucTxData = Inkey()))
                            ucKeySeq[ucKeyLen++] = ucTxData;
                        ucFnKey = MatchFnKey(ucKeyLen, &ucSeqLen);
                        if (!ucFnKey)
                            ucSeqLen = 0;
                        else if (ucMT6 & 0x02) //F-key without CTRL
                        {
                            if (ucFnKey <= 5)
                                SendProfileFnKey(ucFnKey);
                            else
                                TxData(ucConnNumber, ucKeySeq, ucSeqLen);
                        }
                        else if (!ucFnLock) //CTRL+F-key: TELNET's own commands
                        {
                            ucFnLock = 1;
                            if (ucFnKey == 2) //CTRL+F2: Change Echo
                                ucEcho = !ucEcho;
                            else if (ucFnKey == 3) //CTRL+F3: Change Cr / CrLf
                                ucUseCrLf = !ucUseCrLf;
                            else if (ucFnKey == 4) //CTRL+F4: Toggle deferred/immediate wrap
                            {
                                ucWrapMode = !ucWrapMode;
                                AnsiSetWrapMode(ucWrapMode);
                            }
                            else if (ucFnKey == 5) //CTRL+F5: Exit
                            {
                                ucF5Exit = 1;
                                break;
                            }
                            else if (ucFnKey == 6) //CTRL+SHIFT+F1: F11
                                TxData(ucConnNumber, (unsigned char*)ucKey_F11, 5);
                            else if (ucFnKey == 7) //CTRL+SHIFT+F2: F12
                                TxData(ucConnNumber, (unsigned char*)ucKey_F12, 5);
                            else if (ucFnKey == 8) //CTRL+SHIFT+F3: BBS ANSI
                                SetProfile(PROFILE_ANSI);
                            else if (ucFnKey == 9) //CTRL+SHIFT+F4: BBS XTERM
                                SetProfile(PROFILE_XTERM);
                            else if (ucFnKey == 10) //CTRL+SHIFT+F5: LINUX / setup
                            {
                                if (ucProfile == PROFILE_LINUX)
                                    SendLinuxSetup();
                                else
                                    SetProfile(PROFILE_LINUX);
                            }
                        }
                        // Not an F-key sequence (or keys typed after one): send as typed
                        for (i = ucSeqLen; i < ucKeyLen; ++i)
                            SendKey(ucKeySeq[i], ucUseCrLf);
                    }
                    else if (ucTxData)
                        SendKey(ucTxData, ucUseCrLf);

                    // Is there DATA?
                    uiGetSize = RcvMemorySize;
                    if (RXData(ucConnNumber, ucRcvDataMemory, &uiGetSize, 0))
                    {
                        //Data received?
                        if (uiGetSize)
                        {
                            //Warn we are going to print a whole buffer
                            AnsiStartBuffer();
                            //Parse it and do what is needed, including printing it
                            ParseTelnetData();
                            //Buffer Processing finished
                            AnsiEndBuffer();
                            //zero the connection alive count, no need to check while we are receiving data
                            ucAliveConnCount = 1;
                        }
                    }

                    //Have we done 255 loops w/o receiving data?
                    if (!ucAliveConnCount)
                    {
                        //Check if connection still is alive
                        if (!IsConnected(ucConnNumber))
                            break;
                    }
                } while (1);


                if (ucF5Exit) //CTRL+F5 pressed?
                    AnsiPrint("Closing connection...\r\n"); //Yes, so we are closing
                else
                    AnsiPrint("Connection closed on the other end...\r\n"); //No, so we will try to close after the other end closed
                ucRet = CloseConnection(ucConnNumber);

                if (ucRet != 0)
                {
                    sprintf(chTextLine, "Error %u closing connection.\r\n", ucRet);
                    AnsiPrint(chTextLine);
                }
            }
            else
            {
                sprintf(chTextLine, "Error %u connecting to server: %s:%s\r\n", ucRet, ucServer, ucPort);
                AnsiPrint(chTextLine);
            }

            AnsiPrint("\r\nPress any key to return to main menu...");
            while (Inkey() == 0);
            AnsiPrint("\x1b[2J");
        }
        while (1);

	}
	else
		print("MSX1 Not supported, need at least a MSX2 or greater, sorry!\0");

	while (1);
}
#endif

