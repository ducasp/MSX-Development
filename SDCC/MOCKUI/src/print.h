/* Plain text output helpers for the MSX UNAPI SFTP / MOCKUI programs. */

#ifndef _PRINT_H
#define _PRINT_H

void print(char *s) __z88dk_fastcall;
void printChar(char c) __z88dk_fastcall;
void GetDataFromKeyboard(unsigned char *ucBuffer, unsigned int uiLen, unsigned char ucMask);

#endif
