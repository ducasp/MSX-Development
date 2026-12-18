/*
--
-- UnapiHelper.h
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

#ifndef _UNAPIHELPER_HEADER_INCLUDED
#define _UNAPIHELPER_HEADER_INCLUDED

//#define UNAPIHELPER_VERBOSE

enum SSHUnapiFunctions {
    UNAPI_GET_INFO = 0,
    SSH_GET_CAPAB = 1,
    SSH_OPEN = 2,
    SSH_CLOSE = 3,
    SSH_STATE = 4,
    SSH_SEND = 5,
    SSH_RCV = 6,
    SSH_TERM_TYPE = 7,
    SSH_WIN_SIZE = 8,
    SSH_AUTH_GET_CHALLENGE = 9,
    SSH_AUTH_RESPOND = 10,
    SSH_ADD_KNOWN_HOST = 11,
    SSH_KEY_GEN = 12,
    SSH_KEY_EXPORT = 13,
    SSH_KEY_IMPORT = 14,
    SSH_KEY_INFO = 15,
    SSH_SCP_OPEN = 16,
    SSH_SCP_READ = 17,
    SSH_SCP_WRITE = 18,
    SSH_SCP_CLOSE = 19
};

enum TcpipUnapiFunctions {
    TCPIP_GET_CAPAB = 1,
    TCPIP_DNS_Q = 6,
    TCPIP_DNS_S = 7,
    TCPIP_WAIT = 29
};

enum CommonErrorCodes {
    ERR_OK = 0,
    ERR_NOT_IMP,
    ERR_NO_NETWORK,
    ERR_NO_DATA,
    ERR_INV_PARAM,
    ERR_QUERY_EXISTS,
    ERR_INV_IP,
    ERR_NO_DNS,
    ERR_DNS,
    ERR_NO_FREE_CONN,
    ERR_CONN_EXISTS,
    ERR_NO_CONN,
    ERR_CONN_STATE,
    ERR_BUFFER,
    ERR_LARGE_DGRAM,
    ERR_INV_OPER,
    SSH_ERR_NO_RSS = 127,
    SSH_ERR_INV_KEY,
    SSH_ERR_PWD,
    SSH_ERR_PTY_REQ,
    SSH_ERR_AUTH_TRY_OTHER,
    SSH_ERR_UNKNOWN_HOST,
    SSH_ERR_NO_KEY,
    SSH_ERR_KEY_INV_DATA,
    SSH_ERR_BUSY,
    SSH_ERR_FILE_NOT_FOUND,
    SSH_ERR_FILE_PERM,
    SSH_ERR_FILE_IO
};

extern unsigned int uiScpMaxData;

void Breath(void);

unsigned char InitializeUNAPIS (unsigned char *ucInteractiveAuth,
                                unsigned char *ucHostKeyVerification,
                                unsigned char *ucPubKeyAuth);

unsigned char ResolveDNS(unsigned char *uchHostString, unsigned char *ucIP);

unsigned char OpenSingleConnection (unsigned char *username,
                                    unsigned char *password,
                                    unsigned char *uchHost,
                                    unsigned char *uchPort,
                                    unsigned char *uchConn,
                                    unsigned char ucAnonymous,
                                    unsigned char ucInteractive,
                                    unsigned char ucHostKeyVerification,
                                    unsigned char ucPubKey);

unsigned char CloseConnection (unsigned char ucConnNumber);

unsigned char ConnState (unsigned char ucConnNumber, unsigned char *ucState);

unsigned char GetChallenge (unsigned char ucConnNumber,
                            unsigned char *ucBuffer,
                            unsigned int *uiSize,
                            unsigned char *ucPrompts,
                            unsigned char *ucEco);

unsigned char Respond (unsigned char ucConnNumber,
                       unsigned char *lpucData,
                       unsigned int uiDataSize);

unsigned char ScpOpen (unsigned char ucConnNumber,
                       unsigned char ucReceive,
                       unsigned char *lpParamBlock);

unsigned char ScpRead (unsigned char ucConnNumber,
                       unsigned char *lpBuffer,
                       unsigned int uiMaxSize,
                       unsigned int *lpBytesRead);

unsigned char ScpWrite (unsigned char ucConnNumber,
                        unsigned char *lpBuffer,
                        unsigned int uiDataSize,
                        unsigned int *lpBytesWritten);

unsigned char ScpClose (unsigned char ucConnNumber);

#endif
