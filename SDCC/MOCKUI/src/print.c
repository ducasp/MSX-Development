#include "../../fusion-c/header/asm.h"
#include "print.h"
#include "../../fusion-c/header/msx_fusion.h"

// Plain text output through MSX-DOS CHPUT (function 2). Used for startup and
// environment errors before the SCREEN 0 UI is initialized.

void print(char *s) __z88dk_fastcall
{
    __asm
    push    ix
loop:
    ld  a,(hl)
    or  a
    jr  z,end
    ld  e,a
    ld  c,#2
    push    hl
    call    #5
    pop hl
    inc hl
    jr  loop
end:
    pop ix
    __endasm;
}

void printChar(char c) __z88dk_fastcall
{
    __asm
    push    ix
    ld  e,l
    ld  c,#2
    call    #5
    pop ix
    __endasm;
}

void GetDataFromKeyboard(unsigned char *ucBuffer, unsigned int uiLen, unsigned char ucMask)
{
    unsigned char *ucTmp = ucBuffer;
    unsigned int uiMyLen = 0;

    do
    {
        *ucTmp = Inkey();
        if (*ucTmp != 0)
        {
            if (*ucTmp == 8)
            {
                if (uiMyLen)
                {
                    print("\x08\x20\x08");
                    --uiMyLen;
                    --ucTmp;
                }
            }
            else
            {
                if ((ucMask) && (*ucTmp != 13))
                    printChar('*');
                else
                    printChar(*ucTmp);

                if (*ucTmp != 13)
                {
                    ++ucTmp;
                    ++uiMyLen;
                }
                else
                {
                    printChar(0x0a);
                    break;
                }
            }
        }
    }
    while (uiMyLen < uiLen - 1);

    *ucTmp = 0x00;
}
