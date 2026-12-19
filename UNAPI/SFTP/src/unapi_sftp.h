/*
 * unapi_sftp.h
 *   SSH/SFTP UNAPI wrappers for the MSX SFTP client.
 *   Revision 1.00
 *
 * Requires SDCC and Fusion-C library to compile.
 * Copyright (c) 2026 Oduvaldo Pavan Junior ( ducasp@gmail.com )
 * All rights reserved.
 */

#ifndef _UNAPI_SFTP_HEADER_INCLUDED
#define _UNAPI_SFTP_HEADER_INCLUDED

/* SSH UNAPI function numbers */
#define SSH_UNAPI_GET_CAPAB       1
#define SSH_UNAPI_OPEN            2
#define SSH_UNAPI_CLOSE           3
#define SSH_UNAPI_STATE           4
#define SSH_UNAPI_ADD_KNOWN_HOST  11
#define SSH_UNAPI_SFTP_OPEN       20
#define SSH_UNAPI_SFTP_READ       21
#define SSH_UNAPI_SFTP_WRITE      22
#define SSH_UNAPI_SFTP_CLOSE      23
#define SSH_UNAPI_SFTP_SEEK       24
#define SSH_UNAPI_SFTP_OPENDIR    25
#define SSH_UNAPI_SFTP_READDIR    26
#define SSH_UNAPI_SFTP_CLOSEDIR   27
#define SSH_UNAPI_SFTP_MKDIR      28
#define SSH_UNAPI_SFTP_RMDIR      29
#define SSH_UNAPI_SFTP_REMOVE     30
#define SSH_UNAPI_SFTP_RENAME     31

/* TCP/IP UNAPI function numbers */
#define TCPIP_UNAPI_DNS_Q         6
#define TCPIP_UNAPI_DNS_S         7
#define TCPIP_UNAPI_WAIT          29

/* UNAPI common error codes */
#define SFTP_ERR_OK               0
#define SFTP_ERR_NOT_IMP          1
#define SFTP_ERR_NO_NETWORK       2
#define SFTP_ERR_NO_DATA          3
#define SFTP_ERR_INV_PARAM        4
#define SFTP_ERR_NO_DNS           7
#define SFTP_ERR_DNS              8
#define SFTP_ERR_NO_FREE_CONN     9
#define SFTP_ERR_NO_CONN          11
#define SFTP_ERR_CONN_STATE       12
#define SFTP_ERR_BUFFER           13
#define SFTP_ERR_INV_OPER         15

/* SSH-specific error codes */
#define SFTP_ERR_NO_RSS           127
#define SFTP_ERR_INV_KEY          128
#define SFTP_ERR_PWD              129
#define SFTP_ERR_PTY_REQ          130
#define SFTP_ERR_AUTH_TRY_OTHER   131
#define SFTP_ERR_UNKNOWN_HOST     132
#define SFTP_ERR_NO_KEY           133
#define SFTP_ERR_KEY_INV_DATA     134
#define SFTP_ERR_BUSY             135
#define SFTP_ERR_FILE_NOT_FOUND   136
#define SFTP_ERR_FILE_PERM        137
#define SFTP_ERR_FILE_IO          138

/* Init result codes */
#define SFTP_INIT_OK              0
#define SFTP_INIT_NO_SSH          1
#define SFTP_INIT_NO_TCPIP        2
#define SFTP_INIT_CAPAB           3
#define SFTP_INIT_NO_SFTP         4

/* SSH_OPEN param block: 8 header + 127+NUL user + 511+NUL password = 648. */
#define SFTP_OPEN_PARAM_BLOCK_SIZE 672

extern unsigned char ucSshCapsH;
extern unsigned char ucSshCapsL;
extern unsigned int uiSftpMaxData;

unsigned char SftpUnapiInit(void);
const char *SftpInitErrorText(unsigned char code);
const char *SftpErrorText(unsigned char error);
void SftpWait(void);

unsigned char SftpResolveHost(unsigned char *hostPage2, unsigned char *ip);
unsigned char SftpOpenConnection(const unsigned char *ip,
                                 const char *port,
                                 const char *user,
                                 const char *password,
                                 unsigned char useKey,
                                 unsigned char *paramBlockPage2,
                                 unsigned char *connOut,
                                 char *fingerprintOut);
unsigned char SftpAcceptKnownHost(unsigned char conn);
unsigned char SftpCloseConnection(unsigned char conn);
unsigned char SftpOpenDir(unsigned char conn,
                          const unsigned char *pathPage2,
                          unsigned char *handleOut);
unsigned char SftpReadDir(unsigned char conn, unsigned char handle,
                          unsigned char *bufferPage2,
                          unsigned int maxBytes,
                          unsigned int *bytesOut);
unsigned char SftpCloseDir(unsigned char conn, unsigned char handle);
unsigned char SftpRemove(unsigned char conn,
                         const unsigned char *pathPage2);
unsigned char SftpRmdir(unsigned char conn,
                        const unsigned char *pathPage2);
unsigned char SftpRename(unsigned char conn,
                         const unsigned char *oldPathPage2,
                         const unsigned char *newPathPage2);
unsigned char SftpOpenFile(unsigned char conn, unsigned char flags,
                           unsigned char *paramBlockPage2,
                           unsigned char *handleOut);
unsigned char SftpReadFile(unsigned char conn, unsigned char handle,
                           unsigned char *bufferPage2,
                           unsigned int maxBytes,
                           unsigned int *bytesOut);
unsigned char SftpWriteFile(unsigned char conn, unsigned char handle,
                            unsigned char *dataPage2,
                            unsigned int dataLen,
                            unsigned int *bytesOut);
unsigned char SftpCloseFile(unsigned char conn, unsigned char handle);

#endif
