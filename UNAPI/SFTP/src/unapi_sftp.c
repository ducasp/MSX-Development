/*
 * unapi_sftp.c
 *   SSH/SFTP UNAPI wrappers for the MSX SFTP client.
 *   Revision 1.00
 *
 * Requires SDCC and Fusion-C library to compile.
 * Copyright (c) 2026 Oduvaldo Pavan Junior ( ducasp@gmail.com )
 * All rights reserved.
 */

#include <string.h>
#include "unapi_sftp.h"
#include "../../fusion-c/header/msx_fusion.h"
#include "../../fusion-c/header/asm.h"

__at 0xBFC0 unapi_code_block sftpCodeBlock;
__at 0xBFD8 unapi_code_block sftpCodeBlockTCP;
__at 0xBFF0 Z80_registers sftpRegs;

unsigned char ucSshCapsH;
unsigned char ucSshCapsL;
unsigned int uiSftpMaxData = 2048;

static void SftpCopyString(char *dst, const char *src, unsigned int maxLen)
{
    unsigned int i = 0;

    while (src[i] != 0 && i < (unsigned int)(maxLen - 1))
    {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = 0;
}

unsigned char SftpUnapiInit(void)
{
    int count;

    count = UnapiGetCount((char *)"SSH");
    if (count <= 0)
        return SFTP_INIT_NO_SSH;
    UnapiBuildCodeBlock((char *)0, 1, &sftpCodeBlock);

    count = UnapiGetCount((char *)"TCP/IP");
    if (count <= 0)
        return SFTP_INIT_NO_TCPIP;
    UnapiBuildCodeBlock((char *)0, 1, &sftpCodeBlockTCP);

    sftpRegs.Bytes.B = 1;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_GET_CAPAB, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    if (sftpRegs.Bytes.A != SFTP_ERR_OK)
        return SFTP_INIT_CAPAB;

    ucSshCapsL = sftpRegs.Bytes.L;
    ucSshCapsH = sftpRegs.Bytes.H;
    if ((ucSshCapsL & 0x02) == 0)
        return SFTP_INIT_NO_SFTP;

    uiSftpMaxData = sftpRegs.UWords.DE;
    if (uiSftpMaxData == 0 || uiSftpMaxData > 2048)
        uiSftpMaxData = 2048;

    return SFTP_INIT_OK;
}

const char *SftpInitErrorText(unsigned char code)
{
    switch (code)
    {
        case SFTP_INIT_NO_SSH:
            return "No SSH UNAPI found";
        case SFTP_INIT_NO_TCPIP:
            return "No TCP/IP UNAPI found";
        case SFTP_INIT_CAPAB:
            return "SSH capability error";
        case SFTP_INIT_NO_SFTP:
            return "SFTP not supported";
        default:
            return "UNAPI init error";
    }
}

const char *SftpErrorText(unsigned char error)
{
    switch (error)
    {
        case SFTP_ERR_NOT_IMP:
            return "Not implemented";
        case SFTP_ERR_NO_NETWORK:
            return "No network";
        case SFTP_ERR_NO_DATA:
            return "No data";
        case SFTP_ERR_INV_PARAM:
            return "Invalid parameter";
        case SFTP_ERR_NO_DNS:
            return "No DNS configured";
        case SFTP_ERR_DNS:
            return "DNS resolution failed";
        case SFTP_ERR_NO_FREE_CONN:
            return "No free SSH connection";
        case SFTP_ERR_NO_CONN:
            return "Connection not open";
        case SFTP_ERR_CONN_STATE:
            return "Connection state error";
        case SFTP_ERR_BUFFER:
            return "Buffer error";
        case SFTP_ERR_INV_OPER:
            return "Timeout or invalid operation";
        case SFTP_ERR_NO_RSS:
            return "Not enough memory";
        case SFTP_ERR_INV_KEY:
            return "Invalid key";
        case SFTP_ERR_PWD:
            return "Authentication failed";
        case SFTP_ERR_PTY_REQ:
            return "PTY request failed";
        case SFTP_ERR_AUTH_TRY_OTHER:
            return "Authentication failed";
        case SFTP_ERR_UNKNOWN_HOST:
            return "Unknown host key";
        case SFTP_ERR_NO_KEY:
            return "No key loaded";
        case SFTP_ERR_KEY_INV_DATA:
            return "Invalid key data";
        case SFTP_ERR_BUSY:
            return "SSH implementation busy";
        case SFTP_ERR_FILE_NOT_FOUND:
            return "File not found";
        case SFTP_ERR_FILE_PERM:
            return "Permission denied";
        case SFTP_ERR_FILE_IO:
            return "File I/O error";
        default:
            return "SSH/SFTP error";
    }
}

void SftpWait(void)
{
    UnapiCall(&sftpCodeBlockTCP, TCPIP_UNAPI_WAIT, &sftpRegs,
              REGS_NONE, REGS_NONE);
}

unsigned char SftpResolveHost(unsigned char *hostPage2, unsigned char *ip)
{
    unsigned char result;
    unsigned int tries;

    sftpRegs.UWords.HL = (unsigned int)hostPage2;
    sftpRegs.Bytes.B = 0;
    UnapiCall(&sftpCodeBlockTCP, TCPIP_UNAPI_DNS_Q, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    result = sftpRegs.Bytes.A;
    if (result != SFTP_ERR_OK)
        return result;

    tries = 0;
    do
    {
        SftpWait();
        sftpRegs.Bytes.B = 0;
        UnapiCall(&sftpCodeBlockTCP, TCPIP_UNAPI_DNS_S, &sftpRegs,
                  REGS_MAIN, REGS_MAIN);
        if (sftpRegs.Bytes.A == SFTP_ERR_OK &&
            sftpRegs.Bytes.B == 1)
            ++tries;
    }
    while (sftpRegs.Bytes.A == SFTP_ERR_OK &&
           sftpRegs.Bytes.B == 1 && tries < 2000);

    result = sftpRegs.Bytes.A;
    if (result == SFTP_ERR_OK && sftpRegs.Bytes.B == 1)
        return SFTP_ERR_NO_DATA;
    if (result == SFTP_ERR_OK)
    {
        ip[0] = sftpRegs.Bytes.L;
        ip[1] = sftpRegs.Bytes.H;
        ip[2] = sftpRegs.Bytes.E;
        ip[3] = sftpRegs.Bytes.D;
    }
    return result;
}

unsigned char SftpOpenConnection(const unsigned char *ip,
                                 const char *port,
                                 const char *user,
                                 const char *password,
                                 unsigned char useKey,
                                 unsigned char *paramBlockPage2,
                                 unsigned char *connOut,
                                 char *fingerprintOut)
{
    unsigned char result;
    unsigned char flags;
    unsigned char i;
    unsigned int userLen;
    const char *p;

    if (useKey && (ucSshCapsH & 0x04) == 0)
        return SFTP_ERR_NOT_IMP;

    memset(paramBlockPage2, 0, SFTP_OPEN_PARAM_BLOCK_SIZE);
    paramBlockPage2[0] = ip[0];
    paramBlockPage2[1] = ip[1];
    paramBlockPage2[2] = ip[2];
    paramBlockPage2[3] = ip[3];

    {
        unsigned int portNum = 0;
        p = port;
        while (*p >= '0' && *p <= '9')
        {
            portNum = (unsigned int)(portNum * 10U +
                      (unsigned int)(*p - '0'));
            ++p;
        }
        paramBlockPage2[4] = (unsigned char)(portNum & 0xff);
        paramBlockPage2[5] = (unsigned char)((portNum >> 8) & 0xff);
    }

    paramBlockPage2[6] = 1; /* SFTP subsystem */

    flags = useKey ? 1 : 0;
    if (ucSshCapsH & 0x20)
        flags |= 16; /* host key verification */

    paramBlockPage2[7] = flags;

    userLen = 0;
    while (user[userLen] != 0 && userLen < 127)
    {
        paramBlockPage2[8 + userLen] = (unsigned char)user[userLen];
        ++userLen;
    }
    paramBlockPage2[8 + userLen] = 0;

    if (!useKey)
    {
        i = 0;
        while (password[i] != 0 &&
               (unsigned int)(9 + userLen + i) <
                       (SFTP_OPEN_PARAM_BLOCK_SIZE - 1))
        {
            paramBlockPage2[9 + userLen + i] =
                    (unsigned char)password[i];
            ++i;
        }
        paramBlockPage2[9 + userLen + i] = 0;
    }

    sftpRegs.UWords.HL = (unsigned int)paramBlockPage2;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_OPEN, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    result = sftpRegs.Bytes.A;

    if (result == SFTP_ERR_OK)
    {
        *connOut = sftpRegs.Bytes.B;
    }
    else if (result == SFTP_ERR_UNKNOWN_HOST)
    {
        *connOut = sftpRegs.Bytes.B;
        if (fingerprintOut != 0)
            SftpCopyString(fingerprintOut, (char *)paramBlockPage2, 64);
    }
    return result;
}

unsigned char SftpAcceptKnownHost(unsigned char conn)
{
    sftpRegs.Bytes.B = conn;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_ADD_KNOWN_HOST, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    return sftpRegs.Bytes.A;
}

unsigned char SftpCloseConnection(unsigned char conn)
{
    sftpRegs.Bytes.B = conn;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_CLOSE, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    return sftpRegs.Bytes.A;
}

unsigned char SftpOpenDir(unsigned char conn,
                          const unsigned char *pathPage2,
                          unsigned char *handleOut)
{
    unsigned char result;

    sftpRegs.Bytes.B = conn;
    sftpRegs.UWords.HL = (unsigned int)pathPage2;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_OPENDIR, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    result = sftpRegs.Bytes.A;
    if (result == SFTP_ERR_OK)
        *handleOut = sftpRegs.Bytes.B;
    return result;
}

unsigned char SftpReadDir(unsigned char conn, unsigned char handle,
                          unsigned char *bufferPage2,
                          unsigned int maxBytes,
                          unsigned int *bytesOut)
{
    unsigned char result;

    sftpRegs.Bytes.B = conn;
    sftpRegs.Bytes.C = handle;
    sftpRegs.UWords.DE = (unsigned int)bufferPage2;
    sftpRegs.UWords.HL = maxBytes;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_READDIR, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    result = sftpRegs.Bytes.A;
    if (result == SFTP_ERR_OK || result == SFTP_ERR_BUFFER)
        *bytesOut = sftpRegs.UWords.BC;
    else
        *bytesOut = 0;
    return result;
}

unsigned char SftpCloseDir(unsigned char conn, unsigned char handle)
{
    sftpRegs.Bytes.B = conn;
    sftpRegs.Bytes.C = handle;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_CLOSEDIR, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    return sftpRegs.Bytes.A;
}

unsigned char SftpRemove(unsigned char conn,
                         const unsigned char *pathPage2)
{
    sftpRegs.Bytes.B = conn;
    sftpRegs.UWords.HL = (unsigned int)pathPage2;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_REMOVE, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    return sftpRegs.Bytes.A;
}

unsigned char SftpRmdir(unsigned char conn,
                        const unsigned char *pathPage2)
{
    sftpRegs.Bytes.B = conn;
    sftpRegs.UWords.HL = (unsigned int)pathPage2;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_RMDIR, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    return sftpRegs.Bytes.A;
}

unsigned char SftpRename(unsigned char conn,
                         const unsigned char *oldPathPage2,
                         const unsigned char *newPathPage2)
{
    sftpRegs.Bytes.B = conn;
    sftpRegs.UWords.HL = (unsigned int)oldPathPage2;
    sftpRegs.UWords.DE = (unsigned int)newPathPage2;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_RENAME, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    return sftpRegs.Bytes.A;
}

unsigned char SftpOpenFile(unsigned char conn, unsigned char flags,
                           unsigned char *paramBlockPage2,
                           unsigned char *handleOut)
{
    unsigned char result;

    sftpRegs.Bytes.B = conn;
    sftpRegs.Bytes.C = flags;
    sftpRegs.UWords.HL = (unsigned int)paramBlockPage2;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_OPEN, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    result = sftpRegs.Bytes.A;
    if (result == SFTP_ERR_OK)
        *handleOut = sftpRegs.Bytes.B;
    return result;
}

unsigned char SftpReadFile(unsigned char conn, unsigned char handle,
                           unsigned char *bufferPage2,
                           unsigned int maxBytes,
                           unsigned int *bytesOut)
{
    unsigned char result;

    sftpRegs.Bytes.B = conn;
    sftpRegs.Bytes.C = handle;
    sftpRegs.UWords.DE = (unsigned int)bufferPage2;
    sftpRegs.UWords.HL = maxBytes;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_READ, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    result = sftpRegs.Bytes.A;
    if (result == SFTP_ERR_OK)
        *bytesOut = sftpRegs.UWords.BC;
    else
        *bytesOut = 0;
    return result;
}

unsigned char SftpWriteFile(unsigned char conn, unsigned char handle,
                            unsigned char *dataPage2,
                            unsigned int dataLen,
                            unsigned int *bytesOut)
{
    unsigned char result;

    sftpRegs.Bytes.B = conn;
    sftpRegs.Bytes.C = handle;
    sftpRegs.UWords.DE = (unsigned int)dataPage2;
    sftpRegs.UWords.HL = dataLen;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_WRITE, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    result = sftpRegs.Bytes.A;
    if (result == SFTP_ERR_OK)
        *bytesOut = sftpRegs.UWords.BC;
    else
        *bytesOut = 0;
    return result;
}

unsigned char SftpCloseFile(unsigned char conn, unsigned char handle)
{
    sftpRegs.Bytes.B = conn;
    sftpRegs.Bytes.C = handle;
    UnapiCall(&sftpCodeBlock, SSH_UNAPI_SFTP_CLOSE, &sftpRegs,
              REGS_MAIN, REGS_MAIN);
    return sftpRegs.Bytes.A;
}
