/*
--
-- UnapiHelper.c
--   UNAPI abstraction functions for the MSX SCP client.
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../fusion-c/header/msx_fusion.h"
#include "../../fusion-c/header/io.h"
#include "../../fusion-c/header/asm.h"
#include "UnapiHelper.h"
#include "print.h"

unapi_code_block helperCodeBlock, helperCodeBlockTCP;
Z80_registers helperRegs;
char chHelperString[256];
unsigned int uiScpMaxData = 2048;

// All UNAPI buffers must stay outside page 1 (0x4000-0x7FFF).
// Keep this buffer in page 2, below the MSX-DOS 2 stack region.
__at 0x8900 unsigned char ucSshOpenParamBlock[1024];

unsigned char InitializeUNAPIS (unsigned char *ucInteractiveAuth,
                                unsigned char *ucHostKeyVerification,
                                unsigned char *ucPubKeyAuth)
{
    unsigned char btReadChar;
    unsigned char btVersionMain;
    unsigned char btVersionSec;
    unsigned char btSpecMain;
    unsigned char btSpecSec;
    unsigned int uiNameAddress;
    unsigned char ucCapH;
    int i;

#ifdef UNAPIHELPER_VERBOSE
    print("Looking for SSH UNAPI Implementations...\r\n");
#endif

    i = UnapiGetCount("SSH");
    if (i == 0)
    {
        print("Error, no SSH UNAPI found...\r\n");
        return 0;
    }

    UnapiBuildCodeBlock(NULL, 1, &helperCodeBlock);

#ifdef UNAPIHELPER_VERBOSE
    print("Implementation name: ");
#endif
    UnapiCall(&helperCodeBlock, UNAPI_GET_INFO, &helperRegs, REGS_NONE, REGS_MAIN);
    btVersionMain = helperRegs.Bytes.B;
    btVersionSec = helperRegs.Bytes.C;
    btSpecMain = helperRegs.Bytes.D;
    btSpecSec = helperRegs.Bytes.E;
    uiNameAddress = helperRegs.UWords.HL;

    while (1)
    {
        btReadChar = UnapiRead(&helperCodeBlock, uiNameAddress);
        if (btReadChar == 0)
            break;
#ifdef UNAPIHELPER_VERBOSE
        printChar(btReadChar);
#endif
        uiNameAddress++;
    }
#ifdef UNAPIHELPER_VERBOSE
    sprintf(chHelperString, " v%u.%u (API spec %u.%u)\r\n",
            btVersionMain, btVersionSec, btSpecMain, btSpecSec);
    print(chHelperString);
#endif

#ifdef UNAPIHELPER_VERBOSE
    print("Looking for TCP/IP UNAPI Implementations...\r\n");
#endif

    i = UnapiGetCount("TCP/IP");
    if (i == 0)
    {
        print("Error, no TCP/IP UNAPI found...\r\n");
        return 0;
    }

    UnapiBuildCodeBlock(NULL, 1, &helperCodeBlockTCP);

#ifdef UNAPIHELPER_VERBOSE
    print("Implementation name: ");
#endif
    UnapiCall(&helperCodeBlockTCP, UNAPI_GET_INFO, &helperRegs, REGS_NONE, REGS_MAIN);
    btVersionMain = helperRegs.Bytes.B;
    btVersionSec = helperRegs.Bytes.C;
    btSpecMain = helperRegs.Bytes.D;
    btSpecSec = helperRegs.Bytes.E;
    uiNameAddress = helperRegs.UWords.HL;

    while (1)
    {
        btReadChar = UnapiRead(&helperCodeBlockTCP, uiNameAddress);
        if (btReadChar == 0)
            break;
#ifdef UNAPIHELPER_VERBOSE
        printChar(btReadChar);
#endif
        uiNameAddress++;
    }
#ifdef UNAPIHELPER_VERBOSE
    sprintf(chHelperString, " v%u.%u (API spec %u.%u)\r\n",
            btVersionMain, btVersionSec, btSpecMain, btSpecSec);
    print(chHelperString);
#endif

    // Read SSH capabilities (block 1)
    helperRegs.Bytes.B = 1;
    UnapiCall(&helperCodeBlock, SSH_GET_CAPAB, &helperRegs, REGS_MAIN, REGS_MAIN);
    if (helperRegs.Bytes.A != ERR_OK)
    {
        print("Error reading SSH capabilities\r\n");
        return 0;
    }

    // SCP capability is bit 2 of L
    if ((helperRegs.Bytes.L & 0x04) == 0)
    {
        print("SCP is not supported by this SSH implementation\r\n");
        return 0;
    }

    uiScpMaxData = helperRegs.UWords.DE;
    if (uiScpMaxData == 0 || uiScpMaxData > 2048)
        uiScpMaxData = 2048;

    ucCapH = helperRegs.Bytes.H;

    // Keyboard-interactive capability is bit 11 (H bit 3)
    if ((ucCapH & 0x08) == 0)
    {
        if (*ucInteractiveAuth)
        {
            print("Keyboard-interactive authentication is not supported by this implementation\r\n");
            return 0;
        }
        *ucInteractiveAuth = 0;
    }

    // Public key capability is bit 10 (H bit 2)
    if (*ucPubKeyAuth)
    {
        if ((ucCapH & 0x04) == 0)
        {
            print("Public key authentication is not supported by this implementation\r\n");
            return 0;
        }

        helperRegs.UWords.DE = 0;
        UnapiCall(&helperCodeBlock, SSH_KEY_INFO, &helperRegs, REGS_MAIN, REGS_MAIN);
        if (helperRegs.Bytes.A != ERR_OK || (helperRegs.Bytes.B & 0x01) == 0)
        {
            print("No key loaded; check your SSH implementation documentation for key management\r\n");
            return 0;
        }
    }

    // Host key verification capability is bit 13 (H bit 5)
    if (ucCapH & 0x20)
        *ucHostKeyVerification = 1;
    else
        *ucHostKeyVerification = 0;

    return 1;
}

unsigned char CloseConnection (unsigned char ucConnNumber)
{
    helperRegs.Bytes.B = ucConnNumber;
    UnapiCall(&helperCodeBlock, SSH_CLOSE, &helperRegs, REGS_MAIN, REGS_MAIN);
    return helperRegs.Bytes.A;
}

void Breath(void)
{
    UnapiCall(&helperCodeBlockTCP, TCPIP_WAIT, &helperRegs, REGS_NONE, REGS_NONE);
}

unsigned char ResolveDNS(unsigned char *uchHostString, unsigned char *ucIP)
{
#ifdef UNAPIHELPER_VERBOSE
    sprintf(chHelperString, "Resolving host (%s)...\r\n", uchHostString);
    print(chHelperString);
#endif

    helperRegs.UWords.HL = (unsigned int)uchHostString;
    helperRegs.Bytes.B = 0;
    UnapiCall(&helperCodeBlockTCP, TCPIP_DNS_Q, &helperRegs, REGS_MAIN, REGS_MAIN);
    if (helperRegs.Bytes.A != ERR_OK)
    {
        if (helperRegs.Bytes.A == ERR_NO_NETWORK)
            print("No network connection available\r\n");
        else if (helperRegs.Bytes.A == ERR_NO_DNS)
            print("There are no DNS servers configured\r\n");
        else if (helperRegs.Bytes.A == ERR_NOT_IMP)
            print("This TCP/IP implementation does not support DNS\r\nSpecify an IP address instead\r\n");
        else
        {
            sprintf(chHelperString, "Error %u resolving host name\r\n", helperRegs.Bytes.A);
            print(chHelperString);
        }
        return helperRegs.Bytes.A;
    }

    do
    {
        Breath();
        helperRegs.Bytes.B = 0;
        UnapiCall(&helperCodeBlockTCP, TCPIP_DNS_S, &helperRegs, REGS_MAIN, REGS_MAIN);
    }
    while (helperRegs.Bytes.A == ERR_OK && helperRegs.Bytes.B == 1);

    if (helperRegs.Bytes.A != ERR_OK)
    {
        if (helperRegs.Bytes.B == 2)
            print("DNS server failure\r\n");
        else if (helperRegs.Bytes.B == 3)
            print("Unknown host name\r\n");
        else if (helperRegs.Bytes.B == 5)
            print("DNS server refused the query\r\n");
        else if (helperRegs.Bytes.B == 16 || helperRegs.Bytes.B == 17)
            print("DNS server did not reply\r\n");
        else if (helperRegs.Bytes.B == 19)
            print("No network connection available\r\n");
        else if (helperRegs.Bytes.B == 0)
            print("DNS query failed\r\n");
        else
        {
            sprintf(chHelperString, "Unknown DNS error %u\r\n", helperRegs.Bytes.B);
            print(chHelperString);
        }
    }
    else
    {
        ucIP[0] = helperRegs.Bytes.L;
        ucIP[1] = helperRegs.Bytes.H;
        ucIP[2] = helperRegs.Bytes.E;
        ucIP[3] = helperRegs.Bytes.D;
    }

    return helperRegs.Bytes.A;
}

unsigned char OpenSingleConnection (unsigned char *username,
                                    unsigned char *password,
                                    unsigned char *uchHost,
                                    unsigned char *uchPort,
                                    unsigned char *uchConn,
                                    unsigned char ucAnonymous,
                                    unsigned char ucInteractive,
                                    unsigned char ucHostKeyVerification,
                                    unsigned char ucPubKey)
{
    unsigned char uchRet;
    unsigned char uchIP[4];
    unsigned int iPort;
    unsigned char ucConnTmp;
    unsigned char ucTmp;
    unsigned char *ucPortPtr;

    iPort = 0;
    ucPortPtr = (unsigned char *)uchPort;
    while (*ucPortPtr >= '0' && *ucPortPtr <= '9')
    {
        iPort = (unsigned int)(iPort * 10U + (unsigned int)(*ucPortPtr - '0'));
        ++ucPortPtr;
    }

    uchRet = ResolveDNS(uchHost, uchIP);
    if (uchRet != ERR_OK)
        return uchRet;

    memset(ucSshOpenParamBlock, 0, sizeof(ucSshOpenParamBlock));

    ucSshOpenParamBlock[0] = uchIP[0];
    ucSshOpenParamBlock[1] = uchIP[1];
    ucSshOpenParamBlock[2] = uchIP[2];
    ucSshOpenParamBlock[3] = uchIP[3];
    ucSshOpenParamBlock[4] = (unsigned char)(iPort & 0xff);
    ucSshOpenParamBlock[5] = (unsigned char)((iPort >> 8) & 0xff);
    ucSshOpenParamBlock[6] = 2; // SCP subsystem

    if (ucAnonymous)
    {
        ucSshOpenParamBlock[7] = 2; // Anonymous authentication
    }
    else if (ucPubKey)
    {
        ucSshOpenParamBlock[7] = 1; // Public key authentication
        strcpy((char *)&ucSshOpenParamBlock[8], (char *)username);
    }
    else if (ucInteractive)
    {
        ucSshOpenParamBlock[7] = 4; // Keyboard-interactive authentication
        strcpy((char *)&ucSshOpenParamBlock[8], (char *)username);
    }
    else
    {
        ucSshOpenParamBlock[7] = 0; // Password authentication
        strcpy((char *)&ucSshOpenParamBlock[8], (char *)username);
        strcpy((char *)(&ucSshOpenParamBlock[9 + strlen((char *)username)]),
               (char *)password);
    }

    if (ucHostKeyVerification)
        ucSshOpenParamBlock[7] |= 16;

#ifdef UNAPIHELPER_VERBOSE
    sprintf(chHelperString, "Opening SSH SCP to %u.%u.%u.%u:%u\r\n",
            ucSshOpenParamBlock[0], ucSshOpenParamBlock[1],
            ucSshOpenParamBlock[2], ucSshOpenParamBlock[3], iPort);
    print(chHelperString);
#endif

    helperRegs.UWords.HL = (unsigned int)ucSshOpenParamBlock;
    UnapiCall(&helperCodeBlock, SSH_OPEN, &helperRegs, REGS_MAIN, REGS_MAIN);
    uchRet = helperRegs.Bytes.A;

    if (uchRet == ERR_OK)
    {
        *uchConn = helperRegs.Bytes.B;
    }
    else if (uchRet == SSH_ERR_UNKNOWN_HOST)
    {
        ucConnTmp = helperRegs.Bytes.B;
        print("Never connected to this host, SHA 256 fingerprint:\r\n");
        print((char *)ucSshOpenParamBlock);
        print("\r\nAdd this host to known host and connect (Y/N)? ");

        do
        {
            ucTmp = Inkey();
        }
        while ((ucTmp != 'y') && (ucTmp != 'Y') && (ucTmp != 'n') && (ucTmp != 'N'));

        printChar(ucTmp);
        print("\r\n");

        if ((ucTmp == 'y') || (ucTmp == 'Y'))
        {
            helperRegs.Bytes.B = ucConnTmp;
            UnapiCall(&helperCodeBlock, SSH_ADD_KNOWN_HOST, &helperRegs, REGS_MAIN, REGS_MAIN);
            uchRet = helperRegs.Bytes.A;
            if (uchRet != ERR_OK)
            {
                sprintf(chHelperString, "Error adding known host / opening connection (code %u)\r\n",
                        helperRegs.Bytes.A);
                print(chHelperString);
            }
            else
            {
                *uchConn = ucConnTmp;
            }
        }
        else
        {
            // The connection is still allocated when host key is unknown.
            helperRegs.Bytes.B = ucConnTmp;
            UnapiCall(&helperCodeBlock, SSH_CLOSE, &helperRegs, REGS_MAIN, REGS_MAIN);
            print("Host key not accepted, connection aborted\r\n");
            uchRet = SSH_ERR_UNKNOWN_HOST;
        }
    }
    else if (uchRet == ERR_NO_FREE_CONN)
    {
        print("No free SSH connections available\r\n");
    }
    else if (uchRet == SSH_ERR_PWD)
    {
        print("Authentication failed: password or key not accepted\r\n");
    }
    else if (uchRet == SSH_ERR_INV_KEY)
    {
        print("Authentication failed: invalid key format\r\n");
    }
    else if (uchRet == SSH_ERR_NO_KEY)
    {
        print("No key pair loaded; check your SSH implementation documentation for key management\r\n");
    }
    else if (uchRet == SSH_ERR_NO_RSS)
    {
        print("Not enough memory in the SSH implementation to open a connection\r\n");
    }
    else
    {
        sprintf(chHelperString, "Error %u opening SSH connection\r\n", uchRet);
        print(chHelperString);
    }

    return uchRet;
}

unsigned char ConnState (unsigned char ucConnNumber, unsigned char *ucState)
{
    unsigned char ucRet = 0;

    helperRegs.Bytes.B = ucConnNumber;
    helperRegs.UWords.HL = 0;
    UnapiCall(&helperCodeBlock, SSH_STATE, &helperRegs, REGS_MAIN, REGS_MAIN);

    if (helperRegs.Bytes.A == ERR_OK)
    {
        ucRet = 1;
        *ucState = helperRegs.Bytes.B;
    }
    else
    {
        ucRet = 0;
        *ucState = 4;
    }

    return ucRet;
}

unsigned char GetChallenge (unsigned char ucConnNumber,
                            unsigned char *ucBuffer,
                            unsigned int *uiSize,
                            unsigned char *ucPrompts,
                            unsigned char *ucEco)
{
    unsigned char ucRet = 0;

    helperRegs.Bytes.B = ucConnNumber;
    helperRegs.UWords.DE = (unsigned int)ucBuffer;
    helperRegs.UWords.HL = *uiSize;
    UnapiCall(&helperCodeBlock, SSH_AUTH_GET_CHALLENGE, &helperRegs, REGS_MAIN, REGS_MAIN);

    if (helperRegs.Bytes.A == ERR_OK)
    {
        *uiSize = helperRegs.UWords.BC;
        *ucPrompts = helperRegs.Bytes.H;
        *ucEco = helperRegs.Bytes.L;
    }
    else
        *uiSize = 0;

    return helperRegs.Bytes.A;
}

unsigned char Respond (unsigned char ucConnNumber,
                       unsigned char *lpucData,
                       unsigned int uiDataSize)
{
    helperRegs.UWords.DE = (unsigned int)lpucData;
    helperRegs.UWords.HL = uiDataSize;
    helperRegs.Bytes.B = ucConnNumber;
    UnapiCall(&helperCodeBlock, SSH_AUTH_RESPOND, &helperRegs, REGS_MAIN, REGS_MAIN);
    return helperRegs.Bytes.A;
}

unsigned char ScpOpen (unsigned char ucConnNumber,
                       unsigned char ucReceive,
                       unsigned char *lpParamBlock)
{
    helperRegs.Bytes.B = ucConnNumber;
    helperRegs.Bytes.C = ucReceive ? 1 : 0;
    helperRegs.UWords.HL = (unsigned int)lpParamBlock;
    UnapiCall(&helperCodeBlock, SSH_SCP_OPEN, &helperRegs, REGS_MAIN, REGS_MAIN);
    return helperRegs.Bytes.A;
}

unsigned char ScpRead (unsigned char ucConnNumber,
                       unsigned char *lpBuffer,
                       unsigned int uiMaxSize,
                       unsigned int *lpBytesRead)
{
    helperRegs.Bytes.B = ucConnNumber;
    helperRegs.UWords.DE = (unsigned int)lpBuffer;
    helperRegs.UWords.HL = uiMaxSize;
    UnapiCall(&helperCodeBlock, SSH_SCP_READ, &helperRegs, REGS_MAIN, REGS_MAIN);
    if (helperRegs.Bytes.A == ERR_OK)
        *lpBytesRead = helperRegs.UWords.BC;
    else
        *lpBytesRead = 0;
    return helperRegs.Bytes.A;
}

unsigned char ScpWrite (unsigned char ucConnNumber,
                        unsigned char *lpBuffer,
                        unsigned int uiDataSize,
                        unsigned int *lpBytesWritten)
{
    helperRegs.Bytes.B = ucConnNumber;
    helperRegs.UWords.DE = (unsigned int)lpBuffer;
    helperRegs.UWords.HL = uiDataSize;
    UnapiCall(&helperCodeBlock, SSH_SCP_WRITE, &helperRegs, REGS_MAIN, REGS_MAIN);
    if (helperRegs.Bytes.A == ERR_OK)
        *lpBytesWritten = helperRegs.UWords.BC;
    else
        *lpBytesWritten = 0;
    return helperRegs.Bytes.A;
}

unsigned char ScpClose (unsigned char ucConnNumber)
{
    helperRegs.Bytes.B = ucConnNumber;
    UnapiCall(&helperCodeBlock, SSH_SCP_CLOSE, &helperRegs, REGS_MAIN, REGS_MAIN);
    return helperRegs.Bytes.A;
}
