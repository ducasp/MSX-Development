; MSX2ANSI ANSI V9938 Library v.1.10 for ROM
;
; ROM variant: AnsiInit copies the library RAM data block to 0xC002.
; Reserve 410 bytes at 0xC002 (0xC002-0xC19B), rounded up from the 403-byte
; requirement. The copied block is 381 bytes and ends at 0xC17E. Fixed bytes
; follow: BlinkEnabled 0xC17F, ACS 0xC180-0xC183, wrap 0xC184-0xC185,
; scroll/tabs 0xC186-0xC193, TextDecor 0xC194. Call EnableBlink before AnsiInit
; to set blink; the copied block does not overwrite 0xC17F.
;
; Original Code by Tobias Keizer (ANSI-DRV.BIN)
; Tobias has made this great piece of code and most of what is in it has been
; coded by him
;
; This version of code and conversion into SDCC library by Oduvaldo Pavan Junior
; ducasp@gmail.com
;
; Thanks to Piter Punk for his contribution on making this library also a great
; library to use for a remote terminal, he has fixed a few already implemented
; escape code behavior as well as adding several escape codes that are important
; for nCurses applications
;
; Comercial usage of this code or derivative works of this code are
; allowed ONLY upon agreement with the author.
; Non-comercial usage is free as long as you publish your code changes and give
; credits to the original authors
;
; Changelog:
;
; v1.10 (2026-12):
; - SGR 4/24 underline, SGR 21 double underline, SGR 9/29 strike-through
; - Decorations apply to glyphs and spaces; decorated glyph rows use 0xFC
; - Blink plus decoration: line is on the glyph page and absent from the
;   blink-off page, including decorated spaces
; - TextDecor fixed at 0xC194; reserve 410 bytes at 0xC002
;
; v1.8 (2026-11):
; - ANSI_S enlarged to 32 bytes; hard bounds check; PRM 16 bytes; PST zeroed
; - Empty parameter fields, 0 defaults, >3 digit saturation, screen-bound clamps
; - EL2 no longer moves cursor; EL1/ED1 include cursor cell; ED/EL unknown modes ignored
; - SGR 22/28 added; 38/48 extended colors ignored safely
; - SU/SD refresh cursor Y after R#23 change; ClearBlock guards C=0
; - Callback vector defaults to a safe RET; NULL AnsiCallBack unregisters
; - SGR 90-97 and 100-107 select bright palette entries 8-15
; - SGR 5/6/25 blink uses page 0/1 alternation and a full shadow page
; - EnableBlink and AnsiSetBlink set blink mode; call before AnsiInit
; - ROM variant: 381-byte RAM block at 0xC002; reserve 410 bytes; blink mode at 0xC17F
; - ?25l/?25h cursor visibility; OSC/DCS/APC/PM payloads are consumed
; - SGR 7/27 color changes use the logical foreground/background
; - TERM=linux: DECSTBM scroll regions, region-aware LF/RI/IL/DL/SU/SD
; - CSI ?7h/?7l auto-wrap; custom tab stops via CSI g and ESC H
;
; v1.7 for ROM:
; OPJ - Move library ram data to a fixed address 0xC002 so it works for ROM
; as long as you reserve at least 315 bytes starting at 0xC002
; OPJ - Changed the way to handle Cursor Position Call Back, this is needed
; because the code was self modifying itself putting the address of the call
; back function and now code is on ROM, so now code calls to a RAM portion,
; that RAM portion will have a call to the call back and then a return so the
; address can change since it is in RAM area now
;
; v1.7:
; OPJ - Minor improvments on unnecessary returns and unnecessary loading of
; parameters that do not change at all
; OPJ - Fix on LineFeed, the previous version would always return cursor column
; to 0 on LF which was not correct
; PK - Fix on Backspace behavior, when called as sub on the first column it was
; not behaving properly, causing the code to wander a print garbage
; PK - Fix on ErDis1, wrong opcodes used and it was not multiplying A contents
; PK - Fix on DO_HMMV, when doing a second pass, the second run would add the
; line offset again in DYL, being that the value was already adjusted
; OPJ - Ugly hack to fix Insert and Delete lines, work for now, beautyful code
; might come in another release :)
; OPJ - Synchronet started to send non ANSI escape sequences all over the place
; and as result, those codes are showing (as they should). I've disabled the
; output of unknown CSI sequences
;
; v1.6:
; OPJ - Changed the way HMMC is handled in the code, this resulted in 7% faster
; rendering of HISPAMSX MSX boot logo Ansi Art on a z80 at regular speeds.
; OPJ - Changed the way HMMM is handled in the code, it should be faster but it
; is difficult to determine the performance increase, anyway, code is cleaner 
; and easier to understand as well
; OPJ - Changed how AnsiPrint and AnsiPutChar work, which results in 8% faster
; rendering of HISPAMSXMSX boot logo Ansi Art on a z80 at regular speeds. Total
; is a 15% speed improvment!
; Piter Punk - Made a draft of Ansi Delete Lines and YMMM function, not working
; on some scroll situations
; OPJ - Reworked YMMM function to start faster not having to calculate on the
; fly, doing all calculations before sending can save some time if VDP still is
; processing a command
; OPJ - Reworked CopyBlock as CopyBlockDown and made it work calculating before
; calling YMMM
; OPJ - Reworked Delete Lines, it was not taking into consideration when you 
; are at the last line or if deleted lines exceed line capability
; OPJ - Created Insert Lines and CopyBlockUp
;
;
; v1.5:
; Piter Punk - Added scrolling support (ESC[#S and ESC[#T)
; Piter Punk - Added Support to ESC[#X (ANSI ECH) and SGR 8 (Concealed),
; SGR 39 (Default Foreground Color), SGR 49 (Default Background Color)
; Piter Punk - Added Support to ESC[#d (ANSI VPA),  ESC[#e (ANSI VPR), ESC[#G
; (ANSI CHA), ESC[#I (ANSI CHT) and ESC[#Z (ANSI CBT)
; Piter Punk - Added Support to ESC[nb, ANSI REP, which repeats the last char
; Piter Punk - Rewrite HorizontalTab routine to move cursor to a tabstop
; Piter Punk - Added back HorizontalTab (0x09) handling
; Piter Punk - Added save and restore cursor VT100 control codes
; OPJ - Fixed the issue with ESC[#J, DO_HMMV was clearing memory that was not
; from its video page depending on the current line offset
; OPJ - Added the possibility of disabling cursor while putting text with 
; AnsiPutChar through AnsiStartBuffer and AnsiEndBuffer, this might generate
; a more pleasant screen rendering without the cursor moving and also speed up
; certain operations like screen clearing and line deletions
; OPJ - Improved ESC[#X to use VDP HMMV to delete as it is faster
; OPJ - Fixed Scroll Down, it was pushing the last line down and still visible
; OPJ - Fixed Scroll Up and Down and LineFeed, the line being excluded might be
; pushed into visible are, better have it in the border color than background
; color, as border color only changes when screen is cleared, using the 
; same color as the background
; OPJ - Fixed quite a few characters below 0x20, those should be as faithful as
; 6x8 and my bad pixel art talent allows :D
; OPJ - Form Feed (12 or 0x0C) should clear screen and go to home, fixed that
; OPJ - Not all DO_HMMV commands were setting the desired color, causing that
; sometimes the color would be wrong after ANSI delete Commands
; OPJ - Added ESC[#@ (Insert Chars)
;
; v1.4: 
; OPJ - Control code BELL (7) now beeps
;
; v1.3: 
; OPJ - Character code 16 was in code 18, fixed that
; Piter Punk - Fixed bad behavior of CSIm (no parameters) as well as a crash
; Piter Punk - Add support for reverse video mode
;
; v1.2: 
; Added ESCx5 (turn off cursor) support
; Added ESCy5 (turn on cursor) support
; If a character is below 0x20 and not a screen control code, print it
; Fix characters code 16, 17, 24, 25, 26, 27, 30 and 31
; Probably not all characters below 0x20 (32) are correct...
;
; v1.1: 
; Added ESC[J behavior when no parameter / 0 was choosen (delete from cursor on)
; Added ESC[1J (delete from cursor up to top of screen) and fixed ESC[2J support 
; Fixed behavior when no parameters were given (it was not always correct)
; Added ESC[nP support for Linux telnet daemons

	.area _CODE

; ACS charset state, wrap/scroll/tab state and TextDecor live outside the
; copied data block, but inside the 410-byte reservation at 0xC002-0xC19B.
; AnsiInit clears them.
ACSG0		.equ	#0xC180
ACSG1		.equ	#0xC181
ACSShift	.equ	#0xC182
ACSActive	.equ	#0xC183
WrapPending	.equ	#0xC184
WrapMode	.equ	#0xC185
; Text decorations: bit 0 underline, bit 1 double underline, bit 2 strike-through.
TextDecor	.equ	#0xC194
ScrollTop	.equ	#0xC186
ScrollBottom	.equ	#0xC187
AutoWrap	.equ	#0xC188
CustomTabs	.equ	#0xC189
TabStops	.equ	#0xC18A


;
; C Functions area
;
; In this section, we handle the calls from C code
;


; AnsiInit needs no parameters
;
; Will set the proper screen mode, clear screen, set cursor stuff
;
; You MUST call it, otherwise results might be unpredictable and crash
;
; void AnsiInit()
_AnsiInit::
	PUSH	IX					; Interslot call might mess with IX, IY and C expect it to be intact
	PUSH	IY
	; Move library variables to the reserved RAM area at 0xC002
	LD	BC,#Data.End - #OrgAddress
	LD	DE,#0XC002
	LD	HL,#OrgAddress
	LDIR
	XOR	A
	LD	(#TextDecor),A		; Clear decorations before any rendering
	; The renderer indexes ColorTable with a low-byte ADD; the 4-byte table
	; must not cross a 256-byte page. Fail fast if a layout change breaks it.
	LD	A,#0xC002 + #ColorTable - #OrgAddress
	CP	#0xFD
	JR	C,AnsiInit.ColorTableOK
AnsiInit.ColorTableFail:
	DI
	HALT
	JR	AnsiInit.ColorTableFail
AnsiInit.ColorTableOK:
	CALL	V9938_Init			; Initialize screen mode, etc
	CALL	V9938_InitCursor	; Initialize cursor and return 
	CALL	V9938_ClearScreen	; Clear screen
	XOR	A
	LD	(#ACSG0),A
	LD	(#ACSG1),A
	LD	(#ACSShift),A
	LD	(#ACSActive),A
	LD	(#TextDecor),A
	LD	(#WrapPending),A
	INC	A
	LD	(#WrapMode),A
	XOR	A
	LD	(#ScrollTop),A
	LD	A,#24
	LD	(#ScrollBottom),A
	LD	A,#01
	LD	(#AutoWrap),A
	XOR	A
	LD	(#CustomTabs),A
	CALL	ResetTabStops
	POP	IY
	POP	IX						; Restore IX, IY so C won't have issues
	RET


; EnableBlink - L: 0 disables blink, any other value enables it
;
; void EnableBlink(unsigned char ucEnable) __z88dk_fastcall
;
; Call this before AnsiInit. The library does not initialize BlinkEnabled;
; call it to guarantee the blink mode you want.
_EnableBlink::
_AnsiSetBlink::
	LD	A,L
	LD	(#0xC17F),A
	RET


; AnsiSetWrapMode - L: 0 = immediate wrap, any other value = deferred wrap
;
; void AnsiSetWrapMode(unsigned char ucMode) __z88dk_fastcall
;
; Call this after AnsiInit. The default is deferred wrap.
_AnsiSetWrapMode::
	LD	A,L
	OR	A
	JR	Z,AnsiSetWrapMode.Store
	LD	A,#0x01
AnsiSetWrapMode.Store:
	LD	(#WrapMode),A
	RET


; AnsiSetCustomTabs - L: 0 = fixed 8-column tabs, any other value = custom tabs
;
; void AnsiSetCustomTabs(unsigned char ucEnable) __z88dk_fastcall
;
; Call this after AnsiInit. Enabling resets the tab table to every 8 columns.
_AnsiSetCustomTabs::
	LD	A,L
	OR	A
	JR	Z,AnsiSetCustomTabs.Off
	LD	A,#01
	LD	(#CustomTabs),A
	CALL	ResetTabStops
	RET
AnsiSetCustomTabs.Off:
	XOR	A
	LD	(#CustomTabs),A
	RET


; Fill TabStops with the default tab every 8 columns.
ResetTabStops:
	LD	HL,#TabStops
	LD	B,#10
	XOR	A
ResetTabStops.Clear:
	LD	(HL),A
	INC	HL
	DJNZ	ResetTabStops.Clear
	LD	HL,#TabStops+1
	LD	B,#9
	LD	A,#0x01
ResetTabStops.Set:
	LD	(HL),A
	INC	HL
	DJNZ	ResetTabStops.Set
	RET


; A = column. Returns A = bit mask for that column and HL = TabStops byte.
TabAddressMask:
	LD	B,A
	AND	#0x07
	LD	E,A
	LD	A,B
	RRCA
	RRCA
	RRCA
	AND	#0x0F
	LD	HL,#TabStops
	ADD	A,L
	LD	L,A
	JR	NC,TabAddressMask.NoCarry
	INC	H
TabAddressMask.NoCarry:
	LD	A,E
	LD	DE,#TabBit
	ADD	A,E
	LD	E,A
	JR	NC,TabAddressMask.NoCarry2
	INC	D
TabAddressMask.NoCarry2:
	LD	A,(DE)
	RET


; A = column. Z flag set if no tab stop at that column.
TestTabAt:
	CALL	TabAddressMask
	AND	(HL)
	RET


; Set a tab stop at the current cursor column.
SetTabAtCursor:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	CALL	TabAddressMask
	OR	(HL)
	LD	(HL),A
	RET


; Clear the tab stop at the current cursor column.
ClearTabAtCursor:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	CALL	TabAddressMask
	CPL
	AND	(HL)
	LD	(HL),A
	RET


ClearAllTabs:
	LD	HL,#TabStops
	LD	B,#10
	XOR	A
ClearAllTabs.Loop:
	LD	(HL),A
	INC	HL
	DJNZ	ClearAllTabs.Loop
	RET


; AnsiFinish needs no parameters
;
; Will restore MSX to Screen 0 and restore original palette
;
; You MUST call it before returning to MSX-DOS, otherwise user will face a 
; static screen and think it has crashed (you can type MODE 80 and restore it
; manually). So MAKE SURE to handle CTRL+BREAK, CTRL+C, etc and call this function
; before returning.
;
; void AnsiFinish()
_AnsiFinish::
	PUSH	IX					; Interslot call might mess with IX, IY and C expect it to be intact
	PUSH	IY
	CALL	V9938_Finish		; Restore
	POP	IY
	POP	IX						; Restore IX, IY so C won't have issues
	RET


; AnsiStartBuffer needs no parameters
;
; Will turn off sprite cursor if it is on, idea is to make rendering faster and
; there is no need to have the cursor enabled while rendering a live buffer. For
; some applications it is faster to use putchar than print, thus the need to indicate
; start and end of buffer printing
;
; void AnsiStartBuffer()
_AnsiStartBuffer::
StartBuffer:
	LD	A,(#0XC002 + #CursorOn - #OrgAddress)
	OR	A
	RET	Z
	CALL	DisCursorSub
	XOR	A
	LD (#0XC002 + #CursorUpdt - #OrgAddress),A
	RET


; AnsiEndBuffer needs no parameters
;
; Will turn sprite cursor back on if it was on, idea is to make rendering faster and
; there is no need to have the cursor enabled while rendering a live buffer. For
; some applications it is faster to use putchar than print, thus the need to indicate
; start and end of buffer printing
;
; void AnsiEndBuffer()
_AnsiEndBuffer::
EndBuffer:
	LD	A,#1
	LD (#0XC002 + #CursorUpdt - #OrgAddress),A
	LD	A,(#WrapPending)		; Refreshing the cursor is not a move
	PUSH	AF
	CALL	V9938_SetCursorX
	CALL	V9938_SetCursorY	; Set cursor position
	POP	AF
	LD	(#WrapPending),A
	LD	A,(#0XC002 + #CursorOn - #OrgAddress)
	OR	A
	RET	Z	
	CALL	EnCursorSub	
	RET


; AnsiCallBack - Will call a __z88dk_fastcall function with Column/Line as a parameter 
;
; This is useful to handle quickly ESC[6n cursor position requests, as it is up to
; the user program to determine how to send that information.
;
; void AnsiCallBack(unsigned int uiCallBackAddress) __z88dk_fastcall
_AnsiCallBack::
	LD	A,H
	OR	L
	JR	NZ,AnsiCallBack.SET
	XOR	A
	LD	(#0XC002 + #ANSI_CB - #OrgAddress),A			; NULL callback: unregister
	RET
AnsiCallBack.SET:
	LD	(#0XC002 + #RAM_ANSI_CGP.CALL_VEC - #OrgAddress + 1),HL	; Load the callback function address
	LD	A,#0x01					
	LD	(#0XC002 + #ANSI_CB - #OrgAddress),A			; Flag that have a callback function
	RET


; AnsiGetCursorPosition - Add possibility to get current cursor position
; unsigned int AnsiGetCursorPosition( )
; LSB will be current Column
; MSB will be current Row
_AnsiGetCursorPosition::
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)			; Get Current Cursor Column Position
	INC	A						; Increment it (internally it is 0-79)
	LD	L,A						; Place column in L
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Get Current Cursor Row (line) Position
	INC	A						; Increment it (internally it is 0-24)
	LD	H,A						; Place row in H
	RET


; AnsiPutChar - will put the char in register L on screen or buffer if part of
; ANSI / VT sequence
;
; void AnsiPutChar(unsigned char ucChar) __z88dk_fastcall
_AnsiPutChar::
	LD	A,L						; Parameter is in L
BufferChar:
	OR	A
	RET	Z						; If 0, no need to print nor ANSI parameter
	LD	C,A						; Save char in C
	LD	A,(#0XC002 + #ANSI_M - #OrgAddress)
	OR	A
	JP	NZ,BufferChar.CNT		; Esc processing going on
	LD	A,C
	CP	#27						; Is character ESC?
	JR	Z,BufferChar.ESC		; Yes, so treat ESC buffer
	; It is a printable character or control code, deal with it directly here
	CP	#0x20				
	JR	C,BufferChar.CCode		; If less than 0x20 (space), a control character
BufferChar.NotCCode:	
	JP	PrintCharSub			; Print it, it will return from there
BufferChar.CCode:	
	; Check if it is a control character and do the action, otherwise print it
	CP	#13
	JP	Z,CarriageReturnSub
	CP	#10
	JP	Z,LFeedSub
	CP	#8
	JP	Z,BackSpaceSub			
	CP	#12						; FF, clear screen and home
	JP	Z,ANSI_ED.ED2Sub	
	CP	#9
	JP	Z,HTabSub
	CP	#7
	JP	Z,BellSub
	CP	#0x0E						; SO: shift out to G1
	JP	Z,BufferChar.SO
	CP	#0x0F						; SI: shift in to G0
	JP	Z,BufferChar.SI
	JP	BufferChar.NotCCode
BufferChar.SO:
	LD	A,(#ACSG1)
	OR	A
	JR	Z,BufferChar.SO.GLYPH
	LD	A,#0x01
	LD	(#ACSShift),A
	LD	(#ACSActive),A
	RET
BufferChar.SO.GLYPH:
	LD	A,#0x0E
	JP	BufferChar.NotCCode
BufferChar.SI:
	LD	A,(#ACSG1)
	OR	A
	JR	Z,BufferChar.SI.GLYPH
	XOR	A
	LD	(#ACSShift),A
	LD	A,(#ACSG0)
	LD	(#ACSActive),A
	RET
BufferChar.SI.GLYPH:
	LD	A,#0x0F
	JP	BufferChar.NotCCode
	; It is ESC
BufferChar.ESC:	
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A				; Indicate ESC is in progress
	LD	HL,#0XC002 + #ANSI_S - #OrgAddress
	LD	(HL),A					; Save in first buffer position
	INC	HL						; Next buffer position
	LD	(#0XC002 + #ANSI_P - #OrgAddress),HL			; Save in the pointer 
	RET							; Done for now
BufferChar.CNT:	
	CP	#0xFA
	JP	Z,BufferChar.STR.ESC	; DCS/APC/PM, ESC seen
	CP	#0xFB
	JP	Z,BufferChar.OSC.ESC	; OSC, ESC seen
	CP	#0xFC
	JP	Z,BufferChar.OSC		; OSC string
	CP	#0xFD
	JP	Z,BufferChar.STR		; DCS/APC/PM string
	CP	#0xFE
	JR	Z,BufferChar.ESCINT	; ESC + intermediate, waiting for final
	CP	#0xFF
	JR	Z,BufferChar.DISCARD	; Oversized sequence, ignore until final
	LD	HL,(#0XC002 + #ANSI_P - #OrgAddress)			; Current buffer free position
	CP	#27						; was ESC last byte?
	JR	Z,BufferChar.CH2		; Yes, check position 2
	; No
	CP	#'x'					; ESC x?
	JP	Z,BufferChar.X			; Let's check if it is a parameter we know what to do
	CP	#'y'					; ESC y?
	JP	Z,BufferChar.Y			; Let's check if it is a parameter we know what to do
	LD	A,C						; Restore character
	PUSH	HL
	LD	DE,#0XC002 + #ANSI_S - #OrgAddress+31			; Reserve last byte for terminating zero
	OR	A
	SBC	HL,DE
	POP	HL
	JR	NC,BufferChar.OVF		; Buffer full, discard this sequence
	LD	(HL),A					; Store in buffer
	INC	HL
	LD	(#0XC002 + #ANSI_P - #OrgAddress),HL			; new buffer position
	CP	#0x20
	JR	C,BufferChar.END		; Control byte ends the sequence
	CP	#'@'
	JR	NC,BufferChar.END		; Final byte ends the sequence
	; 0x20-0x3F: intermediate/parameter byte, keep buffering
	RET
BufferChar.OVF:
	LD	A,C
	CP	#27
	JR	Z,BufferChar.OVF.ESC
	CP	#'@'
	JR	NC,BufferChar.OVF.CLEAR
	LD	A,#0xFF
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A				; Discard until final byte
	RET
BufferChar.OVF.ESC:
	XOR	A
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	LD	A,C
	JP	BufferChar.ESC			; Start a new sequence
BufferChar.OVF.CLEAR:
	XOR	A
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	RET
BufferChar.ESCINT:
	LD	A,C
	CP	#27
	JP	Z,BufferChar.OVF.ESC	; New escape aborts the pending one
	LD	HL,(#0XC002 + #ANSI_P - #OrgAddress)
	LD	A,C
	PUSH	HL
	LD	DE,#0XC002 + #ANSI_S - #OrgAddress+31
	OR	A
	SBC	HL,DE
	POP	HL
	JR	NC,BufferChar.OVF
	LD	(HL),A
	INC	HL
	LD	(#0XC002 + #ANSI_P - #OrgAddress),HL
	LD	A,C
	CP	#0x20
	JR	C,BufferChar.END		; Control ends the sequence
	CP	#0x30
	RET	C						; Another intermediate byte
	JP	BufferChar.END			; Final byte (0x30-0x7E) ends it
BufferChar.DISCARD:
	LD	A,C
	CP	#27
	JR	Z,BufferChar.OVF.ESC
	CP	#'@'
	RET	C
	XOR	A
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A				; Final byte found, resume normal processing
	RET
BufferChar.END:	
	XOR	A
	LD	(HL),A
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A				; No longer processing
BufferChar.RET:	
	LD	HL,#0XC002 + #ANSI_S - #OrgAddress
	JP	PrintText.RLP			; Ok, print the buffer we did not process
BufferChar.CH2:	
	LD	A,C						; Restore char
	LD	(HL),A					; Store it
	INC	HL						; Increment pointer
	CP	#0x5D					; ESC ] OSC
	JR	Z,BufferChar.OSC.START
	CP	#0x50					; ESC P DCS
	JR	Z,BufferChar.STR.START
	CP	#0x5F					; ESC _ APC
	JR	Z,BufferChar.STR.START
	CP	#0x5E					; ESC ^ PM
	JR	Z,BufferChar.STR.START
	CP	#'['					; Just deal with ESC[ commands, other commands not supported at this moment
	JR	Z,BufferChar.CH2a		; So if the second character is [, check if it is x or y
	CP	#0x20					; ISO-2022 / ESC intermediate byte
	JR	C,BufferChar.XorY
	CP	#0x30
	JR	NC,BufferChar.XorY
	LD	A,#0xFE
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A				; ESC + intermediate: wait for 0x30-0x7E final
	LD	(#0XC002 + #ANSI_P - #OrgAddress),HL			; Save pointer
	RET
BufferChar.CH2a:
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A				; Ok, now we are gathering parameters for the command
	LD	(#0XC002 + #ANSI_P - #OrgAddress),HL			; Save pointer
	RET							; Done
BufferChar.XorY:	
	CP	#'x'					; modify cursor behavior / disable?	
	JR	Z,BufferChar.CH2a		; So if the second character is x, let's move on
	CP	#'y'					; modify cursor behavior / enable?
	JR	Z,BufferChar.CH2a		; So if the second character is not y won't jump
	; print the ESC sequence and life goes on
	JR	NZ,BufferChar.END		; So if the second character is not [, print the ESC sequence and life goes on	
BufferChar.X:
	LD	A,C						; Restore character
	CP	#'5'					; ESC x5?
	LD	A,#0					; Do not want to clear flag
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A				; No longer processing
	JP	Z,VT52_DISCURSOR		; yes, disable cursor
	JR BufferChar.Y.END			; no, print the contents and end processing	
BufferChar.Y:
	LD	A,C						; Restore character
	CP	#'5'					; ESC x5?
	LD	A,#0					; Do not want to clear flag
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A				; No longer processing
	JP	Z,VT52_ENCURSOR			; yes, enaable cursor
BufferChar.Y.END:	
	LD	(HL),A					; Store in buffer
	INC	HL
	LD	(#0XC002 + #ANSI_P - #OrgAddress),HL			; new buffer position
	JR	BufferChar.END			; not a parameter I understand, so print on the screen


BufferChar.OSC.START:
	LD	A,#0xFC
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	RET
BufferChar.STR.START:
	LD	A,#0xFD
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	RET
BufferChar.OSC:
	LD	A,C
	CP	#7						; OSC can end with BEL
	JR	Z,BufferChar.STR.END
	CP	#27						; or ESC \ (ST)
	JR	Z,BufferChar.OSC.ESC.SET
	RET
BufferChar.OSC.ESC.SET:
	LD	A,#0xFB
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	RET
BufferChar.STR:
	LD	A,C
	CP	#27						; DCS/APC/PM end with ESC \ (ST)
	JR	Z,BufferChar.STR.ESC.SET
	RET
BufferChar.STR.ESC.SET:
	LD	A,#0xFA
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	RET
BufferChar.OSC.ESC:
	LD	A,C
	CP	#0x5C					; backslash completes ST
	JR	Z,BufferChar.STR.END
	CP	#27
	RET	Z
	LD	A,#0xFC
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	RET
BufferChar.STR.ESC:
	LD	A,C
	CP	#0x5C
	JR	Z,BufferChar.STR.END
	CP	#27
	RET	Z
	LD	A,#0xFD
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	RET
BufferChar.STR.END:
	XOR	A
	LD	(#0XC002 + #ANSI_M - #OrgAddress),A
	RET


; AnsiPrint - will proccess and print the string whose address is in HL (zero terminated)
; void __z88dk_fastcall AnsiPrint(unsigned char * ucString)
_AnsiPrint::
	CALL	StartBuffer			; Disable sprite to render faster, if needed
BufferText:
	LD	A,(HL)					; Load the character
	INC	HL						; Increment pointer
	OR 	A						; 0?
	JP	Z,EndBuffer				; Yes, end of string, endbuffer will return for us
	PUSH	HL					; Save pointer
	CALL	BufferChar			; Process or print it
	POP	HL						; Restore pointer
	JP	BufferText				; Continue


; PrintText - Will handle text in address pointed by HL, zero terminated
PrintText:
PrintText.RLP:	
	LD	A,(HL)					; Load the character
	INC	HL						; Increment the pointer
	CP	#0x20				
	JR	C,PrintText.RLP.CC		; If less than 0x20 (space), a control character
PrintText.RLP.NOCC:	
	PUSH	HL					; Save Pointer
	CALL	PrintCharSub		; Print it
	POP	HL						; Restore Pointer
	JP	PrintText.RLP
PrintText.RLP.CC:	
	; Check if it is a control character and do the action, otherwise print it
	OR	A
	RET	Z						; If 0, done
	CP	#13
	JP	Z,CarriageReturn
	CP	#10
	JP	Z,LineFeed
	CP	#8
	JP	Z,BackSpace			
	CP	#12						; FF, clear screen and home
	JP	Z,ANSI_ED.ED2	
	CP	#27
	JP	Z,EscapeCode			; If an Escape code, let's check it
	CP	#9
	JP	Z,HorizontalTab
	CP	#7
	JP	Z,Bell					
	CP	#0x0E
	JP	Z,PrintText.SO
	CP	#0x0F
	JP	Z,PrintText.SI
	JP	PrintText.RLP.NOCC
PrintText.SO:
	LD	A,(#ACSG1)
	OR	A
	JR	Z,PrintText.SO.GLYPH
	LD	A,#0x01
	LD	(#ACSShift),A
	LD	(#ACSActive),A
	JP	PrintText.RLP
PrintText.SO.GLYPH:
	LD	A,#0x0E
	JP	PrintText.RLP.NOCC
PrintText.SI:
	LD	A,(#ACSG1)
	OR	A
	JR	Z,PrintText.SI.GLYPH
	XOR	A
	LD	(#ACSShift),A
	LD	A,(#ACSG0)
	LD	(#ACSActive),A
	JP	PrintText.RLP
PrintText.SI.GLYPH:
	LD	A,#0x0F
	JP	PrintText.RLP.NOCC


;
; Internal Functions area
;
; In this section, functions for the rendering engine use
;
Bell:
	CALL BellSub
	JP	PrintText.RLP
BellSub:
	PUSH	HL
	PUSH	AF
	PUSH	BC
	PUSH	DE
	PUSH	IY
	PUSH	IX
	LD	IX,#0x017D
	CALL	CALSUB			; Interslot call to beep
	POP	IX
	POP	IY
	POP	DE
	POP	BC
	POP	AF
	POP	HL
	RET


EscapeCode:
	LD	A,(HL)
	INC	HL
	CP	#'['
	JP	Z,Parameters
	CP	#'A'
	JP	Z,VT52_UP
	CP	#'B'
	JP	Z,VT52_DW
	CP	#'C'
	JP	Z,VT52_RI
	CP	#'D'
	JP	Z,VT52_LE
	CP	#'H'
	JP	Z,EscapeCode.H
	CP	#'7'
	JP	Z,VT100_SCP
	CP	#'8'
	JP	Z,VT100_RCP
	CP	#'M'
	JP	Z,VT100_RI				; Reverse Index
	CP	#'('
	JP	Z,EscapeCode.G0
	CP	#')'
	JP	Z,EscapeCode.G1
	; ISO-2022 / ESC + intermediate(s) + final: consume up to the final
	CP	#0x20
	JR	C,EscapeCode.DONE
	CP	#0x30
	JR	NC,EscapeCode.DONE
EscapeCode.CONSUME:
	LD	A,(HL)
	OR	A
	JR	Z,EscapeCode.DONE
	INC	HL
	CP	#0x20
	JR	C,EscapeCode.DONE
	CP	#0x30
	JR	C,EscapeCode.CONSUME
EscapeCode.DONE:
	JP	PrintText.RLP
EscapeCode.G0:
	LD	A,(HL)
	INC	HL
	CP	#'0'
	JR	NZ,EscapeCode.G0_OFF
	LD	A,#0x01
	LD	(#ACSG0),A
	LD	A,(#ACSShift)
	OR	A
	JR	NZ,EscapeCode.DONE
	LD	A,#0x01
	LD	(#ACSActive),A
	JR	EscapeCode.DONE
EscapeCode.G0_OFF:
	XOR	A
	LD	(#ACSG0),A
	LD	A,(#ACSShift)
	OR	A
	JR	NZ,EscapeCode.DONE
	XOR	A
	LD	(#ACSActive),A
	JR	EscapeCode.DONE
EscapeCode.G1:
	LD	A,(HL)
	INC	HL
	CP	#'0'
	JR	NZ,EscapeCode.G1_OFF
	LD	A,#0x01
	LD	(#ACSG1),A
	LD	A,(#ACSShift)
	OR	A
	JR	Z,EscapeCode.DONE
	LD	A,#0x01
	LD	(#ACSActive),A
	JR	EscapeCode.DONE
EscapeCode.G1_OFF:
	XOR	A
	LD	(#ACSG1),A
	LD	A,(#ACSShift)
	OR	A
	JR	Z,EscapeCode.DONE
	XOR	A
	LD	(#ACSActive),A
	JR	EscapeCode.DONE
EscapeCode.H:
	LD	A,(#CustomTabs)
	OR	A
	JP	Z,VT52_HOME
	CALL	SetTabAtCursor
	JP	EscapeCode.DONE


Parameters:
	LD	(#0XC002),HL
	LD	A,(HL)
	CP	#'?'
	JR	NZ,Parameters.NormalParse
	INC	HL
	LD	A,(HL)
	CP	#'7'
	JR	Z,Parameters.PRIVATE.AUTOWRAP
	CP	#'2'
	JP	NZ,Parameters.SKIP
	INC	HL
	LD	A,(HL)
	CP	#'5'
	JP	NZ,Parameters.SKIP
	INC	HL
	LD	A,(HL)
	CP	#'l'
	JR	Z,Parameters.PRIVATE.OFF
	CP	#'h'
	JR	Z,Parameters.PRIVATE.ON
	JP	Parameters.SKIP
Parameters.PRIVATE.AUTOWRAP:
	INC	HL
	LD	A,(HL)
	CP	#'l'
	JR	Z,Parameters.PRIVATE.AUTOWRAP.OFF
	CP	#'h'
	JR	Z,Parameters.PRIVATE.AUTOWRAP.ON
	JP	Parameters.SKIP
Parameters.PRIVATE.AUTOWRAP.OFF:
	INC	HL
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	XOR	A
	LD	(#AutoWrap),A
	LD	(#WrapPending),A
	JP	Parameters.ERR
Parameters.PRIVATE.AUTOWRAP.ON:
	INC	HL
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	LD	A,#0x01
	LD	(#AutoWrap),A
	JP	Parameters.ERR
Parameters.PRIVATE.OFF:
	INC	HL
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	CALL	VT52_DISCURSOR
	JP	Parameters.ERR
Parameters.PRIVATE.ON:
	INC	HL
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	CALL	VT52_ENCURSOR
	JP	Parameters.ERR
Parameters.NormalParse:
	LD	DE,#0XC002 + #Parameters.PRM - #OrgAddress
	LD	(#0XC002 + #Parameters.PPT - #OrgAddress),DE
	XOR	A
	LD	(#0XC002 + #Parameters.PCT - #OrgAddress),A
Parameters.RLP:	
	LD	DE,#0XC002 + #Parameters.PST - #OrgAddress		; PARAMETER STRING
	LD	C,#0
Parameters.SCN:	
	LD	A,(HL)
	INC	HL
	LD	B,A
	CP	#';'
	JR	Z,Parameters.END
	CP	#'0'
	JR	C,Parameters.END
	CP	#'9'+1
	JR	NC,Parameters.END
	CP	#'0'
	JR	NZ,Parameters.SCN.STORE
	LD	A,C
	OR	A
	JR	NZ,Parameters.SCN.STORE
	JR	Parameters.SCN			; Skip leading zeros
Parameters.SCN.STORE:
	LD	A,B
	INC	C
	LD	(DE),A
	INC	DE
	JR	Parameters.SCN
Parameters.END:	
	LD	(#0XC002 + #Parameters.TRM - #OrgAddress),A		; SAVE TERMINATING CHAR
	LD	A,C
	OR	A
	JR	Z,Parameters.SETZERO
	CP	#1
	JR	Z,Parameters.RD1		; READ ONE DIGIT
	CP	#2
	JR	Z,Parameters.RD2		; READ TWO DIGITS
	CP	#3
	JR	Z,Parameters.RD3		; READ THREE DIGITS
	LD	A,#255					; More than three digits: saturate
	JR	Parameters.SET
Parameters.SETZERO:
	XOR	A						; Empty field is a 0 parameter
	JR	Parameters.SET
Parameters.SKIP:
	LD	A,(HL)
	INC	HL
	OR	A
	JR	Z,Parameters.SKIP.ABORT
	CP	#'@'
	JR	C,Parameters.SKIP
	CP	#'~'+1
	JR	NC,Parameters.SKIP
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	JP	Parameters.ERR
Parameters.SKIP.ABORT:
	DEC	HL
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	JP	Parameters.ERR
Parameters.ERR:
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)		; Do not print sequences we do not handle
	JP	PrintText.RLP
Parameters.RD1:	
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress)
	SUB	#48
	JR	Parameters.SET
Parameters.RD2:	
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress)
	SUB	#48
	ADD	A,A
	LD	C,A
	ADD	A,A
	ADD	A,A
	ADD	A,C
	LD	C,A
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress+1)
	SUB	#48
	ADD	A,C
	JR	Parameters.SET
Parameters.RD3:	
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress)
	CP	#'2'
	JR	C,Parameters.RD3.CALC
	JR	NZ,Parameters.RD3.SAT
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress+1)
	CP	#'6'
	JR	NC,Parameters.RD3.SAT
	CP	#'5'
	JR	NZ,Parameters.RD3.CALC
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress+2)
	CP	#'6'
	JR	NC,Parameters.RD3.SAT
Parameters.RD3.CALC:
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress)
	SUB	#48
	ADD	A,A
	LD	C,A
	ADD	A,A
	ADD	A,A
	ADD	A,C
	LD	C,A
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress+1)
	SUB	#48
	ADD	A,C
	ADD	A,A
	LD	C,A
	ADD	A,A
	ADD	A,A
	ADD	A,C
	LD	C,A
	LD	A,(#0XC002 + #Parameters.PST - #OrgAddress+2)
	SUB	#48
	ADD	A,C
	JR	Parameters.SET
Parameters.RD3.SAT:
	LD	A,#255					; Saturate 256-999
	JR	Parameters.SET
Parameters.SET:
	PUSH	AF
	LD	A,(#0XC002 + #Parameters.PCT - #OrgAddress)		; PARAMETER COUNT
	CP	#16
	JR	NC,Parameters.SETFULL
	POP	AF
	LD	DE,(#0XC002 + #Parameters.PPT - #OrgAddress)	; PARAMETER POINTER
	LD	(DE),A
	INC	DE
	LD	(#0XC002 + #Parameters.PPT - #OrgAddress),DE
	LD	A,(#0XC002 + #Parameters.PCT - #OrgAddress)		; PARAMETER COUNT
	INC	A
	JR	Parameters.SETOMT
Parameters.SETFULL:
	POP	AF
	LD	A,(#0XC002 + #Parameters.PCT - #OrgAddress)
Parameters.SETOMT:
	LD	B,A
	LD	(#0XC002 + #Parameters.PCT - #OrgAddress),A
	LD	A,(#0XC002 + #Parameters.TRM - #OrgAddress)		; TERMINATING CHARACTER
	CP	#';'
	JP	Z,Parameters.RLP
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	CP	#20
	JP	C,Parameters.ERR
	CP	#'@'
	JP	C,Parameters.SKIP			; Intermediate/private byte: ignore sequence
	CP	#'~'+1
	JP	NC,Parameters.ERR
	CALL	Parameters.Norm			; 0 defaults to 1 for numeric commands
	LD	A,(#0XC002 + #Parameters.PCT - #OrgAddress)
	LD	B,A
	LD	A,(#0XC002 + #Parameters.TRM - #OrgAddress)
	CP	#'H'
	JP	Z,ANSI_CUP
	CP	#'f'
	JP	Z,ANSI_CUP
	CP	#'R'
	JP	Z,ANSI_CUP
	CP	#'A'
	JP	Z,ANSI_CUU
	CP	#'B'
	JP	Z,ANSI_CUD
	CP	#'C'
	JP	Z,ANSI_CUF
	CP	#'D'
	JP	Z,ANSI_CUB
	CP	#'s'
	JP	Z,ANSI_SCP
	CP	#'u'
	JP	Z,ANSI_RCP
	CP	#'J'
	JP	Z,ANSI_ED
	CP	#'K'
	JP	Z,ANSI_EL
	CP	#'L'
	JP	Z,ANSI_IL
	CP	#'M'
	JP	Z,ANSI_DL
	CP	#'m'
	JP	Z,ANSI_SGR
	CP	#'n'
	JP	Z,ANSI_CGP
	CP	#'P'
	JP	Z,ANSI_DCH
	CP	#'b'
	JP	Z,ANSI_REP
	CP	#'d'
	JP	Z,ANSI_VPA
	CP	#'e'
	JP	Z,ANSI_CUD
	CP	#'G'
	JP	Z,ANSI_CHA
	CP	#'I'
	JP	Z,ANSI_CHT
	CP	#'Z'
	JP	Z,ANSI_CBT
	CP	#'X'
	JP	Z,ANSI_ECH
	CP	#'S'
	JP	Z,ANSI_SU
	CP	#'T'
	JP	Z,ANSI_SD
	CP	#'r'
	JP	Z,ANSI_DECSTBM
	CP	#'g'
	JP	Z,ANSI_TBC
	CP	#'@'
	JP	Z,ANSI_ICH
	JP	Parameters.ERR


; Normalize 0 to 1 for commands whose ANSI default is 1.
; ED/EL/SGR keep 0 because it is a valid mode/attribute there.
Parameters.Norm:
	LD	HL,#Parameters.D1TAB
Parameters.Norm.SCAN:
	LD	A,(#0XC002 + #Parameters.TRM - #OrgAddress)
	CP	(HL)
	JR	Z,Parameters.Norm.DO
	INC	HL
	LD	A,(HL)
	OR	A
	JR	NZ,Parameters.Norm.SCAN
	RET
Parameters.Norm.DO:
	LD	HL,#0XC002 + #Parameters.PRM - #OrgAddress
	LD	A,(#0XC002 + #Parameters.PCT - #OrgAddress)
	LD	B,A
	OR	A
	RET	Z
Parameters.Norm.LOOP:
	LD	A,(HL)
	OR	A
	JR	NZ,Parameters.Norm.NEXT
	LD	(HL),#1
Parameters.Norm.NEXT:
	INC	HL
	DJNZ	Parameters.Norm.LOOP
	RET
Parameters.D1TAB:
	.db	#'@',#'A',#'B',#'C',#'D',#'G',#'H',#'I'
	.db	#'L',#'M',#'P',#'R',#'S',#'T',#'X',#'Z'
	.db	#'b',#'d',#'e',#'f',#0

TabBit:
	.db	#0x01,#0x02,#0x04,#0x08,#0x10,#0x20,#0x40,#0x80
TabClear:
	.db	#0xFE,#0xFD,#0xFB,#0xF7,#0xEF,#0xDF,#0xBF,#0x7F


; OPJ - Add possibility to current cursor position be sent to a callback function
ANSI_CGP:						; ANSI Cursor Get Position
	LD	A,B
	CP	#1				
	JR	NZ,ANSI_CGP.END			; Not only 1 parameter, not 6n, done
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	CP	#6						; Is it 6?
	JR	NZ,ANSI_CGP.END			; Not 6, so it is not 6N
	; Ok, ESC[6n, do we have a callback to report cursor position?
	LD	A,(#0XC002 + #ANSI_CB - #OrgAddress)			; Is there a callback programmed?
	OR	A
	JR	Z,ANSI_CGP.END			; Nope, sorry, nothing to do
	; So, lets report the position
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)	
	INC	A
	LD	L,A						; Column goes in L
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	INC	A
	LD	H,A						; Row goes in H
ANSI_CGP.CALL_VEC:
	CALL	#0XC002 + #RAM_ANSI_CGP.CALL_VEC - #OrgAddress	; This address will change when someone wants to receive callbacks
ANSI_CGP.END:	
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP
ANSI_CGP.NO_CALLBACK:
	RET


ANSI_CUP:						; ANSI Cursor Position
	LD	A,B
	OR	A
	JR	Z,ANSI_CUP.HOM
	; Row = PRM[0]-1, clamp 0-24
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+0)
	DEC	A
	CP	#25
	JR	C,ANSI_CUP.ROWOK
	LD	A,#24
ANSI_CUP.ROWOK:
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	; Column defaults to 1 when omitted; clamp 0-79
	LD	A,B
	CP	#2
	JR	C,ANSI_CUP.COL0
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+1)
	DEC	A
	CP	#80
	JR	C,ANSI_CUP.COLOK
	LD	A,#79
ANSI_CUP.COLOK:
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JR	ANSI_CUP.RET
ANSI_CUP.COL0:
	XOR	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JR	ANSI_CUP.RET
ANSI_CUP.HOM:	
	XOR	A
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
ANSI_CUP.RET:	
	CALL	V9938_SetCursorX
	CALL	V9938_SetCursorY
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_CUU:						; ANSI Cursor Up
	LD	A,B
	LD	B,#1
	OR	A
	JR	Z,ANSI_CUU.SET
ANSI_CUU.GTC:	
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+0)
	LD	B,A
ANSI_CUU.SET:	
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	SUB	A,B
	JR	NC,ANSI_CUU.SCP
	XOR	A
ANSI_CUU.SCP:	
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	CALL	V9938_SetCursorY
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_VPA:				; ANSI Vertical Position Absolute 
	LD	A,#255
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
ANSI_CUD:				; ANSI Cursor Down
	LD	A,B
	LD	B,#1
	OR	A
	JR	Z,ANSI_CUD.SET
ANSI_CUD.GTC:	
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+0)
;OPJ - Fix for 255 so cursor row won't overlap and have a low value when it should be > 24
	CP	#26
	JR	C,ANSI_CUD.SAV
	LD	A,#25
ANSI_CUD.SAV:
	LD	B,A
ANSI_CUD.SET:	
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	ADD	A,B
; OPJ changes to allow 25 lines	
	CP	#25
	JR	C,ANSI_CUD.SCP
	LD	A,#24
ANSI_CUD.SCP:	
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	CALL	V9938_SetCursorY
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_CHA:				; ANSI Cursor Horizontal Absolute
	LD	A,#255
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
ANSI_CUF:						; ANSI Cursor Forward
	LD	A,B
	LD	B,#1
	OR	A
	JR	Z,ANSI_CUF.SET
ANSI_CUF.GTC:	
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+0)
;OPJ - Fix for 255 so cursor column won't overlap and have a low value when it should be > 24
	CP	#81
	JR	C,ANSI_CUF.SAV
	LD	A,#80
ANSI_CUF.SAV:
	LD	B,A
ANSI_CUF.SET:	
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	ADD	A,B
	CP	#80
	JR	C,ANSI_CUF.SCP
	LD	A,#79
ANSI_CUF.SCP:	
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_SetCursorX
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_CUB:						; ANSI Cursor Back
	LD	A,B
	LD	B,#1
	OR	A
	JR	Z,ANSI_CUB.SET
ANSI_CUB.GTC:	
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+0)
	LD	B,A
ANSI_CUB.SET:	
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	SUB	A,B
	JR	NC,ANSI_CUB.SCP
	XOR	A
ANSI_CUB.SCP:	
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_SetCursorX
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_SCP:						; ANSI Save Cursor Position
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	LD	(#0XC002 + #SavedCol - #OrgAddress),A
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	LD	(#0XC002 + #SavedRow - #OrgAddress),A
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_RCP:						; ANSI Restore Cursor Position
	LD	A,(#0XC002 + #SavedCol - #OrgAddress)
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	LD	A,(#0XC002 + #SavedRow - #OrgAddress)
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	CALL	V9938_SetCursorX
	CALL	V9938_SetCursorY
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_DCH:						; ANSI Delelete Characters
	LD	A,B
	OR	A
	JR	NZ,ANSI_DCH.GP
	; Default is delete one char if no number is given
	INC	A
	JP	V9938_DelChr
ANSI_DCH.GP:	
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+0)	; Load parameter, number of characters to delete
	LD	C,A
	CALL	ANSI_ClampLine
	LD	A,C
	JP	V9938_DelChr

	
ANSI_REP:						; ANSI Repeat Last Character
	LD	A,B
	LD	B,#1					; No parameter means repeat once	
	OR	A
	JR	Z,ANSI_REP.RLP
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	LD	B,A						; Load the number of repeats
ANSI_REP.RLP:
	LD	A,(#0XC002 + #LastChar - #OrgAddress)
	PUSH	BC
	PUSH	HL			
	CALL	PrintCharSub		; Print it
	POP	HL
	POP	BC
	DJNZ	ANSI_REP.RLP		; It's the end? No? Repeat!
	JP	PrintText.RLP


ANSI_ED:						; ANSI Erase in display
	LD	A,B
	OR	A
	JR	Z,ANSI_ED.ED0 			; Default is delete from current position on
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+0)
	CP	#0
	JR	Z,ANSI_ED.ED0
	CP	#1
	JR	Z,ANSI_ED.ED1
	CP	#2
	JR	Z,ANSI_ED.ED2
	JP	Parameters.ERR			; Unknown ED mode, ignore
ANSI_ED.ED0:	
	JP	V9938_ErDis0
ANSI_ED.ED1:	
	JP	V9938_ErDis1
ANSI_ED.ED2:	
	CALL	ANSI_ED.ED2Sub
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP
	
ANSI_ED.ED2Sub:
	CALL	V9938_ClearScreen
	; Usually should end-up here, but MS-DOS ANSI.SYS legacy place cursor on top left after ED
	; Norm is cursor should be where it was, but, no one follows it, thanks to MS :D
	XOR	A
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_SetCursorX
	CALL	V9938_SetCursorY
	RET


; DECSTBM (CSI Pt;Pb r). Parameters are 1-based; omit/0 uses top 1, bottom 25.
ANSI_DECSTBM:
	LD	A,(#0XC002 + #Parameters.PCT - #OrgAddress)
	OR	A
	JR	Z,ANSI_DECSTBM.FULL
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	OR	A
	JR	NZ,ANSI_DECSTBM.TOP
	LD	A,#1
ANSI_DECSTBM.TOP:
	CP	#26
	JR	C,ANSI_DECSTBM.TOPOK
	LD	A,#25
ANSI_DECSTBM.TOPOK:
	DEC	A
	LD	D,A
	LD	A,(#0XC002 + #Parameters.PCT - #OrgAddress)
	CP	#2
	JR	C,ANSI_DECSTBM.BOTTOM_FULL
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+1)
	OR	A
	JR	NZ,ANSI_DECSTBM.BOTTOM
	LD	A,#25
ANSI_DECSTBM.BOTTOM:
	CP	#26
	JR	C,ANSI_DECSTBM.BOTTOMOK
	LD	A,#25
ANSI_DECSTBM.BOTTOMOK:
	DEC	A
	LD	E,A
	JR	ANSI_DECSTBM.SET
ANSI_DECSTBM.BOTTOM_FULL:
	LD	E,#24
ANSI_DECSTBM.SET:
	LD	A,D
	CP	E
	JR	NC,ANSI_DECSTBM.END
	LD	A,D
	LD	(#ScrollTop),A
	LD	A,E
	LD	(#ScrollBottom),A
	JR	ANSI_DECSTBM.HOME
ANSI_DECSTBM.FULL:
	XOR	A
	LD	(#ScrollTop),A
	LD	A,#24
	LD	(#ScrollBottom),A
ANSI_DECSTBM.HOME:
	XOR	A
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_SetCursorX
	CALL	V9938_SetCursorY
ANSI_DECSTBM.END:
	JP	Parameters.ERR


; TBC (CSI Ps g). Only the custom-tab mode acts on it.
ANSI_TBC:
	LD	A,(#CustomTabs)
	OR	A
	JR	Z,ANSI_TBC.END
	LD	A,(#0XC002 + #Parameters.PCT - #OrgAddress)
	OR	A
	JR	Z,ANSI_TBC.CURRENT
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	CP	#3
	JR	Z,ANSI_TBC.ALL
	OR	A
	JR	Z,ANSI_TBC.CURRENT
	JR	ANSI_TBC.END
ANSI_TBC.CURRENT:
	CALL	ClearTabAtCursor
	JR	ANSI_TBC.END
ANSI_TBC.ALL:
	CALL	ClearAllTabs
ANSI_TBC.END:
	JP	Parameters.ERR


ANSI_EL:						; ANSI Erase in Line
	LD	A,B
	OR	A
	JP	Z,V9938_ErLin0
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress+0)
	OR	A
	JP	Z,V9938_ErLin0			; ESC[0K is erase to end of line
	CP	#1
	JP	Z,V9938_ErLin1
	CP	#2
	JP	Z,V9938_ErLin2
	JP	Parameters.ERR			; Unknown EL mode, ignore

ANSI_IL:
	LD	A,B
	LD	B,#1					; No number is one Row
	OR	A
	JR	Z,ANSI_IL.RUN
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)		; Read how many Rows
	LD	B,A
ANSI_IL.RUN:
	LD	A,B
	OR	A
	JR	NZ,ANSI_IL.HAVE
	LD	B,#1
ANSI_IL.HAVE:
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	LD	C,A						; C = CursorRow
	LD	A,(#ScrollTop)
	LD	D,A
	LD	A,C
	CP	D
	JR	C,ANSI_IL.END				; Above the scroll region
	LD	A,(#ScrollBottom)
	CP	C
	JR	C,ANSI_IL.END				; Below the scroll region
	LD	A,(#ScrollBottom)
	INC	A
	SUB	C						; Rows remaining including cursor row
	CP	B
	JR	NC,ANSI_IL.CLAMPED
	LD	B,A						; Clamp count to remaining rows
ANSI_IL.CLAMPED:
	; Full-screen scrolling can keep the fast ED0 path.
	LD	A,(#ScrollTop)
	OR	A
	JR	NZ,ANSI_IL.CONTINUE
	LD	A,(#ScrollBottom)
	CP	#24
	JR	NZ,ANSI_IL.CONTINUE
	LD	A,C
	ADD	A,B
	CP	#25
	JR	C,ANSI_IL.CONTINUE
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	PUSH	AF
	XOR	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_ErDis0Sub
	POP	AF
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JP	ANSI_IL.END
ANSI_IL.CONTINUE:
	; Blink tracking is still full-screen only.
	LD	A,(#ScrollTop)
	OR	A
	JR	NZ,ANSI_IL.COPY
	LD	A,(#ScrollBottom)
	CP	#24
	JR	NZ,ANSI_IL.COPY
	PUSH	BC
	LD	A,C
	CALL	BlinkInsertRows
	POP	BC
ANSI_IL.COPY:
	PUSH	BC					; Save B (count), C (cursor row)
	LD	A,(#ScrollBottom)
	INC	A
	SUB	C
	SUB	B						; Rows to copy
	JR	Z,ANSI_IL.CLEAR
	LD	D,A
	LD	A,C
	ADD	A,B
	LD	B,A						; Destination = CursorRow + Rows
	LD	A,D
	CALL	V9938_CopyBlockYUp
ANSI_IL.CLEAR:
	POP	BC
	LD	A,C
	LD	C,B						; Put Rows in C
	LD	B,#0					; Background color
	CALL	V9938_ClearBlock
ANSI_IL.END:
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_DL:						; ANSI Delete Lines
	LD	A,B
	LD	B,#1					; No number is one Row
	OR	A
	JR	Z,ANSI_DL.RUN
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)		; Read how many Rows
	LD	B,A
ANSI_DL.RUN:
	LD	A,B
	OR	A
	JR	NZ,ANSI_DL.HAVE
	LD	B,#1
ANSI_DL.HAVE:
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	LD	C,A						; C = CursorRow
	LD	A,(#ScrollTop)
	LD	D,A
	LD	A,C
	CP	D
	JR	C,ANSI_DL.END				; Above the scroll region
	LD	A,(#ScrollBottom)
	CP	C
	JR	C,ANSI_DL.END				; Below the scroll region
	LD	A,(#ScrollBottom)
	INC	A
	SUB	C						; Rows remaining including cursor row
	CP	B
	JR	NC,ANSI_DL.CLAMPED
	LD	B,A						; Clamp count to remaining rows
ANSI_DL.CLAMPED:
	; Full-screen scrolling can keep the fast ED0 path.
	LD	A,(#ScrollTop)
	OR	A
	JR	NZ,ANSI_DL.CONTINUE
	LD	A,(#ScrollBottom)
	CP	#24
	JR	NZ,ANSI_DL.CONTINUE
	LD	A,C
	ADD	A,B
	CP	#25
	JR	C,ANSI_DL.CONTINUE
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	PUSH	AF
	XOR	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_ErDis0Sub
	POP	AF
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JP	ANSI_DL.END
ANSI_DL.CONTINUE:
	; Blink tracking is still full-screen only.
	LD	A,(#ScrollTop)
	OR	A
	JR	NZ,ANSI_DL.COPY
	LD	A,(#ScrollBottom)
	CP	#24
	JR	NZ,ANSI_DL.COPY
	PUSH	BC
	LD	A,C
	CALL	BlinkDeleteRows
	POP	BC
ANSI_DL.COPY:
	PUSH	BC					; Save B (count), C (cursor row)
	LD	A,(#ScrollBottom)
	INC	A
	SUB	C
	SUB	B						; Rows to copy
	JR	Z,ANSI_DL.CLEAR
	LD	D,A
	LD	A,C
	ADD	A,B
	LD	B,A						; Source = CursorRow + Rows
	LD	A,D
	CALL	V9938_CopyBlockYDown
ANSI_DL.CLEAR:
	POP	BC
	LD	A,(#ScrollBottom)
	INC	A
	SUB	B						; Clear from bottom - Rows + 1
	LD	C,B						; Put Rows in C
	LD	B,#0					; Background color
	CALL	V9938_ClearBlock
ANSI_DL.END:
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_CHT:						; ANSI Horizontal Tab
	LD	A,B
	LD	B,#1					; No number is one Tab
	OR	A
	JR	Z,ANSI_CHT.RLP
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	LD	B,A						; Load the number of repeats
ANSI_CHT.RLP:
	PUSH	BC
	PUSH	HL
	CALL	HTabSub
	POP	HL
	POP	BC
	DJNZ	ANSI_CHT.RLP		; It's the end? No? Repeat!
	JP	PrintText.RLP


ANSI_CBT:						; ANSI Cursor Backwards Tabulation
	LD	A,B
	LD	B,#1					; No number is one Tab
	OR	A
	JR	Z,ANSI_CBT.RLP
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	LD	B,A						; Load the number of repeats
ANSI_CBT.RLP:
	PUSH	BC
	PUSH	HL
	CALL	CBTabSub
	POP	HL
	POP	BC
	DJNZ	ANSI_CBT.RLP		; It's the end? No? Repeat!
	JP	PrintText.RLP


ANSI_ECH:						; ANSI Erase Character
	LD	A,B
	LD	C,#1					; No parameter means erase one character
	OR	A
	JR	Z,ANSI_ECH.DO			; No parameter, no need to calculate, just do it
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)		; How many chars to delete in A
	LD	C,A
	CALL	ANSI_ClampLine
ANSI_ECH.DO:	
	JP	V9938_ErChar0			; Erase those characters


ANSI_ClampLine:
	LD	A,C
	OR	A
	JR	NZ,ANSI_ClampLine.NZ
	LD	C,#1
	RET
ANSI_ClampLine.NZ:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	LD	B,A
	LD	A,#80
	SUB	B
	CP	C
	RET	NC
	LD	C,A
	RET


ANSI_ClampRows:
	LD	A,B
	OR	A
	JR	NZ,ANSI_ClampRows.NZ
	LD	B,#1
	RET
ANSI_ClampRows.NZ:
	CP	#25
	RET	C
	LD	B,#25
	RET


ANSI_ICH:						; ANSI Insert Characters
	LD	A,B
	LD	C,#1					; No number is one char inserted
	OR	A
	JR	Z,ANSI_ICH.RLP
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	LD	C,A
	CALL	ANSI_ClampLine
ANSI_ICH.RLP:	
	JP	V9938_InsertChars

ANSI_SD:						; ANSI Scroll Down
	LD	A,B
	LD	B,#1					; No number is one line scroll
	OR	A
	JR	Z,ANSI_SD.RLP
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	LD	B,A						; Load the number of lines to scroll
	CALL	ANSI_ClampRows
ANSI_SD.RLP:
	PUSH	BC
	CALL	ScrollRegionDown
	POP	BC
	DJNZ	ANSI_SD.RLP			; It's the end? No? Repeat!
	CALL	V9938_SetCursorY		; Refresh HMMC Y/sprite after R#23 change
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_SU:						; ANSI Scroll Up
	LD	A,B
	LD	B,#1					; No number is one line scroll
	OR	A
	JR	Z,ANSI_SU.RLP
	LD	A,(#0XC002 + #Parameters.PRM - #OrgAddress)
	LD	B,A						; Load the number of lines to scroll
	CALL	ANSI_ClampRows
ANSI_SU.RLP:
	PUSH	BC
	CALL	ScrollRegionUp
	POP	BC
	DJNZ	ANSI_SU.RLP			; It's the end? No? Repeat!
	CALL	V9938_SetCursorY		; Refresh HMMC Y/sprite after R#23 change
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


ANSI_SGR:						; ANSI Set Graphics Rendition
	LD	A,B
	OR	A
	LD	DE,#0XC002 + #Parameters.PRM - #OrgAddress
	; OPJ: Zero parameters -> Reset attributes, 
	JR	NZ,ANSI_SGR.RLP			
	LD	(DE),A
	LD	B,#0x01
ANSI_SGR.RLP:	
	PUSH	BC
	LD	A,(DE)
	INC	DE
	OR	A
	JP	Z,ANSI_SGR.RES			; RESET ATTRIBUTES
	CP	#1
	JP	Z,ANSI_SGR.BLD			; SET FONT TO BOLD
	CP	#4
	JP	Z,ANSI_SGR.UL			; UNDERLINE ON
	CP	#5
	JP	Z,ANSI_SGR.BLINK		; BLINK ON
	CP	#6
	JP	Z,ANSI_SGR.BLINK		; RAPID BLINK -> NORMAL BLINK
	CP	#7
	JP	Z,ANSI_SGR.REV			; REVERSE COLORS
	CP	#8
	JP 	Z,ANSI_SGR.CON			; CONCEALED (INVISIBLE)
	CP	#9
	JP	Z,ANSI_SGR.STR			; STRIKE-THROUGH ON
	CP	#21
	JP	Z,ANSI_SGR.DUL			; DOUBLE UNDERLINE
	CP	#22
	JP	Z,ANSI_SGR.NRM			; NORMAL INTENSITY
	CP	#24
	JP	Z,ANSI_SGR.NOUL		; UNDERLINE OFF
	CP	#25
	JP	Z,ANSI_SGR.NOBLINK		; BLINK OFF
	CP	#27
	JP	Z,ANSI_SGR.URV			; UN-REVERSE COLORS
	CP	#28
	JP	Z,ANSI_SGR.RVL			; REVEAL
	CP	#29
	JP	Z,ANSI_SGR.NOSTR		; STRIKE-THROUGH OFF
	CP	#10
	JP	Z,ANSI_SGR.FONT0		; PRIMARY FONT (ACS OFF)
	CP	#11
	JP	Z,ANSI_SGR.FONT1		; ALTERNATE FONT (ACS ON)
	CP	#30
	JP	C,ANSI_SGR.UNK			; UNKNOWN / UNSUPPORTED
	CP	#38
	JP	Z,ANSI_SGR.EXT			; EXTENDED FOREGROUND, IGNORE
	JP	C,ANSI_SGR.SFC			; SET FOREGROUND COLOR
	CP	#39
	JP	Z,ANSI_SGR.RFC			; RESET FOREGROUND COLOR
	CP	#40
	JP	C,ANSI_SGR.UNK			; UNKNOWN / UNSUPPORTED
	CP	#48
	JP	Z,ANSI_SGR.EXT			; EXTENDED BACKGROUND, IGNORE
	JP	C,ANSI_SGR.SBC			; SET BACKGROUND COLOR
	CP	#49
	JP	Z,ANSI_SGR.RBC			; RESET BACKGROUND COLOR
	CP	#90
	JP	C,ANSI_SGR.UNK
	CP	#98
	JP	C,ANSI_SGR.BFG			; BRIGHT FOREGROUND 90-97
	CP	#100
	JP	C,ANSI_SGR.UNK			; 99 IS NOT DEFINED
	CP	#108
	JP	C,ANSI_SGR.BBG			; BRIGHT BACKGROUND 100-107
	JP	ANSI_SGR.UNK
ANSI_SGR.UNK:
	POP	BC
	DEC	B
	JP	NZ,ANSI_SGR.RLP
ANSI_SGR.RET:	
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP
ANSI_SGR.EXT:
	POP	BC						; B = remaining incl. 38/48
	DEC	B						; consume 38/48
	JR	Z,ANSI_SGR.RET
	LD	A,(DE)
	CP	#5
	JR	Z,ANSI_SGR.EXT2
	CP	#2
	JR	Z,ANSI_SGR.EXT4
	JP	ANSI_SGR.RET			; Malformed extended color: ignore rest
ANSI_SGR.EXT2:
	LD	C,#2
	JR	ANSI_SGR.EXT.SKIP
ANSI_SGR.EXT4:
	LD	C,#4
ANSI_SGR.EXT.SKIP:
	INC	DE
	DEC	B
	JR	Z,ANSI_SGR.RET
	DEC	C
	JR	NZ,ANSI_SGR.EXT.SKIP
	JP	ANSI_SGR.RLP
ANSI_SGR.RES:					; RESET ATTRIBUTES
	; PK: Reset text attributes, they 
	;     are:
	;	1 Bold
	;	4 Underscore
	;	5 Blink on
	;	7 Reverse Video on
	;	8 Concealed on
	;     By now, this library supports
	;     BOLD, CONCEALED and REVERSE
	XOR	A				
	LD	(#0XC002 + #HiLighted - #OrgAddress),A
	LD	(#0XC002 + #Reversed - #OrgAddress),A
	LD	(#0XC002 + #Concealed - #OrgAddress),A
	LD	(#TextDecor),A
	LD	(#0XC002 + #BlinkAttr - #OrgAddress),A
	; PK: Some softwares expects that 
	;     reset restore the text and
	;     background colors to a sane 
	;     default
	LD	(#0XC002 + #BackColor - #OrgAddress),A
	LD	A,#0x07
	LD	(#0XC002 + #ForeColor - #OrgAddress),A
	JP	ANSI_SGR.CLR
ANSI_SGR.FONT0:
	XOR	A
	LD	(#ACSActive),A
	JP	ANSI_SGR.UNK
ANSI_SGR.FONT1:
	LD	A,#0x01
	LD	(#ACSActive),A
	JP	ANSI_SGR.UNK
ANSI_SGR.BLD:	
	LD	A,#0x01
	LD	(#0XC002 + #HiLighted - #OrgAddress),A
	JP	ANSI_SGR.CLR
ANSI_SGR.BLINK:
	LD	A,(#0xC17F)
	OR	A
	JP	Z,ANSI_SGR.CLR
	LD	A,#0x01
	LD	(#0XC002 + #BlinkAttr - #OrgAddress),A
	JP	ANSI_SGR.CLR
ANSI_SGR.NOBLINK:
	XOR	A
	LD	(#0XC002 + #BlinkAttr - #OrgAddress),A
	JP	ANSI_SGR.CLR
ANSI_SGR.REV:
	LD	A,(#0XC002 + #Reversed - #OrgAddress)
	OR	A
	JP	NZ,ANSI_SGR.CLR
	LD	A,#0x01
	LD	(#0XC002 + #Reversed - #OrgAddress),A
	JP	ANSI_SGR.SWP
ANSI_SGR.CON:
	LD	A,#0x01
	LD	(#0XC002 + #Concealed - #OrgAddress),A
	JP	ANSI_SGR.CLR
ANSI_SGR.NRM:
	XOR	A
	LD	(#0XC002 + #HiLighted - #OrgAddress),A
	JP	ANSI_SGR.CLR
ANSI_SGR.UL:
	LD	A,(#TextDecor)
	AND	#0xFC
	OR	#0x01
	LD	(#TextDecor),A
	JP	ANSI_SGR.CLR
ANSI_SGR.DUL:
	LD	A,(#TextDecor)
	AND	#0xFC
	OR	#0x03
	LD	(#TextDecor),A
	JP	ANSI_SGR.CLR
ANSI_SGR.NOUL:
	LD	A,(#TextDecor)
	AND	#0xFC
	LD	(#TextDecor),A
	JP	ANSI_SGR.CLR
ANSI_SGR.STR:
	LD	A,(#TextDecor)
	OR	#0x04
	LD	(#TextDecor),A
	JP	ANSI_SGR.CLR
ANSI_SGR.NOSTR:
	LD	A,(#TextDecor)
	AND	#0xFB
	LD	(#TextDecor),A
	JP	ANSI_SGR.CLR
ANSI_SGR.RVL:
	XOR	A
	LD	(#0XC002 + #Concealed - #OrgAddress),A
	JP	ANSI_SGR.CLR
ANSI_SGR.URV:
	LD	A,(#0XC002 + #Reversed - #OrgAddress)
	OR	A
	JP	Z,ANSI_SGR.CLR
	XOR	A
	LD	(#0XC002 + #Reversed - #OrgAddress),A
	JP	ANSI_SGR.SWP
ANSI_SGR.RFC:
	LD	A,#37
ANSI_SGR.SFC:	
	SUB	#30
	CALL	ANSI_SGR.SET_FG
	JP	ANSI_SGR.CLR
ANSI_SGR.RBC:
	LD	A,#40
ANSI_SGR.SBC:	
	SUB	#40
	CALL	ANSI_SGR.SET_BG
	JP	ANSI_SGR.CLR
ANSI_SGR.BFG:
	SUB	#90
	ADD	#8
	CALL	ANSI_SGR.SET_FG
	JP	ANSI_SGR.CLR
ANSI_SGR.BBG:
	SUB	#100
	ADD	#8
	CALL	ANSI_SGR.SET_BG
	JP	ANSI_SGR.CLR
ANSI_SGR.CLR:	
	CALL	V9938_SetColors
	JP	ANSI_SGR.UNK
ANSI_SGR.SWP:
	LD	A,(#0XC002 + #ForeColor - #OrgAddress)
	LD	B,A
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	LD	(#0XC002 + #ForeColor - #OrgAddress),A
	LD	A,B
	LD	(#0XC002 + #BackColor - #OrgAddress),A
	JP	ANSI_SGR.CLR


; While reversed, stored ForeColor/BackColor are swapped. Apply a logical
; foreground/background color to the channel that currently represents it.
ANSI_SGR.SET_FG:
	PUSH	AF
	LD	A,(#0XC002 + #Reversed - #OrgAddress)
	OR	A
	JR	NZ,ANSI_SGR.SET_FG.REV
	POP	AF
	LD	(#0XC002 + #ForeColor - #OrgAddress),A
	RET
ANSI_SGR.SET_FG.REV:
	POP	AF
	LD	(#0XC002 + #BackColor - #OrgAddress),A
	RET
ANSI_SGR.SET_BG:
	PUSH	AF
	LD	A,(#0XC002 + #Reversed - #OrgAddress)
	OR	A
	JR	NZ,ANSI_SGR.SET_BG.REV
	POP	AF
	LD	(#0XC002 + #BackColor - #OrgAddress),A
	RET
ANSI_SGR.SET_BG.REV:
	POP	AF
	LD	(#0XC002 + #ForeColor - #OrgAddress),A
	RET


VT52_ENCURSOR:
	LD	A,(#0XC002 + #CursorOn - #OrgAddress)
	OR	A
	RET	NZ						; If already on, nothing to do
	INC	A
	LD	(#0XC002 + #CursorOn - #OrgAddress),A			; Other than 0, on
	LD	(#0XC002 + #CursorUpdt - #OrgAddress),A			; Other than 0, update its position
EnCursorSub:
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	RET	NZ					; Keep sprites off while page 1 is a bitmap
	DI
	LD	A,(#VDP_08)				; Get a copy of register 8
	AND	#0b11111101				; Clear bit to enable sprites	
	LD	(#VDP_08),A				; Save our value
	OUT	(#0x99),A				; Send value to VDP
	LD	A,#0x80+8				
	OUT	(#0x99),A				; Write to register 8	
	EI
	RET


VT52_DISCURSOR:
	LD	A,(#0XC002 + #CursorOn - #OrgAddress)
	OR	A
	RET	Z						; If already off, nothing to do
	XOR	A
	LD	(#0XC002 + #CursorOn - #OrgAddress),A			; 0, off
	LD	(#0XC002 + #CursorUpdt - #OrgAddress),A			; 0, do not update its position
DisCursorSub:
	DI
	LD	A,(#VDP_08)				; Get a copy of register 8
	OR	#0b00000010				; Set bit to disable sprites	
	LD	(#VDP_08),A				; Save our value
	OUT	(#0x99),A				; Send value to VDP
	LD	A,#0x80+8				
	OUT	(#0x99),A				; Write to register 8	
	EI
	RET


VT52_UP:
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	OR	A
	JP	Z,PrintText.RLP
	DEC	A
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	CALL	V9938_SetCursorY
	JP	PrintText.RLP


VT52_DW:
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	CP	#24
	JP	NC,PrintText.RLP
	INC	A
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	CALL	V9938_SetCursorY
	JP	PrintText.RLP


VT52_LE:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	OR	A
	JP	Z,PrintText.RLP
	DEC	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_SetCursorX
	JP	PrintText.RLP


VT52_RI:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	CP	#79
	JP	NC,#PrintText.RLP
	INC	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_SetCursorX
	JP	PrintText.RLP


VT52_HOME:
	XOR	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	CALL	V9938_SetCursorX
	CALL	V9938_SetCursorY
	JP	PrintText.RLP


; ESC M (Reverse Index): cursor up one row, or scroll down on the top row.
VT100_RI:
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	LD	B,A
	LD	A,(#ScrollTop)
	CP	B
	JR	Z,VT100_RI.SCR
	LD	A,B
	OR	A
	JR	Z,VT100_RI.SET
	DEC	A
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	JR	VT100_RI.SET
VT100_RI.SCR:
	PUSH	HL					; Text pointer: ScrollDown clobbers HL
	CALL	ScrollRegionDown
	POP	HL
	LD	A,(#ScrollTop)
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
VT100_RI.SET:
	CALL	V9938_SetCursorY
	JP	PrintText.RLP


VT100_SCP:
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	JP	ANSI_SCP


VT100_RCP:
	LD	(#0XC002 + #EndAddress - #OrgAddress),HL
	JP	ANSI_RCP


BackSpace:
	CALL	BackSpaceSub
	JP	PrintText.RLP
BackSpaceSub:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	OR	A
	RET	Z
	DEC	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JP	V9938_SetCursorX


HorizontalTab:
	CALL	HTabSub
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP
HTabSub:
	LD	A,(#CustomTabs)
	OR	A
	JR	Z,HTabSub.Fixed
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	INC	A
	CP	#80
	JR	NC,HTabSub.Last
	LD	B,A
HTabSub.Search:
	LD	A,B
	CALL	TestTabAt
	JR	NZ,HTabSub.Found
	INC	B
	LD	A,B
	CP	#80
	JR	C,HTabSub.Search
HTabSub.Last:
	LD	A,#79
	JR	HTabSub.Store
HTabSub.Found:
	LD	A,B
	JR	HTabSub.Store
HTabSub.Fixed:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)			; Get the current column
	OR	#7						; Goes to the next tabstop
								; Tabstops traditionally are
								; in each 8th column
	CP	#79
	JR	Z,HTabSub.Store
	INC	A						; Some adjusts here and there...
HTabSub.Store:
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_SetCursorX
	RET


CBTabSub:
	LD	A,(#CustomTabs)
	OR	A
	JR	Z,CBTabSub.Fixed
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	OR	A
	JR	Z,CBTabSub.Zero
	DEC	A
	LD	B,A
CBTabSub.Search:
	LD	A,B
	CALL	TestTabAt
	JR	NZ,CBTabSub.Found
	LD	A,B
	OR	A
	JR	Z,CBTabSub.Zero
	DEC	B
	JR	CBTabSub.Search
CBTabSub.Zero:
	XOR	A
	JR	CBTabSub.Store
CBTabSub.Found:
	LD	A,B
	JR	CBTabSub.Store
CBTabSub.Fixed:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)			; Get the current column
	DEC	A
	AND	#248					; Goes to the previous tabstop
								; Tabstops traditionally were
								; in each 8th column
	CP	#248
	JR	NZ,CBTabSub.Store
	XOR	A						; Positions belows 0 are 0
CBTabSub.Store:
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CALL	V9938_SetCursorX
	RET


; Print the character in A at the cursor and advance it.
; In deferred-wrap mode the cursor stays in the last column and the next
; printable character wraps first, as on a VT100/xterm.
PrintCharSub:
	LD	(#0XC002 + #LastChar - #OrgAddress),A
	LD	C,A
	LD	A,(#AutoWrap)
	OR	A
	JR	Z,PrintCharSub.NOWRAP
	LD	A,(#WrapMode)
	OR	A
	JR	Z,PrintCharSub.IMMEDIATE
	LD	A,(#WrapPending)
	OR	A
	JR	Z,PrintCharSub.PRT
	XOR	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	PUSH	BC
	CALL	LFeedSub
	POP	BC
PrintCharSub.PRT:
	LD	A,C
	CALL	V9938_PrintChar
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	CP	#79
	JR	NC,PrintCharSub.PENDING
	INC	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JP	V9938_SetCursorX
PrintCharSub.PENDING:
	LD	A,#0x01
	LD	(#WrapPending),A
	RET
PrintCharSub.IMMEDIATE:
	XOR	A
	LD	(#WrapPending),A
	LD	A,C
	CALL	V9938_PrintChar
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	INC	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	CP	#80
	JR	NC,PrintCharSub.WRAP
	JP	V9938_SetCursorX
PrintCharSub.WRAP:
	XOR	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JP	LFeedSub
PrintCharSub.NOWRAP:
	XOR	A
	LD	(#WrapPending),A
	LD	A,C
	CALL	V9938_PrintChar
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	CP	#79
	RET	NC					; Right margin: overwrite, do not advance
	INC	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JP	V9938_SetCursorX


LineFeed:
	CALL	LFeedSub
	JP	PrintText.RLP
; Scroll the active region up one line.
ScrollRegionUp:
	LD	A,(#ScrollTop)
	OR	A
	JR	NZ,ScrollRegionUp.Region
	LD	A,(#ScrollBottom)
	CP	#24
	JR	NZ,ScrollRegionUp.Region
	JP	V9938_ScrollUp
ScrollRegionUp.Region:
	LD	A,(#ScrollBottom)
	LD	B,A
	LD	A,(#ScrollTop)
	LD	C,A
	LD	A,B
	SUB	C
	RET	Z
	LD	B,C					; Destination = top
	INC	B					; Source = top + 1
	CALL	V9938_CopyBlockYDown
	LD	A,(#ScrollBottom)
	LD	B,#0
	LD	C,#1
	CALL	V9938_ClearBlock
	RET


; Scroll the active region down one line.
ScrollRegionDown:
	LD	A,(#ScrollTop)
	OR	A
	JR	NZ,ScrollRegionDown.Region
	LD	A,(#ScrollBottom)
	CP	#24
	JR	NZ,ScrollRegionDown.Region
	JP	V9938_ScrollDown
ScrollRegionDown.Region:
	LD	A,(#ScrollBottom)
	LD	B,A
	LD	A,(#ScrollTop)
	LD	C,A
	LD	A,B
	SUB	C
	RET	Z
	INC	C					; Destination = top + 1
	LD	B,C					; B = destination
	DEC	C					; Source = top
	CALL	V9938_CopyBlockYUp
	LD	A,(#ScrollTop)
	LD	B,#0
	LD	C,#1
	CALL	V9938_ClearBlock
	RET


LFeedSub:
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	LD	B,A
	LD	A,(#ScrollBottom)
	CP	B
	JR	Z,LFeedSub.Scroll
	LD	A,B
	INC	A
	CP	#25
	JR	C,LFeedSub.NNL
	LD	A,#24
	JR	LFeedSub.NNL
LFeedSub.Scroll:
	CALL	ScrollRegionUp
	LD	A,(#ScrollBottom)
LFeedSub.NNL:	
	LD	(#0XC002 + #CursorRow - #OrgAddress),A
	CALL	V9938_SetCursorX
	CALL	V9938_SetCursorY
	RET


CarriageReturn:
	CALL	CarriageReturnSub;
	JP	PrintText.RLP
CarriageReturnSub:
	XOR	A
	LD	(#0XC002 + #CursorCol - #OrgAddress),A
	JP	V9938_SetCursorX


_BIOS_C:						; BIOS_C: [IX]
	LD	IY,(#0xFCC0)
	JP	0x001C

;
;	V9938 Related Code
;
;	This is where all V9938 (MSX2/2+) specific routines and defines are
;
VDP_07	.equ	#0xF3E6
VDP_08	.equ	#0xFFE7
VDP_09	.equ	#0xFFE8
VDP_23	.equ	#0xFFF6
VDP_01	.equ	#0xF3E0
VDP_06	.equ	#0xF3E5
VDP_05	.equ	#0xF3E4
VDP_11	.equ	#0xFFEA
VDP_14	.equ	#0xFFED
VDP_16	.equ	#0xFFEF

; SUB-ROM entries
;
iniPlt	.equ	#0x0141
rstPlt	.equ	#0x0145

; CALSUB
;
; In: IX = address of routine in MSX2 SUBROM
;     AF, HL, DE, BC = parameters for the routine
;
; Out: AF, HL, DE, BC = depending on the routine
;
; Changes: IX, IY, AF', BC', DE', HL'
;
; Call MSX2 subrom from MSXDOS. Should work with all versions of MSXDOS.
;
; Notice: NMI hook will be changed. This should pose no problem as NMI is
; not supported on the MSX at all.
;
CALSLT	.equ	#0x001C
NMI	.equ	#0x0066
EXTROM	.equ	#0x015F
EXPTBL	.equ	#0xFCC1
H_NMI	.equ	#0xFDD6
;
CALSUB:  
	EXX
	EX     AF,AF'       		; store all registers
	LD     HL,#EXTROM
	PUSH   HL
	LD     HL,#0xC300
	PUSH   HL         			; push NOP ; JP EXTROM
	PUSH   IX
	LD     HL,#0x21DD
	PUSH   HL					; push LD IX,<entry>
	LD     HL,#0x3333
	PUSH   HL					; push INC SP; INC SP
	LD     HL,#0
	ADD    HL,SP				; HL = offset of routine
	LD     A,#0xC3
	LD     (#H_NMI),A
	LD     (#H_NMI+1),HL		; JP <routine> in NMI hook
	EX     AF,AF'
	EXX							; restore all registers
	LD     IX,#NMI
	LD     IY,(#EXPTBL-1)
	CALL   CALSLT				; call NMI-hook via NMI entry in ROMBIOS
								; NMI-hook will call SUBROM
	EXX
	EX     AF,AF'				; store all returned registers
	LD     HL,#10
	ADD    HL,SP
	LD     SP,HL				; remove routine from stack
	EX     AF,AF'
	EXX							; restore all returned registers
	RET


V9938_Init:
	LD	A,#0x07
	LD	IX,#0x005F
	CALL	_BIOS_C				; Interslot call to set screen 7		
	; Now let's set a lot of registers :)
	LD	A,#0x00
	LD	(#VDP_23),A				; R#23, first line to draw is 0
	DI
	LD	A,#0xF0					; Text1 and Text2 color 15, Border and Background color 0
	LD	(#VDP_07),A				; R#7 status
	OUT	(#0x99),A
	LD	A,#0x80+7
	OUT	(#0x99),A				; Write to register 7
	LD	A,(#VDP_08)				; Get a copy of register 8
	OR	#0b00100010				; Set bit so color 0 is 0 in palette and disable sprites	
	LD	(#VDP_08),A				; Save our value
	OUT	(#0x99),A				; Send value to VDP
	LD	A,#0x80+8
	OUT	(#0x99),A				; Write to register 8		
	LD	A,(#VDP_09)				; Get a copy of register 9
	OR	#0b10000000				; 212 Lines by seting 8th bit
	LD	(#VDP_09),A				; Save our new value
	OUT	(#0x99),A				; Send value to VDP	
	LD	A,#0x80+9
	OUT	(#0x99),A				; Write to register 9		
	LD	A,#0x00					; Palette register pointer set to 0
	LD	(#VDP_16),A				; Save R16 status
	OUT	(#0x99),A				; Send value to VDP
	LD	A,#0x80+16
	OUT	(#0x99),A				; Write to register 16, new palette pointer
	EI							; Ok to have interrupts now
	LD	HL,#0XC002 + #ANSI_PAL - #OrgAddress			; Address of our palette
	LD	BC,#0x209A				; 32 bytes to move to port 0x9a which will auto-increment palette registers
	OTIR						; Send it
	RET							; Done!


V9938_Finish:
	CALL	BlinkDisable
	DI
	LD	A,#0x00
	OUT	(#0x99),A
	LD	A,#0x80+23
	OUT	(#0x99),A				; Register 23 goes to 0 to reset vertical offset
	LD	(#VDP_23),A				; R#23, first line to draw is 0
	LD	IX,#0xD2
	LD	IY,(#0xFCC0)			; Call TOTEXT bios function
	CALL CALSLT
	EI	
	LD	IX,#iniPlt
	CALL	CALSUB	
	LD	IX,#rstPlt				; Restore the saved palette
	CALL CALSUB
	EI	
	RET							; Done!


;OPJ - Sprite Cursor initialization		
V9938_InitCursor:
	DI
	; First Set Pattern Table Address
	LD	A,#0b00111111			; sprite pattern table = #1F800-#1FFFF
	LD	(#VDP_06),A				; Save our value
	OUT	(#0x99),A				; Send value
	LD	A,#0x80+6	
	OUT	(#0x99),A				; Write in register	
	; Now Set Sprite Attribute Table Address
	LD	A,#0b11101111			; sprite attribute table = #1F600 / So Color Table will be #1F400 (14 - 10 and 3 1s)
	LD	(#VDP_05),A				; Save our value
	OUT	(#0x99),A				; Send value
	LD	A,#0x80+5	
	OUT	(#0x99),A				; Write in register
	LD	A,#0b00000011			; A16 - 1 And A15 - 1
	LD	(#VDP_11),A				; Save our value
	OUT	(#0x99),A				; Send value
	LD	A,#0x80+11	
	OUT	(#0x99),A				; Write in register	
	;SET VDP TO WRITE @ Color Table starting at Sprite 0 (#1F400)
	LD	A,#0b00000111			; A16, A15 and A14 set to 1
	LD	(#VDP_14),A				; Save our value	
	OUT	(#0x99),A				; Send value	
	LD	A,#0x80+14
	OUT	(#0x99),A				; Write in register
	LD	A,#0b00000000			; Now A7 to A0, all 0's
	OUT	(#0x99),A				; Low Address
	LD	A,#0b01110100			; Write (bit 6), A13/A12 to 1(1F) / A11 to 0 and A10 to 1 and A9-A8 to 0 (4)
	OUT	(#0x99),A				; High Address		
	;Colors for 2 sprites is 32 bytes long
	LD	HL,#0XC002 + #SPRITE_COLORS - #OrgAddress
	LD	BC,#0x2098
V9938_InitCursor.COLRLOOP:
	OUTI
	NOP
	NOP
	JR	NZ,V9938_InitCursor.COLRLOOP	
	;SET VDP TO WRITE @ Pattern Table starting at Sprite 0 (#1F800)
	LD	A,#0b00000111			; A16/15/14 set to 1
	LD	(#VDP_14),A				; Save our value
	OUT	(#0x99),A				; Send value	
	LD	A,#0x80+14
	OUT	(#0x99),A				; Write in register
	LD	A,#0b00000000			; Now A7 to A0, all 0's
	OUT	(#0x99),A				; Low Address
	LD	A,#0b01111000			; Write (bit 6),  A12 1 
	OUT	(#0x99),A				; High Address		
	;Patterns for 2 sprites is 16 bytes long
	LD	HL,#0XC002 + #PATTERN_CURSOR - #OrgAddress
	LD	BC,#0x1098
V9938_InitCursor.PATRNLOOP:	
	OUTI
	NOP
	NOP
	JR	NZ,V9938_InitCursor.PATRNLOOP	
	;SET VDP TO WRITE @ Attribute Table starting at Sprite 0 (#1F600)
	LD	A,#0b00000111			; A16, A15 and A14 set to 1
	LD	(#VDP_14),A				; Save our value
	OUT	(#0x99),A				; Send value	
	LD	A,#0x80+14
	OUT	(#0x99),A				; Write in register
	LD	A,#0b00000000			; Now A7 to A0, all 0's
	OUT	(#0x99),A				; Low Address
	LD	A,#0b01110110			; Write (bit 6), A13/A12 to 1(1F) / A11 to 0 and A10/A9 to 1 and A8 to 0 (6)
	OUT	(#0x99),A				; High Address		
	;Attributes for 2 sprites is 8 bytes long
	LD	HL,#0XC002 + #SPRITE_TABLE - #OrgAddress
	LD	BC,#0x0898
V9938_InitCursor.ATTRLOOP:	
	OUTI
	NOP
	NOP
	JR	NZ,V9938_InitCursor.ATTRLOOP		
	; Done with setting
	DI
	LD	A,(#VDP_08)				; Get a copy of register 8
	AND #0b11111101				; Enable Sprites (cursor)
	LD	(#VDP_08),A				; Save our value
	OUT	(#0x99),A				; Send value to VDP
	LD	A,#0x80+8
	OUT	(#0x99),A				; Write to register 8
	EI
	LD	(#0XC002 + #CursorOn - #OrgAddress),A			; Other than 0, on
	LD	(#0XC002 + #CursorUpdt - #OrgAddress),A			; Other than 0, update it's position
	RET


V9938_CursorColor:
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	RET	NZ					; Page 1 owns the sprite table area while blinking
	;SET VDP TO WRITE @ Color Table starting at Sprite 0 Line 6 (#1F405)
	LD	A,#0b00000111			; A16, A15 and A14 set to 1
	DI
	LD	(#VDP_14),A				; Save our value	
	OUT	(#0x99),A				; Send value	
	LD	A,#0x80+14
	OUT	(#0x99),A				; Write in register
	LD	A,#0b00000101			; Now A7 to A0
	OUT	(#0x99),A				; Low Address
	LD	A,#0b01110100			; Write (bit 6), A13/A12 to 1(1F) / A11 to 0 and A10 to 1 and A9-A8 to 0 (4)
	OUT	(#0x99),A				; High Address	
	LD	A,(#0XC002 + #HiLighted - #OrgAddress)
	OR	A
	LD	A,(#0XC002 + #ForeColor - #OrgAddress)
	JR	Z,V9938_CursorColor.NHA
	ADD	#0x08
V9938_CursorColor.NHA:	
	OR	#0x20					; Color attribute
	LD	B,#2
V9938_CursorColor.CCLRLOOP:	
	;Update 1st line
	OUT	(#0x98),A
	NOP
	NOP
	DJNZ	V9938_CursorColor.CCLRLOOP
	EI
	RET


; Copy the 8-byte glyph at HL into BlinkGlyphBuf and patch the decoration
; rows. Returns HL = BlinkGlyphBuf. BC is preserved.
DecorateGlyph:
	PUSH	BC
	LD	DE,#0XC002 + #BlinkGlyphBuf - #OrgAddress
	LD	B,#8
DecorateGlyph.Copy:
	LD	A,(HL)
	LD	(DE),A
	INC	HL
	INC	DE
	DJNZ	DecorateGlyph.Copy
	LD	A,(#TextDecor)
	BIT	2,A
	JR	Z,DecorateGlyph.NoStrike
	LD	A,#0xFC
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 4),A
DecorateGlyph.NoStrike:
	LD	A,(#TextDecor)
	BIT	0,A
	JR	Z,DecorateGlyph.NoUnder
	LD	A,#0xFC
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 7),A
DecorateGlyph.NoUnder:
	LD	A,(#TextDecor)
	BIT	1,A
	JR	Z,DecorateGlyph.Done
	LD	A,#0xFC
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 5),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 7),A
DecorateGlyph.Done:
	POP	BC
	LD	HL,#0XC002 + #BlinkGlyphBuf - #OrgAddress
	RET


V9938_PrintChar:
	LD	C,A
	LD	A,(#ACSActive)
	OR	A
	JR	Z,V9938_PrintChar.ACS_DONE
	LD	A,C
	CP	#0x5F
	JR	C,V9938_PrintChar.ACS_DONE
	CP	#0x7F
	JR	NC,V9938_PrintChar.ACS_DONE
	SUB	#0x5F
	LD	HL,#ACSTable
	ADD	A,L
	LD	L,A
	JR	NC,V9938_PrintChar.ACS_LOOKUP
	INC	H
V9938_PrintChar.ACS_LOOKUP:
	LD	A,(HL)
	JR	V9938_PrintChar.ACS_STORE
V9938_PrintChar.ACS_DONE:
	LD	A,C
V9938_PrintChar.ACS_STORE:
	LD	(#0XC002 + #BlinkChar - #OrgAddress),A
	CALL	BlinkPrepareChar
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	JP	NZ,V9938_PrintCharBlink
	LD	A,(#0XC002 + #BlinkChar - #OrgAddress)
	LD	B,A
	LD	A,(#0XC002 + #Concealed - #OrgAddress)
	OR	A
	JR	NZ,V9938_PrintChar.SPC	; Concealed = not visible -> space
	LD	A,B
	CP	#0x20
	JR	NZ,V9938_PrintChar.NOTSPACE
	LD	A,(#TextDecor)
	OR	A
	JR	Z,V9938_PrintChar.SPC	; Space -> just blank / background color
	LD	A,B
V9938_PrintChar.NOTSPACE:
	CP	#0xDB
	JR	Z,V9938_PrintChar.FIL	; Fill -> just filled / foreground color
	LD	DE,#FontData			; Otherwise, let's get from our font
	LD	L,A
	LD	H,#0					; Character in HL
	ADD	HL,HL
	ADD	HL,HL
	ADD	HL,HL					; Each caracter is composed of 8 bytes, thus multiply by 8
	ADD	HL,DE					; Add to font table start address and we got our character
	LD	A,(#TextDecor)
	OR	A
	JR	Z,V9938_PrintChar.NODECOR
	CALL	DecorateGlyph
V9938_PrintChar.NODECOR:
	LD	DE,#0XC002 + #ColorTable - #OrgAddress			; Color Table address in DE
	LD	A,(HL)					; First line of this character in A
	AND	#0b11000000				; Dealing with the 8th and 7th bits, we are going to print every two pixels, left to right
	RLCA
	RLCA
	ADD	A,#0XC002 + #ColorTable - #OrgAddress			; Ok, so this is the base of color table (back/back, back/fore, fore/back, fore/fore) depending on each pixel
	LD	E,A						; move it to E
	LD	A,(DE)					; And A has the result of the two pixels
	LD	(#0XC002 + #HMMC_CMD.CLR - #OrgAddress),A		; Move it to HMMC color pair (the first two pixels of HMMC operation)
	CALL	DO_HMMC				; Move this to VDP
	LD	BC,#0x089B				; now going to do for the remaining 7 bytes
	JR	V9938_PrintChar.BP1
V9938_PrintChar.BP0:	LD	A,(HL)
	AND	#0b11000000				; Dealing with the 8th and 7th bits, we are going to print every two pixels, left to right
	RLCA
	RLCA
	ADD	A,#0XC002 + #ColorTable - #OrgAddress			; Ok, so this is the base of color table (back/back, back/fore, fore/back, fore/fore) depending on each pixel
	LD	E,A						; move it to E
	LD	A,(DE)					; And A has the result of the two pixels
	OUT	(C),A					; Send it
V9938_PrintChar.BP1:	LD	A,(HL)
	AND	#0b00110000				; Now we are dealing with the 5th and 6th bits
	RRCA
	RRCA
	RRCA
	RRCA
	ADD	A,#0XC002 + #ColorTable - #OrgAddress			; Ok, so this is the base of color table (back/back, back/fore, fore/back, fore/fore) depending on each pixel
	LD	E,A						; move it to E
	LD	A,(DE)					; And A has the result of the two pixels
	OUT	(C),A					; Send it
V9938_PrintChar.BP2:	LD	A,(HL)
	AND	#0b00001100				; Now we are dealing with the 3rd and 4th bits
	RRCA
	RRCA
	ADD	A,#0XC002 + #ColorTable - #OrgAddress			; Ok, so this is the base of color table (back/back, back/fore, fore/back, fore/fore) depending on each pixel
	LD	E,A						; move it to E
	LD	A,(DE)					; And A has the result of the two pixels
	OUT	(C),A					; Send it (characters are contained in bits 8 to 3 (including), bits 1 and 2 are not used, 6 bits wide font
V9938_PrintChar.RLP:	INC	HL	; Next row of pixels for this character
	DJNZ	V9938_PrintChar.BP0	; If not fineshed, let's start for the next row of pixels (B has the count)
	RET							; Otherwise, finished printing all 8 rows
V9938_PrintChar.SPC:	
	LD	A,(#0XC002 + #ColorTable - #OrgAddress+0)		
	LD	(#0XC002 + #HMMC_CMD.CLR - #OrgAddress),A		; Space is background and background
	CALL	DO_HMMC				; setup HMMC and do the first two pixels
	LD	A,(#0XC002 + #ColorTable - #OrgAddress+0)		; Again, background on background
V9938_PrintChar.OUT:	
	LD	BC,#0x179B				; 8*3 (double pixels) = 24, lets do the reamaining 23			
V9938_PrintChar.SPL:	
	OUT	(C),A					; Send it
	DJNZ	V9938_PrintChar.SPL	; Decrement counter, if not zero, do it again
	RET							; Done
V9938_PrintChar.FIL:	
	LD	A,(#0XC002 + #ColorTable - #OrgAddress+3)
	LD	(#0XC002 + #HMMC_CMD.CLR - #OrgAddress),A		; Fill is foreground and foreground		
	CALL	DO_HMMC				; setup HMMC and do the first two pixels
	LD	A,(#0XC002 + #ColorTable - #OrgAddress+3)		; Again foreground and foreground
	JR	V9938_PrintChar.OUT		; Repeat the remaining pixels


;----------------------------------------------------------------------------
; Blink support
;----------------------------------------------------------------------------
BlinkColorLookup:
	PUSH	HL
	LD	HL,#0XC002 + #ColorTable - #OrgAddress
	ADD	A,L
	LD	L,A
	LD	A,(HL)
	POP	HL
	RET

BlinkPrepareChar:
	XOR	A
	LD	(#0XC002 + #BlinkCellOff - #OrgAddress),A
	LD	A,(#0xC17F)
	OR	A
	RET	Z
	LD	A,(#0XC002 + #Concealed - #OrgAddress)
	OR	A
	RET	NZ
	LD	A,(#0XC002 + #BlinkAttr - #OrgAddress)
	OR	A
	RET	Z
	LD	A,(#0XC002 + #BlinkChar - #OrgAddress)
	CP	#0x20
	JR	NZ,BlinkPrepareChar.MARK
	LD	A,(#TextDecor)
	OR	A
	RET	Z					; Plain blink spaces do not need the blink page
BlinkPrepareChar.MARK:
	LD	A,#0x01
	LD	(#0XC002 + #BlinkCellOff - #OrgAddress),A
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	CALL	BlinkMarkRow
	RET

BlinkMarkRow:
	CP	#25
	RET	NC
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress
	LD	E,A
	LD	D,#0
	ADD	HL,DE
	LD	A,(HL)
	OR	A
	RET	NZ
	LD	A,(#0XC002 + #BlinkRows - #OrgAddress)
	OR	A
	JR	NZ,BlinkMarkRow.SET
	PUSH	HL
	CALL	BlinkEnable
	POP	HL
BlinkMarkRow.SET:
	LD	(HL),#0x01
	LD	A,(#0XC002 + #BlinkRows - #OrgAddress)
	INC	A
	LD	(#0XC002 + #BlinkRows - #OrgAddress),A
	RET

BlinkClearRow:
	CP	#25
	RET	NC
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress
	LD	E,A
	LD	D,#0
	ADD	HL,DE
	LD	A,(HL)
	OR	A
	RET	Z
	LD	(HL),#0x00
	LD	A,(#0XC002 + #BlinkRows - #OrgAddress)
	DEC	A
	LD	(#0XC002 + #BlinkRows - #OrgAddress),A
	RET	NZ
	JP	BlinkDisable

BlinkClearRows:
	LD	A,C
	OR	A
	RET	Z
	LD	B,C
BlinkClearRows.LP:
	PUSH	AF
	PUSH	BC
	CALL	BlinkClearRow
	POP	BC
	POP	AF
	INC	A
	DJNZ	BlinkClearRows.LP
	RET

BlinkShiftRowsUp:
	LD	A,(#0XC002 + #BlinkRowFlag - #OrgAddress+0)
	OR	A
	JR	Z,BlinkShiftRowsUp.MOVE
	LD	A,(#0XC002 + #BlinkRows - #OrgAddress)
	DEC	A
	LD	(#0XC002 + #BlinkRows - #OrgAddress),A
BlinkShiftRowsUp.MOVE:
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress+1
	LD	DE,#0XC002 + #BlinkRowFlag - #OrgAddress+0
	LD	BC,#0x0018
	LDIR
	XOR	A
	LD	(#0XC002 + #BlinkRowFlag - #OrgAddress+24),A
	LD	A,(#0XC002 + #BlinkRows - #OrgAddress)
	OR	A
	RET	NZ
	JP	BlinkDisable

BlinkShiftRowsDown:
	LD	A,(#0XC002 + #BlinkRowFlag - #OrgAddress+24)
	OR	A
	JR	Z,BlinkShiftRowsDown.MOVE
	LD	A,(#0XC002 + #BlinkRows - #OrgAddress)
	DEC	A
	LD	(#0XC002 + #BlinkRows - #OrgAddress),A
BlinkShiftRowsDown.MOVE:
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress+23
	LD	DE,#0XC002 + #BlinkRowFlag - #OrgAddress+24
	LD	BC,#0x0018
	LDDR
	XOR	A
	LD	(#0XC002 + #BlinkRowFlag - #OrgAddress+0),A
	LD	A,(#0XC002 + #BlinkRows - #OrgAddress)
	OR	A
	RET	NZ
	JP	BlinkDisable

BlinkSaveAndClearFlags:
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress
	LD	DE,#0XC002 + #BlinkTemp - #OrgAddress
	LD	BC,#0x0019
	LDIR
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress
	LD	B,#0x19
	XOR	A
BlinkSaveAndClearFlags.LP:
	LD	(HL),A
	INC	HL
	DJNZ	BlinkSaveAndClearFlags.LP
	RET

BlinkRecount:
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress
	LD	B,#0x19
	LD	C,#0
BlinkRecount.LP:
	LD	A,(HL)
	OR	A
	JR	Z,BlinkRecount.NEXT
	INC	C
BlinkRecount.NEXT:
	INC	HL
	DJNZ	BlinkRecount.LP
	LD	A,C
	LD	(#0XC002 + #BlinkRows - #OrgAddress),A
	OR	A
	RET	NZ
	JP	BlinkDisable

BlinkInsertRows:
	CP	#25
	RET	NC
	LD	(#0XC002 + #BlinkTmpFirst - #OrgAddress),A
	LD	A,B
	LD	(#0XC002 + #BlinkTmpCount - #OrgAddress),A
	OR	A
	RET	Z
	LD	A,#25
	LD	HL,#0XC002 + #BlinkTmpFirst - #OrgAddress
	SUB	(HL)
	LD	HL,#0XC002 + #BlinkTmpCount - #OrgAddress
	CP	(HL)
	JR	NC,BlinkInsertRows.CLAMP
	LD	(HL),A
BlinkInsertRows.CLAMP:
	CALL	BlinkSaveAndClearFlags
	LD	B,#25
	LD	C,#0
BlinkInsertRows.LP:
	LD	A,C
	LD	HL,#0XC002 + #BlinkTmpFirst - #OrgAddress
	CP	(HL)
	JR	C,BlinkInsertRows.SAME
	LD	A,(#0XC002 + #BlinkTmpFirst - #OrgAddress)
	LD	HL,#0XC002 + #BlinkTmpCount - #OrgAddress
	ADD	A,(HL)
	LD	D,A
	LD	A,C
	CP	D
	JR	C,BlinkInsertRows.BLANK
	LD	A,C
	LD	HL,#0XC002 + #BlinkTmpCount - #OrgAddress
	SUB	(HL)
	JR	BlinkInsertRows.COPY
BlinkInsertRows.SAME:
	LD	A,C
BlinkInsertRows.COPY:
	LD	HL,#0XC002 + #BlinkTemp - #OrgAddress
	LD	E,A
	LD	D,#0
	ADD	HL,DE
	LD	A,(HL)
	JR	BlinkInsertRows.STORE
BlinkInsertRows.BLANK:
	XOR	A
BlinkInsertRows.STORE:
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress
	LD	E,C
	LD	D,#0
	ADD	HL,DE
	LD	(HL),A
	INC	C
	DJNZ	BlinkInsertRows.LP
	CALL	BlinkRecount
	RET

BlinkDeleteRows:
	CP	#25
	RET	NC
	LD	(#0XC002 + #BlinkTmpFirst - #OrgAddress),A
	LD	A,B
	LD	(#0XC002 + #BlinkTmpCount - #OrgAddress),A
	OR	A
	RET	Z
	LD	A,#25
	LD	HL,#0XC002 + #BlinkTmpFirst - #OrgAddress
	SUB	(HL)
	LD	HL,#0XC002 + #BlinkTmpCount - #OrgAddress
	CP	(HL)
	JR	NC,BlinkDeleteRows.CLAMP
	LD	(HL),A
BlinkDeleteRows.CLAMP:
	CALL	BlinkSaveAndClearFlags
	LD	B,#25
	LD	C,#0
BlinkDeleteRows.LP:
	LD	A,C
	LD	HL,#0XC002 + #BlinkTmpFirst - #OrgAddress
	CP	(HL)
	JR	C,BlinkDeleteRows.SAME
	LD	A,#25
	LD	HL,#0XC002 + #BlinkTmpCount - #OrgAddress
	SUB	(HL)
	LD	D,A
	LD	A,C
	CP	D
	JR	NC,BlinkDeleteRows.BLANK
	LD	A,C
	LD	HL,#0XC002 + #BlinkTmpCount - #OrgAddress
	ADD	A,(HL)
	JR	BlinkDeleteRows.COPY
BlinkDeleteRows.SAME:
	LD	A,C
BlinkDeleteRows.COPY:
	LD	HL,#0XC002 + #BlinkTemp - #OrgAddress
	LD	E,A
	LD	D,#0
	ADD	HL,DE
	LD	A,(HL)
	JR	BlinkDeleteRows.STORE
BlinkDeleteRows.BLANK:
	XOR	A
BlinkDeleteRows.STORE:
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress
	LD	E,C
	LD	D,#0
	ADD	HL,DE
	LD	(HL),A
	INC	C
	DJNZ	BlinkDeleteRows.LP
	CALL	BlinkRecount
	RET

BlinkCopyPage:
	LD	A,#0x01
	LD	(#0XC002 + #BlinkNoDup - #OrgAddress),A
	XOR	A
	LD	(#0XC002 + #HMMM_CMD.SXL - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.SXH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.SYL - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.SYH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DXL - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DXH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DYL - #OrgAddress),A
	LD	A,#0x01
	LD	(#0XC002 + #HMMM_CMD.DYH - #OrgAddress),A
	XOR	A
	LD	(#0XC002 + #HMMM_CMD.NXL - #OrgAddress),A
	LD	A,#0x01
	LD	(#0XC002 + #HMMM_CMD.NXH - #OrgAddress),A
	XOR	A
	LD	(#0XC002 + #HMMM_CMD.CLR - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.ARG - #OrgAddress),A
	LD	A,#0xD0
	LD	(#0XC002 + #HMMM_CMD.CMD - #OrgAddress),A
	; First 212 lines: page 0 Y 0..211 -> page 1 Y 256..467
	LD	A,#0xD4
	LD	(#0XC002 + #HMMM_CMD.NYL - #OrgAddress),A
	XOR	A
	LD	(#0XC002 + #HMMM_CMD.NYH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.SYL - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.SYH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DYL - #OrgAddress),A
	LD	A,#0x01
	LD	(#0XC002 + #HMMM_CMD.DYH - #OrgAddress),A
	CALL	DO_HMMM
	LD	A,#0x01
	LD	(#0XC002 + #HMMM_CMD.SXH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DXH - #OrgAddress),A
	CALL	DO_HMMM
	; Remaining 44 lines: page 0 Y 212..255 -> page 1 Y 468..511
	LD	A,#0x2C
	LD	(#0XC002 + #HMMM_CMD.NYL - #OrgAddress),A
	XOR	A
	LD	(#0XC002 + #HMMM_CMD.NYH - #OrgAddress),A
	LD	A,#0xD4
	LD	(#0XC002 + #HMMM_CMD.SYL - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.SYH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DYL - #OrgAddress),A
	LD	A,#0x01
	LD	(#0XC002 + #HMMM_CMD.DYH - #OrgAddress),A
	XOR	A
	LD	(#0XC002 + #HMMM_CMD.SXH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DXH - #OrgAddress),A
	CALL	DO_HMMM
	LD	A,#0x01
	LD	(#0XC002 + #HMMM_CMD.SXH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DXH - #OrgAddress),A
	CALL	DO_HMMM
	CALL	V9938_WaitCmd
	XOR	A
	LD	(#0XC002 + #BlinkNoDup - #OrgAddress),A
	RET

BlinkEnable:
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	RET	NZ
	LD	A,(#VDP_08)
	OR	#0b00000010			; Disable sprites while page 1 is a bitmap
	LD	(#VDP_08),A
	DI
	OUT	(#0x99),A
	LD	A,#0x80+8
	OUT	(#0x99),A
	EI
	CALL	BlinkCopyPage
	DI
	LD	A,#0x3F
	OUT	(#0x99),A
	LD	A,#0x80+2
	OUT	(#0x99),A
	LD	A,#0x33
	OUT	(#0x99),A
	LD	A,#0x80+13
	OUT	(#0x99),A
	EI
	LD	A,#0x01
	LD	(#0XC002 + #BlinkActive - #OrgAddress),A
	RET

BlinkDisable:
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	PUSH	AF
	DI
	LD	A,#0x00
	OUT	(#0x99),A
	LD	A,#0x80+13
	OUT	(#0x99),A
	LD	A,#0x1F
	OUT	(#0x99),A
	LD	A,#0x80+2
	OUT	(#0x99),A
	EI
	XOR	A
	LD	(#0XC002 + #BlinkActive - #OrgAddress),A
	LD	(#0XC002 + #BlinkRows - #OrgAddress),A
	LD	(#0XC002 + #BlinkPageY - #OrgAddress),A
	LD	(#0XC002 + #BlinkNoDup - #OrgAddress),A
	LD	HL,#0XC002 + #BlinkRowFlag - #OrgAddress
	LD	B,#0x19
BlinkDisable.LP:
	LD	(HL),A
	INC	HL
	DJNZ	BlinkDisable.LP
	POP	AF
	OR	A
	RET	Z
	; Page 1 overwrote the sprite tables. Restore them now that page 0
	; is displayed again, then restore the cursor state.
	CALL	V9938_InitCursor
	CALL	V9938_CursorColor
	LD	A,(#0XC002 + #CursorOn - #OrgAddress)
	OR	A
	JR	Z,BlinkDisable.CURSOROFF
	LD	A,#0x01
	LD	(#0XC002 + #CursorUpdt - #OrgAddress),A
	CALL	V9938_SetCursorX
	CALL	V9938_SetCursorY
	RET
BlinkDisable.CURSOROFF:
	CALL	DisCursorSub
	RET

; Apply underline/strike rows to the 24-byte color buffer used by blink.
; Concealed cells stay blank.
DecorateBlinkBuf:
	LD	A,(#0XC002 + #Concealed - #OrgAddress)
	OR	A
	RET	NZ
	LD	A,(#TextDecor)
	OR	A
	RET	Z
	BIT	2,A
	JR	Z,DecorateBlinkBuf.NoStrike
	LD	A,(#0XC002 + #ColorTable - #OrgAddress + 3)
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 12),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 13),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 14),A
DecorateBlinkBuf.NoStrike:
	LD	A,(#TextDecor)
	BIT	0,A
	JR	Z,DecorateBlinkBuf.NoUnder
	LD	A,(#0XC002 + #ColorTable - #OrgAddress + 3)
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 21),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 22),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 23),A
DecorateBlinkBuf.NoUnder:
	LD	A,(#TextDecor)
	BIT	1,A
	JR	Z,DecorateBlinkBuf.Done
	LD	A,(#0XC002 + #ColorTable - #OrgAddress + 3)
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 15),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 16),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 17),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 21),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 22),A
	LD	(#0XC002 + #BlinkGlyphBuf - #OrgAddress + 23),A
DecorateBlinkBuf.Done:
	RET


V9938_PrintCharBlink:
	LD	DE,#0XC002 + #BlinkGlyphBuf - #OrgAddress
	LD	A,(#0XC002 + #BlinkChar - #OrgAddress)
	CP	#0x20
	JR	Z,V9938_PrintCharBlink.SPC
	LD	A,(#0XC002 + #Concealed - #OrgAddress)
	OR	A
	JR	NZ,V9938_PrintCharBlink.SPC
	LD	A,(#0XC002 + #BlinkChar - #OrgAddress)
	CP	#0xDB
	JR	Z,V9938_PrintCharBlink.FIL
	LD	DE,#FontData
	LD	A,(#0XC002 + #BlinkChar - #OrgAddress)
	LD	L,A
	LD	H,#0
	ADD	HL,HL
	ADD	HL,HL
	ADD	HL,HL
	ADD	HL,DE
	LD	DE,#0XC002 + #BlinkGlyphBuf - #OrgAddress
	LD	B,#8
V9938_PrintCharBlink.ROW:
	LD	A,(HL)
	AND	#0b11000000
	RLCA
	RLCA
	CALL	BlinkColorLookup
	LD	(DE),A
	INC	DE
	LD	A,(HL)
	AND	#0b00110000
	RRCA
	RRCA
	RRCA
	RRCA
	CALL	BlinkColorLookup
	LD	(DE),A
	INC	DE
	LD	A,(HL)
	AND	#0b00001100
	RRCA
	RRCA
	CALL	BlinkColorLookup
	LD	(DE),A
	INC	DE
	INC	HL
	DJNZ	V9938_PrintCharBlink.ROW
	JR	V9938_PrintCharBlink.SEND
V9938_PrintCharBlink.SPC:
	LD	A,(#0XC002 + #ColorTable - #OrgAddress+0)
	LD	B,#24
V9938_PrintCharBlink.SPC.LP:
	LD	(DE),A
	INC	DE
	DJNZ	V9938_PrintCharBlink.SPC.LP
	JR	V9938_PrintCharBlink.SEND
V9938_PrintCharBlink.FIL:
	LD	A,(#0XC002 + #ColorTable - #OrgAddress+3)
	LD	B,#24
V9938_PrintCharBlink.FIL.LP:
	LD	(DE),A
	INC	DE
	DJNZ	V9938_PrintCharBlink.FIL.LP
V9938_PrintCharBlink.SEND:
	CALL	DecorateBlinkBuf
	XOR	A
	LD	(#0XC002 + #HMMC_CMD.DYH - #OrgAddress),A
	LD	A,(#0XC002 + #BlinkGlyphBuf - #OrgAddress)
	LD	(#0XC002 + #HMMC_CMD.CLR - #OrgAddress),A
	CALL	DO_HMMC
	LD	HL,#0XC002 + #BlinkGlyphBuf - #OrgAddress+1
	LD	BC,#0x179B
V9938_PrintCharBlink.SEND0:
	LD	A,(HL)
	OUT	(C),A
	INC	HL
	DJNZ	V9938_PrintCharBlink.SEND0
	LD	A,(#0XC002 + #BlinkCellOff - #OrgAddress)
	OR	A
	JR	Z,V9938_PrintCharBlink.PAGE1
	LD	A,(#0XC002 + #ColorTable - #OrgAddress+0)
	LD	HL,#0XC002 + #BlinkGlyphBuf - #OrgAddress
	LD	B,#24
V9938_PrintCharBlink.FILL1:
	LD	(HL),A
	INC	HL
	DJNZ	V9938_PrintCharBlink.FILL1
V9938_PrintCharBlink.PAGE1:
	LD	A,#0x01
	LD	(#0XC002 + #HMMC_CMD.DYH - #OrgAddress),A
	LD	A,(#0XC002 + #BlinkGlyphBuf - #OrgAddress)
	LD	(#0XC002 + #HMMC_CMD.CLR - #OrgAddress),A
	CALL	DO_HMMC
	LD	HL,#0XC002 + #BlinkGlyphBuf - #OrgAddress+1
	LD	BC,#0x179B
V9938_PrintCharBlink.SEND1:
	LD	A,(HL)
	OUT	(C),A
	INC	HL
	DJNZ	V9938_PrintCharBlink.SEND1
	XOR	A
	LD	(#0XC002 + #HMMC_CMD.DYH - #OrgAddress),A
	RET


V9938_ScrollUp:
	PUSH	HL
	LD	A,#25
	LD	B,#0					;Indicates to use background color
	CALL	V9938_ClearLine
	; OPJ - To avoid previous lines to show in the bottom when rolling multiple lines
	LD	B,#1					;Indicates to use border color
	CALL	V9938_ClearTop
	POP	HL
	LD	A,(#VDP_23)
	ADD	#0x08
	LD	(#VDP_23),A
	DI
	OUT	(#0x99),A
	LD	A,#0x80+23
	OUT	(#0x99),A
	EI
	CALL	BlinkShiftRowsUp
	RET


V9938_ScrollDown:
	PUSH	HL
	LD	A,#24
	LD	B,#1					;Indicates to use border color
	CALL	V9938_ClearLine
	POP	HL
	LD	A,(#VDP_23)
	SUB	#0x08
	LD	(#VDP_23),A
	DI
	OUT	(#0x99),A
	LD	A,#0x80+23
	OUT	(#0x99),A
	EI
	; Make sure the first line now has the correct color attribute
	LD	B,#0					;Indicates to use background color
	CALL	V9938_ClearTop
	CALL	BlinkShiftRowsDown
	RET



V9938_SetCursorX:
	XOR	A
	LD	(#WrapPending),A		; A cursor move cancels a pending wrap
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	LD	B,A
	ADD	A,A
	ADD	A,B
	ADD	A,#8					; Border offset 16 pixels
	LD	(#0XC002 + #SPRITEPOS.X - #OrgAddress),A
	ADD	A,A						; HMMC work with real pixel count, not double pixels
	LD	(#0XC002 + #HMMC_CMD.DXL - #OrgAddress),A
	LD	A,#0					; Do not want to change carry
	JR	NC,V9938_SetCursorX.SETDXH
	INC	A						; If carry it is 1
V9938_SetCursorX.SETDXH:	
	LD	(#0XC002 + #HMMC_CMD.DXH - #OrgAddress),A	
	LD	A,(#0XC002 + #CursorUpdt - #OrgAddress)			; If cursor is being updated, update its position in the table
	OR	A
	RET	Z
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	RET	NZ					; Do not touch page 1's sprite-table area
	;SET VDP TO WRITE @ #0x1F601 - Attribute Table
	LD	A,#0b00000111			; A16, A15 and A14 set to 1
	LD	(#VDP_14),A				; Save our value
	DI
	OUT	(#0x99),A				; Send value	
	LD	A,#0x80+14
	OUT	(#0x99),A				; Write in register
	LD	A,#0b00000001			; Now A7 to A0, all 0's
	OUT	(#0x99),A				; Low Address
	LD	A,#0b01110110			; Write (bit 6), A13/A12 to 1(1F) / A11 to 0 and A10/A9 to 1 and A8 to 0 (6)
	OUT	(#0x99),A				; High Address		
	; X Position
	LD	A,(#0XC002 + #SPRITEPOS.X - #OrgAddress)	
	OUT	(#0x98),A				; Set X
	EI
	RET



V9938_SetCursorY:
	XOR	A
	LD	(#WrapPending),A		; A cursor move cancels a pending wrap
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	B,A						; Copy IYL to B
	LD	A,(#VDP_23)				; Get current vertical offset
	ADD	A,B						; Add our IYL to it
	LD	(#0XC002 + #HMMC_CMD.DYL - #OrgAddress),A
	LD	A,(#0XC002 + #CursorUpdt - #OrgAddress)			; If cursor is being updated, update its position in the table
	OR	A
	RET	Z
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	RET	NZ					; Do not touch page 1's sprite-table area
	;SET VDP TO WRITE @ #0x1F600 - Attribute Table
	LD	A,#0b00000111			; A16, A15 and A14 set to 1
	LD	(#VDP_14),A				; Save our value
	DI
	OUT	(#0x99),A				; Send value	
	LD	A,#0x80+14
	OUT	(#0x99),A				; Write in register
	LD	A,#0b00000000			; Now A7 to A0, all 0's
	OUT	(#0x99),A				; Low Address
	LD	A,#0b01110110			; Write (bit 6), A13/A12 to 1(1F) / A11 to 0 and A10/A9 to 1 and A8 to 0 (6)
	OUT	(#0x99),A				; High Address		
	; Y Position
	LD	A,(#0XC002 + #HMMC_CMD.DYL - #OrgAddress)
	LD	B,A						; Copy IYL to B
	OUT	(#0x98),A				; Set Y
	EI
	RET


V9938_ClearLine:
	LD	C,#1
V9938_ClearBlock:
;
; A <- SourceRow
; B <- 0 fill w/ back color otherwise fill w/ border color
; C <- Rows
;
	PUSH	AF
	PUSH	BC
	LD	A,C
	OR	A
	JR	NZ,V9938_ClearBlock.OK
	POP	BC
	POP	AF
	RET							; C=0 would make HMMV NY=1024
V9938_ClearBlock.OK:
	POP	BC
	POP	AF
	PUSH	AF
	PUSH	BC
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; Number of lines * 8 = position of the last line
	LD	A,C
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; Will paint a rectangle with C*8 pixels on the Y axys
	XOR	A
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A
	LD	A,#0xE0
	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A
	LD	A,#0x01
	LD	(#0XC002 + #HMMV_CMD.NXH - #OrgAddress),A		; The rectangle is 480 pixels on the X axis
	LD	A,B
	OR	A
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	JR	Z,V9938_ClearBlock.Cont
	LD	A,(#0XC002 + #BorderColor - #OrgAddress)
V9938_ClearBlock.Cont:
	LD	(#0XC002 + #ClearColor - #OrgAddress),A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	B,A
	LD	A,(#0XC002 + #ClearColor - #OrgAddress)
	OR	B						; Adjust color in the right format
	LD	(#0XC002 + #HMMV_CMD.CLR - #OrgAddress),A		; Color to paint the rectangle
	CALL	DO_HMMV
	POP	BC
	POP	AF
	CALL	BlinkClearRows
	RET


; OPJ - To avoid previous lines to show in the bottom when rolling multiple lines
V9938_ClearTop:
	XOR	A
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; position of the first line
	LD	A,#0x08
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; Will paint a rectangle with 8 pixels on the Y axys
	XOR	A
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A
	LD	A,#0xE0
	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A
	LD	A,#0x01
	LD	(#0XC002 + #HMMV_CMD.NXH - #OrgAddress),A		; The rectangle is 480 pixels on the X axis
	LD	A,B
	OR	A
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	JR	Z,V9938_ClearTop.Cont
	LD	A,(#0XC002 + #BorderColor - #OrgAddress)
V9938_ClearTop.Cont:
	LD	(#0XC002 + #ClearColor - #OrgAddress),A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	B,A
	LD	A,(#0XC002 + #ClearColor - #OrgAddress)
	OR	B						; Adjust color in the right format
	LD	(#0XC002 + #HMMV_CMD.CLR - #OrgAddress),A		; Color to paint the rectangle
	JP	DO_HMMV


V9938_ClearScreen:
	CALL	BlinkDisable		; Stop page flipping and clear blink rows
	CALL	V9938_WaitCmd		; Make sure VDP is not processing any command
	DI
	;OPJ - Set border color same as back color
	LD	A,(#0XC002 + #BackColor - #OrgAddress)			; Text1 and Text2 color 15, Border and Background color 0
	LD	(#0XC002 + #BorderColor - #OrgAddress),A			; Save the new border color
	LD	(#VDP_07),A
	OUT	(#0x99),A
	LD	A,#0x80+7
	OUT	(#0x99),A				; Write to register 7
	;OPJ - End
	LD	A,#0x24
	OUT	(#0x99),A
	LD	A,#0x91
	OUT	(#0x99),A				; Indirect access to registers, starting at #36
	EI
	LD	C,#0x9B					;Now indirect writes starting at register 36
	XOR	A
	OUT	(C),A					; DXL = 0
	NOP
	OUT	(C),A					; DXH = 0
	NOP
	OUT	(C),A					; DYL = 0
	NOP
	OUT	(C),A					; DYH = 0
	NOP
	OUT	(C),A					; NXL  = 0
	LD	A,#0x02
	OUT	(C),A					; NXH = 2 (512 dots)
	XOR	A
	OUT	(C),A					; NYL = 0
	INC	A
	OUT	(C),A					; NYH = 1 (256 dots)
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	B,A
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	OR	B
	OUT	(C),A					; CLR
	LD	A,#0x00
	OUT	(C),A					; ARG
	LD	A,#0xC0
	OUT	(C),A					; CMD
	RET

V9938_InsertChars:
	; Number of characters to insert in C
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)			;
	LD	B,A						; Cursor column in B
	ADD	A,C						; Lets Check if cursor pos + inserted characters equals or exceed a line limit
	CP	#80						; If cursor+insert reaches/passes column 80, erase to end
	JP	NC,V9938_ErLin0			; If no carry, no need to move blocks, we can just use a line deletion that will be way faster
	; If here cursor pos + inserted characters less than a line, so we need to do the following:
	; - Calculate the size of the block to move (End of screen - (Cursor Position + Inserted Chars))
	; - Move the block (it should be a move to the left, from right edge - inserted chars
	; - Erase # of Inserted Chars beginning in the cursor position
	LD	A,#79
	SUB	A,B						; Ok, how many characters do we have including the one in cursor?
	SUB	A,C						; And this is how many characters we need to move to cursor position + inserted chars
	INC	A
	LD	B,A						; B contains character width of block being moved
	ADD	A,A
	ADD	A,B						; Multiply it by 3, number of "double pixels" (6 pixel width, 3 double pixels width)
	ADD	A,A						; And now double it to adjust, length is in pixels
	LD	(#0XC002 + #HMMM_CMD.NXL - #OrgAddress),A		; Store as NX lower byte
	LD	A,#0x00					; Probably will be 0 NX higher byte
	JR	NC,V9938_InsChr.NXH		; But if carry, means it is 1
	INC	A						; If carry, NXh is 1
V9938_InsChr.NXH:
	LD	(#0XC002 + #HMMM_CMD.NXH - #OrgAddress),A		; Store it
	LD	A,#0x08
	LD	(#0XC002 + #HMMM_CMD.NYL - #OrgAddress),A		; A line has 8 pixels, so NYL is 8
	; No need to change NYH, always 0	
	LD	A,C
	ADD	A,A
	ADD	A,C
	LD	D,A						; Number of chars to insert *3 in D	
	LD	A,#0xEE					; Rightmost edge in pixels is 0x01DE
	LD	(#0XC002 + #HMMM_CMD.DXL - #OrgAddress),A		; Now destination is rightmost edge
	LD	A,#0x01					; Rightmost edge in pixels is 0x01DE
	LD	(#0XC002 + #HMMM_CMD.DXH - #OrgAddress),A		; Now destination is rightmost edge
	LD	A,#247					; Rightmost edge in double pixels 239 + 8 pixels from the border = 247
	SUB	A,D						; This is our source, rightmost edge - number of chars to insert
	ADD	A,A						; Multiply by 2
	LD	(#0XC002 + #HMMM_CMD.SXL - #OrgAddress),A		; Save source
	LD	A,#0x00					; XH could be 0
	JR	NC,V9938_InsChr.SXH		; If no carry, it is 0
	INC	A						; Otherwise it is 1
V9938_InsChr.SXH:
	LD	(#0XC002 + #HMMM_CMD.SXH - #OrgAddress),A		; Save XH
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Current cursor line
	ADD	A,A
	ADD	A,A
	ADD	A,A						; Multiply it by 8, it is the first line of that character line (8 pixels high character)
	LD	B,A						; Copy Y to B
	LD	A,(#VDP_23)				; Get current vertical offset
	ADD	A,B						; Add our Y to it
	LD	(#0XC002 + #HMMM_CMD.DYL - #OrgAddress),A		; This is the Y destination
	LD	(#0XC002 + #HMMM_CMD.SYL - #OrgAddress),A		; As well as the Y source
	LD	A,#0x04					; We need the direction of move to be to the left, otherwise it won't work properly
	LD	(#0XC002 + #HMMM_CMD.ARG - #OrgAddress),A		;
	PUSH	BC					; Save Number of chars to insert
	CALL	DO_HMMM				; All set, let's move
	POP	BC						; Restore Number of chars to insert
	; Number of chars to erase (where characters will be inserted) is in C, ErChar will do the rest and return
	JP	V9938_ErChar0			



	; Observing Windows 10 terminal behavior as well as XTERM, Del Char only deletes characters in the same line
	; Lines below are left untouched even if # of chars to delete surpass the # of chars in the line, and it does
	; not shift lines below up. 
V9938_DelChr:
	LD	C,A						; Number of characters to delete in C
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)			;
	LD	B,A						; Cursor column in B
	ADD	A,C						; Lets Check if cursor pos + deleted characters equals or exceed a line limit
	CP	#80						; If cursor+delete reaches/passes column 80, erase to end
	JP	NC,V9938_ErLin0			; If no carry, no need to move blocks, we can just use a line deletion that will be way faster
	; If here cursor pos + deleted characters less than a line, so we need to do the following:
	; - Calculate the size of the block to move (End of screen - (Cursor Position + Deleted Chars))
	; - Move the block
	; - Erase # of Deleted Chars after the end of the block
	LD	A,#80
	SUB	A,B						; Ok, how many characters do we have including the one in cursor?
	SUB	A,C						; And this is how many characters we need to copy to cursor position
	PUSH	AF					; Save this, we will use it later to delete characters by fake positioning cursor @ cursor pos + moved characters and deleting from there to the end of line :)
	LD	B,A						; B contains character width of block being moved
	ADD	A,A
	ADD	A,B						; Multiply it by 3, number of "double pixels" (6 pixel width, 3 double pixels width)
	ADD	A,A						; And now double it to adjust lsb not considered
	LD	(#0XC002 + #HMMM_CMD.NXL - #OrgAddress),A		; Store as NX lower byte
	LD	A,#0x00					; Probably will be 0 NX higher byte
	LD	(#0XC002 + #HMMM_CMD.ARG - #OrgAddress),A		; Take this chance to load CMD ARG we need for this operation (00)
	JR	NC,V9938_DelChr.NXH		; But if carry, means it is 1
	INC	A						; If carry, NXh is 1
V9938_DelChr.NXH:
	LD	(#0XC002 + #HMMM_CMD.NXH - #OrgAddress),A		; Store it
	LD	A,#0x08
	LD	(#0XC002 + #HMMM_CMD.NYL - #OrgAddress),A
	; No need to change NYH, always 0
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	LD	B,A
	ADD	A,A
	ADD	A,B						; Just adjust to count of "double pixels", HMMM function will handle DXH and shifting it
	LD	D,A						; Save A in D
	ADD	#0x08					; Add 8 to X (A) - Border of 16 pixels
	ADD	A,A						; Multiply by 2
	LD	(#0XC002 + #HMMM_CMD.DXL - #OrgAddress),A		; Destination is current cursor position
	LD	A,#0x00					; XH could be 0
	JR	NC,V9938_DelChr.DXH		; If no carry, it is 0
	INC	A						; Otherwise it is 1
V9938_DelChr.DXH:
	LD	(#0XC002 + #HMMM_CMD.DXH - #OrgAddress),A		; Save XH	
	LD	A,C						; Now source is what is in D + 3 times what is in C
	ADD	A,A
	ADD	A,C						; A contains 3xdeleted characters
	ADD A,D						; + cursor position, this is the position of source X :D
	ADD	#0x08					; Add 8 to X (A) - Border of 16 pixels
	ADD	A,A						; Multiply by 2
	LD	(#0XC002 + #HMMM_CMD.SXL - #OrgAddress),A		; Source is current cursor position + deleted characters
	LD	A,#0x00					; XH could be 0
	JR	NC,V9938_DelChr.SXH		; If no carry, it is 0
	INC	A						; Otherwise it is 1
V9938_DelChr.SXH:
	LD	(#0XC002 + #HMMM_CMD.SXH - #OrgAddress),A		; Save XH
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Current cursor line
	ADD	A,A
	ADD	A,A
	ADD	A,A						; Multiply it by 8, it is the first line of that character line (8 pixels high character)
	LD	B,A						; Copy Y to B
	LD	A,(#VDP_23)				; Get current vertical offset
	ADD	A,B						; Add our Y to it
	LD	(#0XC002 + #HMMM_CMD.DYL - #OrgAddress),A		; This is the Y destination
	LD	(#0XC002 + #HMMM_CMD.SYL - #OrgAddress),A		; As well as the Y source
	CALL	DO_HMMM				; All set, let's move
	POP	BC						; What we need to Add to Cursor is restored in B
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)			; Current Cursor Column
	ADD	A,B						; Our fake cursor position
	JP	V9938_ErLin0.1			; Erase Line, but using what is in A, our fake cursor position, and return to processing after done	
V9938_DelChr.SL:	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP	


V9938_ErDis0:
	CALL 	V9938_ErDis0Sub
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP
V9938_ErDis0Sub:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	LD	B,A
	ADD	A,A
	ADD	A,B
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A		; DX = Number of column * 3 (this mode has doubled pixels in X axis)
	LD	B,A
	LD	A,#240					; We draw up to 240 double-pixels (6 pixels wide characters * 80 columns)
	SUB	A,B						; Except the  pixels data up to the cursor position
	ADD	A,A						; And now double  it
	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A		; Store as NX lower byte
	LD	A,#0x00					; Probably will be 0 NX higher byte
	JR	NC,V9938_ErDis0.NXH		; But if carry, means it is 1
	INC	A						; If carry, NXh is 1
V9938_ErDis0.NXH:	
	LD	(#0XC002 + #HMMV_CMD.NXH - #OrgAddress),A		; Store it
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Now get the row / line
	ADD	A,A						; 8 pixels height each character, multiply it per 8
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; This is the Y axys start
	LD	A,#0x08				
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; To clear a single line it is 8 pixels height number of dots height
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	B,A
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	OR	B						; Adjust color in the right format
	LD	(#0XC002 + #HMMV_CMD.CLR - #OrgAddress),A		; Color to paint the rectangle
	CALL	DO_HMMV				; Aaaand.... Clear!
	; Now, do we need to clear below cursor?
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Let's see how many pixels we need to fill
	LD	B,A						; Now get the row / line in B
	LD	A,#24					; Up to 25 lines, 0 is first, 24 is the 25th line
	SUB	A,B						; Let's check how many extra lines need to be cleared
	RET	Z						; If last line, done
	; Not last, so multiply it per 8
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; To clear remaining lines it is 8 pixels height multiplied by number of lines
	XOR	A					 	
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A		; DXL 0
	LD	A,#0xE0					; We draw 240 double-pixels (6 pixels wide characters * 80 columns), 480 pixels, 0x01E0
	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A		; Store as NX lower byte
	LD	A,#1
	LD	(#0XC002 + #HMMV_CMD.NXH - #OrgAddress),A		; Store NX higher byte
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Now get the row / line
	INC	A						; Next line
	ADD	A,A						; 8 pixels height each character, multiply it per 8
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; This is the Y axys start
	CALL	DO_HMMV				; Aaaand.... Clear!	
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	LD	B,A
	INC	A
	LD	C,A
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	OR	A
	JR	NZ,V9938_ErDis0.MAP
	LD	C,B
V9938_ErDis0.MAP:
	LD	A,#25
	SUB	C
	LD	B,A
	LD	A,C
	LD	C,B
	CALL	BlinkClearRows
	RET
	


V9938_ErDis1:
	XOR	A
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A		; DX = Beginning of line, 0
	LD	(#0XC002 + #HMMV_CMD.DXH - #OrgAddress),A		; DX = Beginning of line, 0
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	INC	A						; Include the cursor cell
	LD	B,A
	ADD	A,A
	ADD	A,B						; Column * 6 = X coordinate of current cursor position
	ADD	A,A						; And now double  it
	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A		; Store as NX lower byte
	LD	A,#0x00					; Probably will be 0 NX higher byte
	JR	NC,V9938_ErDis1.NXH		; But if carry, means it is 1
	INC	A						; If carry, NXh is 1
V9938_ErDis1.NXH:
	LD	(#0XC002 + #HMMV_CMD.NXH - #OrgAddress),A		; Store it
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Now get the row / line
	ADD	A,A						; 8 pixels height each character, multiply it per 8
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; This is the Y axys start
	LD	A,#0x08				
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; To clear a single line it is 8 pixels height number of dots height
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	B,A
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	OR	B						; Adjust color in the right format
	LD	(#0XC002 + #HMMV_CMD.CLR - #OrgAddress),A		; Color to paint the rectangle
	CALL	DO_HMMV				; Aaaand.... Clear!
	; Now, do we need to clear above cursor?
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Let's see how many pixels we need to fill
	OR	A						; First row/line?
	JR	Z,V9938_ErDis1.SL		; If first line, done
	; Not first, so multiply it per 8
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; To clear remaining lines it is 8 pixels height multiplied by number of lines - 1 (which is cursor row)
	XOR	A					
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; DYL, DXL ,DXH 0
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A
	LD	(#0XC002 + #HMMV_CMD.DXH - #OrgAddress),A
	LD	A,#0xE0					; We draw 240 double-pixels (6 pixels wide characters * 80 columns), 480 pixels, 0x01E0
	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A		; Store as NX lower byte
	LD	A,#1
	LD	(#0XC002 + #HMMV_CMD.NXH - #OrgAddress),A		; Store NX higher byte
	CALL	DO_HMMV				; Aaaand.... Clear!	
V9938_ErDis1.SL:
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)
	OR	A
	JR	Z,V9938_ErDis1.SL.DONE
	LD	C,A
	XOR	A
	CALL	BlinkClearRows
V9938_ErDis1.SL.DONE:
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


V9938_ErChar0:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)			; Will start from current column
	LD	B,A
	ADD	A,A
	ADD	A,B						; A has column * 3
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A		; Store in the destination X
	LD	A,C						; Characters to delete in C
	ADD	A,A
	ADD	A,C					
	ADD	A,A						; And now double it, chars * 6
	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A		; This is the number of pixels to erase
	LD	A,#0x00					; High byte could be 0
	JR	NC,V9938_ErChar0.NXH	; If did not carry, it is
	INC	A						; Otherwise it is 1
V9938_ErChar0.NXH:	
	LD	(#0XC002 + #HMMV_CMD.NXH - #OrgAddress),A		; High Byte number of pixels to erase
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Now calculate destination Y
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; Row * 8 is the Y position
	LD	A,#0x08
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; And delete 8 pixels in Y direction, one line
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	B,A
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	OR	B						; Adjust color in the right format
	LD	(#0XC002 + #HMMV_CMD.CLR - #OrgAddress),A		; Color to paint the rectangle
	CALL	DO_HMMV				; And erase this
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


V9938_ErLin0:
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)			; Will start from current column
V9938_ErLin0.1:
	CP	#80						; Column 80 means nothing left to erase
	JR	C,V9938_ErLin0.OK
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP
V9938_ErLin0.OK:
	LD	B,A						; Cursor column in B
	ADD	A,A
	ADD	A,B						; A has column * 3
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A		; Store in the destination X
	LD	B,A						; Save it in B (this is a value in double pixels)
	LD	A,#240					; 240 double pixels is a line width (80x6)
	SUB	A,B						; Subtract the total width from the current width 
	ADD	A,A						; Now this information is need in real pixels, so double it
	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A		; And this the X axys lenght of the command
	LD	A,#0x00					; High Byte could be 0
	JR	NC,V9938_ErLin0.NXH		; And it is zero if no carry
	INC	A						; Ok, carry, so it is 1
V9938_ErLin0.NXH:	
	LD	(#0XC002 + #HMMV_CMD.NXH - #OrgAddress),A		; High Byte of X axys lenght
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Now get the current line
	ADD	A,A
	ADD	A,A
	ADD	A,A						; Multiply per 8 as each line is 8 pixelslarge
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; This is the destination Y
	LD	A,#0x08
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; a line is 8 pixes, so this the Y axys lenght of the command
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	B,A
	LD	A,(#0XC002 + #BackColor - #OrgAddress)
	OR	B						; Adjust color in the right format
	LD	(#0XC002 + #HMMV_CMD.CLR - #OrgAddress),A		; Color to paint the rectangle
	CALL	DO_HMMV				; and perform the HMMV command to delete it
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


V9938_ErLin1:
	XOR	A
	LD	(#0XC002 + #HMMV_CMD.DXL - #OrgAddress),A
	LD	(#0XC002 + #HMMV_CMD.DXH - #OrgAddress),A
	LD	A,(#0XC002 + #CursorCol - #OrgAddress)
	INC	A						; Include the cursor cell
	LD	B,A
	ADD	A,A
	ADD	A,B
	LD	C,#0
	ADD	A,A
	JR	NC,V9938_ErLin1.CNT
	INC	C
V9938_ErLin1.CNT:	LD	(#0XC002 + #HMMV_CMD.NXL - #OrgAddress),A
	LD	A,C
	JP	V9938_ErLin0.NXH


V9938_ErLin2:
	LD	A,(#0XC002 + #CursorRow - #OrgAddress)			; Clear Entire Line
	LD	B,#0					; Background color
	CALL	V9938_ClearLine
	LD	HL,(#0XC002 + #EndAddress - #OrgAddress)
	JP	PrintText.RLP


V9938_SetColors:
	LD	A,(#0XC002 + #ForeColor - #OrgAddress)			; And get the foreground color
	CP	#8
	JR	NC,V9938_SetColors.NHA	; Already a bright palette index
	LD	A,(#0XC002 + #HiLighted - #OrgAddress)			; Let's check if HiLighted
	OR	A
	LD	A,(#0XC002 + #ForeColor - #OrgAddress)
	JR	Z,V9938_SetColors.NHA	; If not HiLighted, move on
	ADD	#0x08					; Otherwise, use palette colors 8-15
V9938_SetColors.NHA:	LD	B,A ; Ok, palete color index in B
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A						; Multiply by 16 -> Shift left 4 times -> Value in MSB
	OR	B						; And value now in LSB as well, colors are pairs for G6
	LD	(#0XC002 + #FontColor - #OrgAddress),A			; And this is our font color (Fore / Fore)
	LD	A,(#0XC002 + #BackColor - #OrgAddress)			; Do the same to background color
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,A						; Multiply by 16 -> Shift left 4 times -> Value in MSB
	LD	B,A						; B has background color in MSB and 0 in LSB
	LD	A,(#0XC002 + #BackColor - #OrgAddress)			; A has background color in LSB
	OR	B						; And value now in LSB as well, colors are pairs for G6
	LD	(#0XC002 + #ColorTable - #OrgAddress+00),A		; ColorTable 0 -> Background and BackGround
	LD	A,(#0XC002 + #FontColor - #OrgAddress)
	AND	#0x0F					; Foreground color on LSB
	OR	B						; Background color on MSB
	LD	(#0XC002 + #ColorTable - #OrgAddress+01),A		; Color table 1 ->Background and Foreground
	LD	A,(#0XC002 + #FontColor - #OrgAddress)
	AND	#0xF0					; Foreground color on MSB
	LD	B,A						; Move it to B
	LD	A,(#0XC002 + #BackColor - #OrgAddress)			; Background color on LSC
	OR	B
	LD	(#0XC002 + #ColorTable - #OrgAddress+02),A		; Color table 2 -> Foreground and Background
	LD	A,(#0XC002 + #FontColor - #OrgAddress)
	LD	(#0XC002 + #ColorTable - #OrgAddress+03),A		; Color table 3 -> Foreground and Foreground
	;OPJ - Sprite Cursor added
	JP	V9938_CursorColor


V9938_CopyBlockYUp:
;
; A <- HowManyRows
; B <- DestinationRow
; C <- SourceRow
;
; Not really proud of this code, but gonna do for this moment
; There is a possibility of two splits on YMMM of large blocks, one for destination and other
; for source. When both occur at the same time, YMMM code is not handling it properly. And it
; might take a while until I figure out a sane way to do this, so, for the moment, we do it
; every line, as this guarantees that only one of them will cross boundaries, not beautiful
; but it works
	PUSH DE						; Save it, we are gonna mess w/ it and not sure if other code depends on it
	DEC	A						; As it is up, we need to adjust source and dest to figure out the last of each one
	LD	D,A						; Save as we are going to re-use it
	ADD	A,B						; A now has the last destination row
	LD	B,A						; and save it back to B
	LD	A,D						; Back with the value in A
	ADD	A,C						; A now has the last source row
	LD	C,A						; and save it back to C
	LD	A,D						; Back wit how many rows - 1
	INC	A						; How many rows again
	POP	DE						; Restore DE
V9938_CopyBlockYUp.1:
	PUSH	AF					; Save registers, those are going to be messed in CopyBlockYUpLine
	PUSH	BC
	LD	A,#1					; We are going to do line per line
	CALL	V9938_CopyBlockYUpLine
	POP	BC						; Restore Dest and Source
	POP	AF						; Restore how many lines
	DEC	A						; Decrease how many lines
	RET	Z						; If no more lines, done
	DEC	B						; Otherwise, next destination line
	DEC	C						; Next source line to copy
	JP	V9938_CopyBlockYUp.1	; Wash, Rinse and repeat.... :-P


V9938_CopyBlockYUpLine:
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; Will copy a rectangle with A*8 pixels on the Y axis
	LD	D,A						; Save NYL  in D
	DEC	D						; Adjust for our math
	LD	A,C						; Get Source Row
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	HL,(#VDP_23)			; Get current vertical offset
	ADD	A,L						; Add it
	ADD	A,D						; And add how many lines, as we are going from bottom to top, start at the last line
	LD	(#0XC002 + #YMMM_CMD.SYL - #OrgAddress),A		; Source Y coordinate
	LD	H,A						; Save SYL in H
	LD	A,B
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,L						; Add current vertical offset to it
	ADD	A,D						; And add how many lines, as we are going from bottom to top, start at the last line
	LD	(#0XC002 + #YMMM_CMD.DYL - #OrgAddress),A		; To
	; There are three possible splits here:
	; 1st - SY - NY carry.... Then we have to split in two operations with different SY, DY and NY 
	;		1st operation will be: SY and DY as is with NY being the NY - remainder after carry
	;		2nd operation will be: SY as 0, DY as DY - 1st NY and NY being the remainder after carry
	;
	; 2nd - DY - NY carry.... Then we have to split in two operations with different SY, DY and NY 
	;		1st operation will be: SY and DY as is with NY being the NY - remainder after carry
	;		2nd operation will be: DY as 0, SY as SY - 1st NY and NY being the remainder after carry
	;
	; 3rd - 1st and 2nd at the same time.... Then we have to split in three operations with different SY, DY and NY 
	;		First need to figure out which operation will overlap first, DY or NY
	;		
	;		1st operation will be: SY and DY as is with NY being the NY - remainder after carry
	;		2nd operation will be: DY as 0, SY as SY - 1st NY and NY being the remainder after carry
	;
	; Need to test the 1st hypothesis
	LD	A,H						; Source Y coordinate in A
	SUB	A,D						; SY - NY
	JR	C,V9938_CopyBlockYUp.DO1; If Carry, this is split case 1,do it
	LD	A,(#0XC002 + #YMMM_CMD.DYL - #OrgAddress)		; DY
	SUB	A,D						; NY - DY
	; If Carry, this is split case 2,do it
	JR	C,V9938_CopyBlockYUp.DO2
	; Otherwise, it is a single operation so...
	LD	A,#8
	LD	(#0XC002 + #YMMM_CMD.ARG - #OrgAddress),A		; Direction is Up
	LD	(#0XC002 + #YMMM_CMD.DXL - #OrgAddress),A		; And this is our X starting source point as well
	JP	DO_YMMM					; Do the single operation and YMMM will return for us
V9938_CopyBlockYUp.DO1:
	; Here we are, source - number of lines will overflow
	; Whatever is in A now is how much SY we need to do the second time
	LD	B,A						; Save this in B for now
	LD	A,D						; NYL in A
	SUB	A,B						; This is our first NYL
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; First rectangle of split operation
	LD	A,B						; Restore the overflow # of lines
	LD	(#0XC002 + #YMMM_CMD.NYL2 - #OrgAddress),A		; Second rectangle of split operation
	LD	A,#8					; Direction is Up
	LD	(#0XC002 + #YMMM_CMD.ARG - #OrgAddress),A
	LD	(#0XC002 + #YMMM_CMD.DXL - #OrgAddress),A		; And this is our X starting source point as well
	CALL	DO_YMMM				; Do the first operation
	XOR	A
	LD	(#0XC002 + #YMMM_CMD.SYL - #OrgAddress),A		; Second round Source
	LD	A,(#0XC002 + #YMMM_CMD.NYL - #OrgAddress)		; #of lines of 1st operation in A
	LD	B,A						; Save it in B
	LD	A,(#0XC002 + #YMMM_CMD.DYL - #OrgAddress)		; line of 1st operation destination
	SUB	A,B						; Subtract first SYL to it 
	LD	(#0XC002 + #YMMM_CMD.DYL - #OrgAddress),A		; line of 2nd operation destination
	LD	A,(#0XC002 + #YMMM_CMD.NYL2 - #OrgAddress)		; Second rectangle of split operation in A
	OR	A						; Check if zero
	RET	Z						; If it is, dones
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; Save it for next YMMM, so it will be done with DY as 0, SY added w/ # of lines already copied and NYL with the remaining lines to copy
	JP	DO_YMMM					; Do the second operation and then done, so return from there	
V9938_CopyBlockYUp.DO2:
	; Here we are, destination - number of lines will overflow
	; Whatever is in A now is how much NY we need to do the second time
	LD	B,A						; Save this in B for now
	LD	A,D						; NYL in A
	SUB	A,B						; This is our first NYL
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; First rectangle of split operation
	LD	A,B						; Restore the overflow # of lines
	LD	(#0XC002 + #YMMM_CMD.NYL2 - #OrgAddress),A		; Second rectangle of split operation
	LD	A,#8					; Direction is Up
	LD	(#0XC002 + #YMMM_CMD.ARG - #OrgAddress),A
	LD	(#0XC002 + #YMMM_CMD.DXL - #OrgAddress),A		; And this is our X starting source point as well
	CALL	DO_YMMM				; Do the first operation
	XOR	A
	LD	(#0XC002 + #YMMM_CMD.DYL - #OrgAddress),A		; Second round To
	LD	A,(#0XC002 + #YMMM_CMD.NYL - #OrgAddress)		; #of lines of 1st operation in A
	LD	B,A						; Save it in B
	LD	A,(#0XC002 + #YMMM_CMD.SYL - #OrgAddress)		; #of starting source lines of 1st operation in A
	SUB	A,B						; Subtract both
	LD	(#0XC002 + #YMMM_CMD.SYL - #OrgAddress),A		; #of starting source lines of 2nd operation
	LD	A,(#0XC002 + #YMMM_CMD.NYL2 - #OrgAddress)		; Second rectangle of split operation in A
	OR	A						; Check if zero
	RET	Z						; If it is, dones
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; Save it for next YMMM, so it will be done with DY as 0, SY added w/ # of lines already copied and NYL with the remaining lines to copy
	JP	DO_YMMM					; Do the second operation and then done, so return from there


V9938_CopyBlockYDown:
;
; A <- HowManyRows
; B <- SourceRow
; C <- DestinationRow
;
;
; Not really proud of this code, but gonna do for this moment
; There is a possibility of two splits on YMMM of large blocks, one for destination and other
; for source. When both occur at the same time, YMMM code is not handling it properly. And it
; might take a while until I figure out a sane way to do this, so, for the moment, we do it
; every line, as this guarantees that only one of them will cross boundaries, not beautiful
; but it works
	PUSH	AF					; Save registers, those are going to be messed in CopyBlockYUpLine
	PUSH	BC
	LD	A,#1					; We are going to do line per line
	CALL	V9938_CopyBlockYDownLine
	POP	BC						; Restore Dest and Source
	POP	AF						; Restore how many lines
	DEC	A						; Decrease how many lines
	RET	Z						; If no more lines, done
	INC	B						; Otherwise, next destination line
	INC	C						; Next source line to copy
	JP	V9938_CopyBlockYDown	; Wash, Rinse and repeat.... :-P


V9938_CopyBlockYDownLine:
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; Will copy a rectangle with A*8 pixels on the Y axis
	LD	D,A						; Save NYL  in D
	LD	A,B	
	ADD	A,A
	ADD	A,A
	ADD	A,A
	LD	HL,(#VDP_23)			; Get current vertical offset
	ADD	A,L						; Add it
	LD	(#0XC002 + #YMMM_CMD.SYL - #OrgAddress),A		; Source Y coordinate
	LD	E,A						; Save SYL in E
	LD	A,C
	ADD	A,A
	ADD	A,A
	ADD	A,A
	ADD	A,L						; Add current vertical offset to it
	LD	(#0XC002 + #YMMM_CMD.DYL - #OrgAddress),A		; To
	; There are two possible splits here:
	; 1st - SY + NY carry.... Then we have to split in two operations with different SY, DY and NY 
	;		1st operation will be: SY and DY as is with NY being the NY - remainder after carry
	;		2nd operation will be: SY as 0, DY as DY + 1st NY and NY being the remainder after carry
	;
	; 2nd - DY + NY carry.... Then we have to split in two operations with different SY, DY and NY 
	;		1st operation will be: SY and DY as is with NY being the NY - remainder after carry
	;		2nd operation will be: DY as 0, SY as SY + 1st NY and NY being the remainder after carry
	; Need to test the 1s hypothesis
	LD	A,E						; Source Y coordinate in A
	ADD	A,D						; SY + NY
	JR	C,V9938_CopyBlockYDown.DO1	; If Carry, this is split case 1,do it
	LD	A,(#0XC002 + #YMMM_CMD.DYL - #OrgAddress)		; DY
	ADD	A,D						; NY + DY
	JR	C,V9938_CopyBlockYDown.DO2	; If Carry, this is split case 2,do it	
	; Otherwise, it is a single operation so...
	XOR	A
	LD	(#0XC002 + #YMMM_CMD.ARG - #OrgAddress),A		; Direction is down
	LD	A,#8					; Skip the first 16 pixels as those do not matter (our border)
	LD	(#0XC002 + #YMMM_CMD.DXL - #OrgAddress),A		; And this is our X starting source point
	JP	DO_YMMM					; Do the single operation and YMMM will return for us	
V9938_CopyBlockYDown.DO1:
	; Here we are, source + number of lines will overflow
	; Whatever is in A now is how much SY we need to do the second time
	LD	B,A						; Save this in B for now
	LD	A,D						; NYL in A
	SUB	A,B						; This is our first NYL
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; First rectangle of split operation
	LD	A,B						; Restore the overflow # of lines
	LD	(#0XC002 + #YMMM_CMD.NYL2 - #OrgAddress),A		; Second rectangle of split operation
	XOR	A
	LD	(#0XC002 + #YMMM_CMD.ARG - #OrgAddress),A		; Direction is down
	LD	A,#8					; Skip the first 16 pixels as those do not matter (our border)
	LD	(#0XC002 + #YMMM_CMD.DXL - #OrgAddress),A		; And this is our X starting source point
	CALL	DO_YMMM				; Do the first operation
	XOR	A
	LD	(#0XC002 + #YMMM_CMD.SYL - #OrgAddress),A		; Second round Source
	LD	A,(#0XC002 + #YMMM_CMD.NYL - #OrgAddress)		; #of lines of 1st operation in A
	LD	B,A						; Save it in B		
	LD	A,(#0XC002 + #YMMM_CMD.DYL - #OrgAddress)		; line of 1st operation destination
	ADD	A,B						; Add first SYL to it 
	LD	(#0XC002 + #YMMM_CMD.DYL - #OrgAddress),A		; line of 2nd operation destination
	LD	A,(#0XC002 + #YMMM_CMD.NYL2 - #OrgAddress)		; Second rectangle of split operation in A
	OR	A						; Check if zero
	RET	Z						; If it is, dones
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; Save it for next YMMM, so it will be done with DY as 0, SY added w/ # of lines already copied and NYL with the remaining lines to copy
	JP	DO_YMMM					; Do the second operation and then done, so return from there	
V9938_CopyBlockYDown.DO2:
	; Here we are, destination + number of lines will overflow
	; Whatever is in A now is how much NY we need to do the second time
	LD	B,A						; Save this in B for now
	LD	A,D						; NYL in A
	SUB	A,B						; This is our first NYL
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; First rectangle of split operation
	LD	A,B						; Restore the overflow # of lines
	LD	(#0XC002 + #YMMM_CMD.NYL2 - #OrgAddress),A		; Second rectangle of split operation
	XOR	A
	LD	(#0XC002 + #YMMM_CMD.ARG - #OrgAddress),A		; Direction is down
	LD	A,#8					; Skip the first 16 pixels as those do not matter (our border)
	LD	(#0XC002 + #YMMM_CMD.DXL - #OrgAddress),A		; And this is our X starting source point
	CALL	DO_YMMM				; Do the first operation
	XOR	A
	LD	(#0XC002 + #YMMM_CMD.DYL - #OrgAddress),A		; Second round To
	LD	A,(#0XC002 + #YMMM_CMD.NYL - #OrgAddress)		; #of lines of 1st operation in A
	LD	B,A						; Save it in B
	LD	A,(#0XC002 + #YMMM_CMD.SYL - #OrgAddress)		; #of starting source lines of 1st operation in A
	ADD	A,B						; Add both
	LD	(#0XC002 + #YMMM_CMD.SYL - #OrgAddress),A		; #of starting source lines of 2nd operation
	LD	A,(#0XC002 + #YMMM_CMD.NYL2 - #OrgAddress)		; Second rectangle of split operation in A
	OR	A						; Check if zero
	RET	Z						; If it is, dones
	LD	(#0XC002 + #YMMM_CMD.NYL - #OrgAddress),A		; Save it for next YMMM, so it will be done with DY as 0, SY added w/ # of lines already copied and NYL with the remaining lines to copy
	JP	DO_YMMM					; Do the second operation and then done, so return from there
	
	
V9938_WaitCmd:
	LD	A,#0x02
	DI
	OUT	(#0x99),A
	LD	A,#0x80+15
	OUT	(#0x99),A
	IN	A,(#0x99)
	RRA
	LD	A,#0x00
	OUT	(#0x99),A
	LD	A,#0x80+15
	EI
	OUT	(#0x99),A
	RET	NC
	JP	V9938_WaitCmd


DO_HMMC:
	EXX
	DI
	LD	A,#0x24					; Register 36 as value for...
	OUT	(#0x99),A
	LD	A,#0x91					; Register #17 (indirect register access auto increment)
	OUT	(#0x99),A
	EI
	LD	HL,#0XC002 + #HMMC_CMD - #OrgAddress			; The HMMC buffer
	LD	C,#0x9B					; And port for indirect access
	CALL	V9938_WaitCmd		; Wait if any command is pending	
	OUTI						; And now send the buffer
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	DI
	LD	A,#0xAC
	OUT	(#0x99),A
	LD	A,#0x91				
	OUT	(#0x99),A				; Write to register 17 disabling auto incrementing and pointing to #44 (color register), next pixels are sent through R#44
	EI
	EXX
	RET


DO_HMMV:
	LD	A,(#0XC002 + #BlinkNoDup - #OrgAddress)
	OR	A
	JR	NZ,DO_HMMV_RAW
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	JR	Z,DO_HMMV_RAW
	LD	HL,#0XC002 + #HMMV_CMD - #OrgAddress
	LD	DE,#0XC002 + #HMMV_SAVE - #OrgAddress
	LD	BC,#0x000C
	LDIR
	XOR	A
	LD	(#0XC002 + #BlinkPageY - #OrgAddress),A
	CALL	DO_HMMV_RAW
	LD	HL,#0XC002 + #HMMV_SAVE - #OrgAddress
	LD	DE,#0XC002 + #HMMV_CMD - #OrgAddress
	LD	BC,#0x000C
	LDIR
	LD	A,#0x01
	LD	(#0XC002 + #BlinkPageY - #OrgAddress),A
	CALL	DO_HMMV_RAW
	LD	HL,#0XC002 + #HMMV_SAVE - #OrgAddress
	LD	DE,#0XC002 + #HMMV_CMD - #OrgAddress
	LD	BC,#0x000C
	LDIR
	XOR	A
	LD	(#0XC002 + #BlinkPageY - #OrgAddress),A
	RET

DO_HMMV_RAW:
	CALL	V9938_WaitCmd		; Wait if any command is pending
	DI
	LD	A,#0x24					; Register 36 as value for...
	OUT	(#0x99),A
	LD	A,#0x91					; Register #17 (indirect register access auto increment)
	OUT	(#0x99),A
	LD	HL,#0XC002 + #HMMV_CMD - #OrgAddress			; The HMMV buffer
	LD	C,#0x9B					; And port for indirect access
	LD	A,(HL)					; LD DXL in A
	INC	HL
	INC	HL						; HL pointing to DYL
	ADD	#0x08					; Add 8 to DXL (A) - Border of 16 pixels
	ADD	A,A						; Multiply by 2
	OUT	(C),A					; And send DXL to #36
	LD	A,#0x00					; DXH could be 0
	JR	NC,DO_HMMV.DXH			; If no carry, it is 0
	INC	A						; Otherwise it is 1
DO_HMMV.DXH:	
	OUT	(C),A		; And send DXH to #37
	LD	A,(HL)					; Load DYL in A
	INC	HL
	INC	HL						; HL pointing @ NXL
	LD	B,A						; Copy DYL to B
	LD	A,(#0XC002 + #HMMV_CMD.NYL2 - #OrgAddress)		; It's the second step?
	OR	A
	LD	A,(#VDP_23)				; Get current vertical offset
	JR	Z,DO_HMMV.FIRST
	XOR	A
DO_HMMV.FIRST:
	ADD	A,B						; Add our DYL to it
	OUT	(C),A					; Send it to #38
	LD	B,A						; Copy adjusted DYL to B
	LD	A,(#0XC002 + #HMMV_CMD.NYL - #OrgAddress)		; NYL
	ADD	A,B						; Ok, now let's check if there is an overflow
	LD	(#0XC002 + #HMMV_CMD.NYL2 - #OrgAddress),A		; Save just in case it is a split operation :D
	JR	NC,DO_HMMV.ONESTEP		; If not carry, last line is within the page constraints so it is a single step
	JR	Z,DO_HMMV.ONESTEP		; If zero, no second step
	LD	B,A						; This is the remainder
	LD	A,(#0XC002 + #HMMV_CMD.NYL - #OrgAddress)		; NYL
	SUB	A,B						; First step length
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; New NYL	
	;Now finish first step here, and follow-up with a second step
	LD	A,(#0XC002 + #BlinkPageY - #OrgAddress)			; DYH (page 0 or 1)
	OUT	(C),A					; Send it
	OUTI						; And now send the rest of buffer
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	EI
	; Ok, so now for the second step
	XOR	A						; So DY went up to 255, it will now start at 0	
	LD	(#0XC002 + #HMMV_CMD.DYL - #OrgAddress),A		; New DYL
	LD	A,(#0XC002 + #HMMV_CMD.NYL2 - #OrgAddress)		; The remaining lenght at Y
	LD	(#0XC002 + #HMMV_CMD.NYL - #OrgAddress),A		; Now at NYL
	JP	DO_HMMV_RAW				; And go execute the second step, that won't overflow and will exit cleanly :)
DO_HMMV.ONESTEP:
	LD	A,(#0XC002 + #BlinkPageY - #OrgAddress)			; DYH (page 0 or 1)
	OUT	(C),A					; Send it
	OUTI						; And now send the rest of buffer
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	EI
	XOR	A
	LD	(#0XC002 + #HMMV_CMD.NYL2 - #OrgAddress),A		; Clear NYL2
	RET


; This function is safe for a single line only, if spanning over more than one line, it might potentially miss data
DO_HMMM:
	LD	A,(#0XC002 + #BlinkNoDup - #OrgAddress)
	OR	A
	JR	NZ,DO_HMMM_RAW
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	JR	Z,DO_HMMM_RAW
	LD	HL,#0XC002 + #HMMM_CMD - #OrgAddress
	LD	DE,#0XC002 + #HMMM_SAVE - #OrgAddress
	LD	BC,#0x000F
	LDIR
	XOR	A
	LD	(#0XC002 + #HMMM_CMD.SYH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DYH - #OrgAddress),A
	CALL	DO_HMMM_RAW
	LD	HL,#0XC002 + #HMMM_SAVE - #OrgAddress
	LD	DE,#0XC002 + #HMMM_CMD - #OrgAddress
	LD	BC,#0x000F
	LDIR
	LD	A,#0x01
	LD	(#0XC002 + #HMMM_CMD.SYH - #OrgAddress),A
	LD	(#0XC002 + #HMMM_CMD.DYH - #OrgAddress),A
	CALL	DO_HMMM_RAW
	LD	HL,#0XC002 + #HMMM_SAVE - #OrgAddress
	LD	DE,#0XC002 + #HMMM_CMD - #OrgAddress
	LD	BC,#0x000F
	LDIR
	RET

DO_HMMM_RAW:
	DI
	LD	A,#0x20					; Register 32 as value for...
	OUT	(#0x99),A
	LD	A,#0x91					; Register #17 (indirect register access auto increment)
	OUT	(#0x99),A
	EI
	LD	HL,#0XC002 + #HMMM_CMD - #OrgAddress			; The HMMC buffer
	LD	C,#0x9B					; And port for indirect access
	CALL	V9938_WaitCmd		; Wait if any command is pending	
	OUTI						; And now send the buffer
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	RET


DO_YMMM:
	LD	A,(#0XC002 + #BlinkNoDup - #OrgAddress)
	OR	A
	JR	NZ,DO_YMMM_RAW
	LD	A,(#0XC002 + #BlinkActive - #OrgAddress)
	OR	A
	JR	Z,DO_YMMM_RAW
	LD	HL,#0XC002 + #YMMM_CMD - #OrgAddress
	LD	DE,#0XC002 + #YMMM_SAVE - #OrgAddress
	LD	BC,#0x000E
	LDIR
	XOR	A
	LD	(#0XC002 + #YMMM_CMD.SYH - #OrgAddress),A
	LD	(#0XC002 + #YMMM_CMD.DYH - #OrgAddress),A
	CALL	DO_YMMM_RAW
	LD	HL,#0XC002 + #YMMM_SAVE - #OrgAddress
	LD	DE,#0XC002 + #YMMM_CMD - #OrgAddress
	LD	BC,#0x000E
	LDIR
	LD	A,#0x01
	LD	(#0XC002 + #YMMM_CMD.SYH - #OrgAddress),A
	LD	(#0XC002 + #YMMM_CMD.DYH - #OrgAddress),A
	CALL	DO_YMMM_RAW
	LD	HL,#0XC002 + #YMMM_SAVE - #OrgAddress
	LD	DE,#0XC002 + #YMMM_CMD - #OrgAddress
	LD	BC,#0x000E
	LDIR
	RET

DO_YMMM_RAW:
	DI
	LD	A,#0x22					; Register 34 as value for...
	OUT	(#0x99),A
	LD	A,#0x91					; Register #17 (indirect register access auto increment)
	OUT	(#0x99),A
	EI	
	LD	HL,#0XC002 + #YMMM_CMD - #OrgAddress			; The YMMM buffer
	LD	C,#0x9B					; And port for indirect access
	CALL	V9938_WaitCmd		; Wait if any command is pending
	OUTI						; And now send the buffer
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	OUTI
	RET


;
;	DATA Portion
;
;	This is where our data is defined
;

OrgAddress:	.dw	#0x0000

EndAddress:	.dw	#0x0000

SavedCol:	.db	#0x00

SavedRow:	.db	#0x00

CursorCol:	.db	#0x00

CursorRow:	.db	#0x00

CursorOn:	.db	#0x00

CursorUpdt:	.db	#0x00

BackColor:	.db	#0x00

BorderColor:.db	#0x00

ClearColor:	.db	#0x00

ForeColor:	.db	#0x07

FontColor:	.db	#0x07

HiLighted:	.db	#0x00

Reversed:	.db	#0x00

Concealed:	.db	#0x00

; Set by EnableBlink/AnsiSetBlink. The library does not initialize this byte.
BlinkEnabled:	.ds	1
BlinkAttr:	.db	#0x00
BlinkActive:	.db	#0x00
BlinkRows:	.db	#0x00
BlinkPageY:	.db	#0x00
BlinkNoDup:	.db	#0x00
BlinkCellOff:	.db	#0x00
BlinkChar:	.db	#0x00
BlinkRowFlag:	.ds	0x19		; 25 visible rows
HMMV_SAVE:	.ds	0x0C		; HMMV_CMD + NYL2
HMMM_SAVE:	.ds	0x0F		; HMMM_CMD
YMMM_SAVE:	.ds	0x0E		; YMMM_CMD + NYL2
BlinkGlyphBuf:	.ds	0x18		; 8 rows x 3 bytes
BlinkTemp:	.ds	0x19		; row-flag scratch for IL/DL
BlinkTmpFirst:	.db	#0x00
BlinkTmpCount:	.db	#0x00

LastChar:	.db	#0x65

; ACS charset state (ACSG0/ACSG1/ACSShift/ACSActive) is at the fixed
; addresses 0xC180-0xC183, outside this copied data block.

ANSI_M:		.db	#0x00			; 0 idle, 27 ESC, 91 CSI, x/y, FA/FB string+ESC, FC OSC, FD DCS/APC/PM, FE ESC-int, FF discard
ANSI_P:		.dw	#0XC002 + #ANSI_S - #OrgAddress			; Point the next free position in buffer
ANSI_S:		.ds	0x20			; Buffer to hold the ANSI command or data received to print
ANSI_CB:	.db	#0x00			; Wheter we have a callback for cursor position requests or not

Parameters.PST:	.ds	0x20
Parameters.TRM:	.db	#0x00
Parameters.PCT:	.db	#0x00
Parameters.PPT:	.dw	#0XC002 + #Parameters.PRM - #OrgAddress
Parameters.PRM:	.db	#0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00
		.db	#0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00

; Must stay within one 256-byte page: V9938_PrintChar/BlinkColorLookup use
; low-byte ADD. At the current layout it is copied to 0xC0EA-0xC0ED; AnsiInit
; checks the runtime address and hangs if a future layout moves it across a page.
ColorTable:	.db	#0x00,#0x0F,#0xF0,#0xFF

SPRITEPOS.X:	.db #0x00

HMMC_CMD:
HMMC_CMD.DXL:	.db	#0x10
HMMC_CMD.DXH:	.db	#0x00
HMMC_CMD.DYL:	.db	#0x00
HMMC_CMD.DYH:	.db	#0x00
HMMC_CMD.NXL:	.db	#0x06
HMMC_CMD.NXH:	.db	#0x00
HMMC_CMD.NYL:	.db	#0x08
HMMC_CMD.NYH:	.db	#0x00
HMMC_CMD.CLR:	.db	#0x00
HMMC_CMD.ARG:	.db	#0x00
HMMC_CMD.CMD:	.db	#0xF0



HMMV_CMD:
HMMV_CMD.DXL:	.db	#0x00
HMMV_CMD.DXH:	.db	#0x00
HMMV_CMD.DYL:	.db	#0x00
HMMV_CMD.DYH:	.db	#0x00
HMMV_CMD.NXL:	.db	#0x00
HMMV_CMD.NXH:	.db	#0x00
HMMV_CMD.NYL:	.db	#0x00
HMMV_CMD.NYH:	.db	#0x00
HMMV_CMD.CLR:	.db	#0x00
HMMV_CMD.ARG:	.db	#0x00
HMMV_CMD.CMD:	.db	#0xC0
HMMV_CMD.NYL2:	.db #0x00

HMMM_CMD:
HMMM_CMD.SXL:	.db	#0x00
HMMM_CMD.SXH:	.db	#0x00
HMMM_CMD.SYL:	.db	#0x00
HMMM_CMD.SYH:	.db	#0x00
HMMM_CMD.DXL:	.db	#0x00
HMMM_CMD.DXH:	.db	#0x00
HMMM_CMD.DYL:	.db	#0x00
HMMM_CMD.DYH:	.db	#0x00
HMMM_CMD.NXL:	.db	#0x00
HMMM_CMD.NXH:	.db	#0x00
HMMM_CMD.NYL:	.db	#0x00
HMMM_CMD.NYH:	.db	#0x00
HMMM_CMD.CLR:	.db	#0x00		; HMMM doesn't use it, but it is faster to send 0 here and not stop sending incremental registers, two outs total, vs 3 outs to skip color and write inc on ARG
HMMM_CMD.ARG:	.db	#0x00
HMMM_CMD.CMD:	.db	#0xD0

YMMM_CMD:
YMMM_CMD.SYL:	.db	#0x00		; R#34
YMMM_CMD.SYH:	.db	#0x00		; R#35
YMMM_CMD.DXL:	.db	#0x00		; R#36
YMMM_CMD.DXH:	.db	#0x00		; R#37
YMMM_CMD.DYL:	.db	#0x00		; R#38
YMMM_CMD.DYH:	.db	#0x00		; R#39
YMMM_CMD.NXL:	.db	#0x00		; R#40, YMMM doesn't use but it is faster to send 0 here
YMMM_CMD.NXH:	.db	#0x00		; R#41, YMMM doesn't use but it is faster to send 0 here
YMMM_CMD.NYL:	.db	#0x00		; R#42
YMMM_CMD.NYH:	.db	#0x00		; R#43
YMMM_CMD.CLR:	.db	#0x00		; R#44, YMMM doesn't use but it is faster to send 0 here
YMMM_CMD.ARG:	.db	#0x00		; R#45
YMMM_CMD.CMD:	.db	#0xE0		; R#46
YMMM_CMD.NYL2:	.db	#0x00		; R#42 for split operation second step

ANSI_PAL:
	.db	#0x00,#0x00,#0x50,#0x00,#0x00,#0x05,#0x50,#0x02,#0x05,#0x00,#0x55,#0x00,#0x05,#0x05,#0x55,#0x05
	.db	#0x22,#0x02,#0x72,#0x02,#0x22,#0x07,#0x72,#0x07,#0x27,#0x02,#0x77,#0x02,#0x27,#0x07,#0x77,#0x07

SPRITE_TABLE:
	.db	#0x00,#0x00,#0x00,#0x00	; Cursor is first, start at line 0, colum 0, uses pattern 0 reserved byte whatever
	.db	#0xD8,#0x00,#0x01,#0x00	; Next line D8 to make invisible, use pattern 1 (all 0)
	
PATTERN_CURSOR:
	.db	#0x00,#0x00,#0x00,#0x00,#0x00,#0xE0,#0xE0,#0x00
	
PATTERN_INVISIBLE:
	.db	#0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00
	
SPRITE_COLORS:
	.db	#0x20,#0x20,#0x20,#0x20,#0x20,#0x27,#0x27,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20
	.db	#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20

RAM_ANSI_CGP.CALL_VEC:
	.db	#0xCD					; CALL nn
	.dw	#ANSI_CGP.NO_CALLBACK	; Safe default target in ROM
	.db	#0xC9					; RET

Data.End:
	.db	#0x00

; DEC Special Graphics (ACS) to CP437 translation, indexed by char - 0x5F.
ACSTable:
	.db #0x20	; 0x5F _  blank
	.db #0x04	; 0x60 `  diamond
	.db #0xB1	; 0x61 a  checkerboard
	.db #0x09	; 0x62 b  HT symbol
	.db #0x0C	; 0x63 c  FF symbol
	.db #0x0D	; 0x64 d  CR symbol
	.db #0x0A	; 0x65 e  LF symbol
	.db #0xF8	; 0x66 f  degree
	.db #0xF1	; 0x67 g  plus/minus
	.db #0x23	; 0x68 h  board of squares
	.db #0x0F	; 0x69 i  lantern
	.db #0xD9	; 0x6A j  lower-right corner
	.db #0xBF	; 0x6B k  upper-right corner
	.db #0xDA	; 0x6C l  upper-left corner
	.db #0xC0	; 0x6D m  lower-left corner
	.db #0xC5	; 0x6E n  crossing
	.db #0xC4	; 0x6F o  scan line 1
	.db #0xC4	; 0x70 p  scan line 3
	.db #0xC4	; 0x71 q  horizontal line
	.db #0xC4	; 0x72 r  scan line 7
	.db #0xC4	; 0x73 s  scan line 9
	.db #0xC3	; 0x74 t  left tee
	.db #0xB4	; 0x75 u  right tee
	.db #0xC1	; 0x76 v  bottom tee
	.db #0xC2	; 0x77 w  top tee
	.db #0xB3	; 0x78 x  vertical line
	.db #0xF3	; 0x79 y  less/equal
	.db #0xF2	; 0x7A z  greater/equal
	.db #0xE3	; 0x7B {  pi
	.db #0x21	; 0x7C |  not equal
	.db #0x9C	; 0x7D }  pound
	.db #0xF9	; 0x7E ~  bullet

FontData:
	.db #0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00	;000 / 0x00 - NUL - Not printable
	.db #0x3C,#0x40,#0xA4,#0x80,#0xA4,#0x98,#0x40,#0x3C	;001 / 0x01 - Smile face
	.db #0x78,#0xFC,#0xB4,#0xFC,#0xB4,#0xCC,#0xFC,#0x00 ;002 / 0x02 - Dark Smile Face
	.db #0x6C,#0xFC,#0xFC,#0xFC,#0x7C,#0x38,#0x10,#0x00 ;003 / 0x03 - Heart
	.db #0x10,#0x38,#0x7C,#0xFC,#0x7C,#0x38,#0x10,#0x00 ;004 / 0x04 - Diamond
	.db #0x10,#0x38,#0x54,#0xFC,#0x54,#0x10,#0x38,#0x00 ;005 / 0x05 - Club
	.db #0x10,#0x38,#0x7C,#0xFC,#0xFC,#0x10,#0x38,#0x00 ;006 / 0x06 - Spade
	.db #0x00,#0x00,#0x00,#0x30,#0x30,#0x00,#0x00,#0x00 ;007 / 0x07 - Bell, not printable
	.db #0xFC,#0xFC,#0xFC,#0xE4,#0xE4,#0xFC,#0xFC,#0xFC ;008 / 0x08 - Backspace, not printable
	.db #0x38,#0x44,#0x80,#0x80,#0x80,#0x44,#0x38,#0x00 ;009 / 0x09 - Tab, not printable
	.db #0xC4,#0xB8,#0x7C,#0x7C,#0x7C,#0xB8,#0xC4,#0xFC ;010 / 0x0A - Line Feed, not printable
	.db #0x38,#0x08,#0x28,#0x70,#0x88,#0x88,#0x88,#0x70 ;011 / 0x0B - Male Sign
	.db #0x38,#0x44,#0x44,#0x44,#0x38,#0x10,#0x7C,#0x10 ;012 / 0x0C - Form Feed, not printable, clear screen
	.db #0x30,#0x28,#0x24,#0x24,#0x28,#0x20,#0xE0,#0xC0 ;013 / 0x0D - Carriage Return, not printable
	.db #0x3C,#0x24,#0x3C,#0x24,#0x24,#0xE4,#0xDC,#0x18 ;014 / 0x0E - Beamed note
	.db #0x10,#0x54,#0x38,#0xEC,#0x38,#0x54,#0x10,#0x00 ;015 / 0x0F - Sun Ray
	.db #0x40,#0x60,#0x70,#0x78,#0x70,#0x60,#0x40,#0x00 ;016 / 0x10 - Arrow tip to right
	.db #0x10,#0x30,#0x70,#0xF0,#0x70,#0x30,#0x10,#0x00 ;017 / 0x11 - Arrow tip to left
	.db #0x20,#0x70,#0xA8,#0x20,#0x20,#0xA8,#0x70,#0x20 ;018 / 0x12 - UpDown arrow
	.db #0x48,#0x48,#0x48,#0x48,#0x00,#0x48,#0x48,#0x00 ;019 / 0x13 - Double Exclamation Mark
	.db #0x7C,#0xE1,#0xE1,#0x28,#0x28,#0x28,#0x28,#0x00 ;020 / 0x14 - Pilcrow
	.db #0x18,#0x24,#0x30,#0x48,#0x48,#0x30,#0x90,#0x60 ;021 / 0x15 - Section Sign
	.db #0x00,#0x00,#0x00,#0xFC,#0xFC,#0x00,#0x00,#0x00 ;022 / 0x16 - Black Rectangle
	.db #0x20,#0x70,#0xA8,#0x20,#0x20,#0xA8,#0x70,#0xFC ;023 / 0x17 - UpDown arrow with base
	.db #0x20,#0x70,#0xA8,#0x20,#0x20,#0x20,#0x20,#0x00 ;024 / 0x18 - Arrow Up
	.db #0x20,#0x20,#0x20,#0x20,#0xA8,#0x70,#0x20,#0x00 ;025 / 0x19 - Arrow Down
	.db #0x00,#0xC0,#0x30,#0xF8,#0x30,#0xC0,#0x00,#0x00 ;026 / 0x1A - Arrow Right
	.db #0x00,#0x18,#0x60,#0xF8,#0x60,#0x18,#0x00,#0x00 ;027 / 0x1B - ESC, not printables
	.db #0x00,#0x40,#0x40,#0x40,#0x40,#0x7C,#0x00,#0x00 ;028 / 0x1C - Right Angle
	.db #0x00,#0x00,#0x20,#0x48,#0xFC,#0x48,#0x10,#0x00 ;029 / 0x1D - Left-Right Arrow
	.db #0x20,#0x20,#0x70,#0x70,#0xF8,#0xF8,#0x00,#0x00 ;030 / 0x1E - Arrow tip up
	.db #0xF8,#0xF8,#0x70,#0x70,#0x20,#0x20,#0x00,#0x00 ;031 / 0x1F - Arrow tip down
	.db #0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0x00 ;032 / 0x20 - Space
	.db #0x20,#0x20,#0x20,#0x20,#0x00,#0x00,#0x20,#0x00 ;033 / 0x21 - 
	.db #0x50,#0x50,#0x50,#0x00,#0x00,#0x00,#0x00,#0x00 ;034 / 0x22 - 
	.db #0x50,#0x50,#0xF8,#0x50,#0xF8,#0x50,#0x50,#0x00 ;035 / 0x23 - 
	.db #0x20,#0x78,#0xA0,#0x70,#0x28,#0xF0,#0x20,#0x00 ;036 / 0x24 - 
	.db #0xC0,#0xC8,#0x10,#0x20,#0x40,#0x98,#0x18,#0x00 ;037 / 0x25 - 
	.db #0x40,#0xA0,#0x40,#0xA8,#0x90,#0x98,#0x60,#0x00 ;038 / 0x26 - 
	.db #0x10,#0x20,#0x40,#0x00,#0x00,#0x00,#0x00,#0x00 ;039 / 0x27 - 
	.db #0x10,#0x20,#0x40,#0x40,#0x40,#0x20,#0x10,#0x00 ;040 / 0x28 - 
	.db #0x40,#0x20,#0x10,#0x10,#0x10,#0x20,#0x40,#0x00 ;041 / 0x29 - 
	.db #0x20,#0xA8,#0x70,#0x20,#0x70,#0xA8,#0x20,#0x00 ;042 / 0x2A - 
	.db #0x00,#0x20,#0x20,#0xF8,#0x20,#0x20,#0x00,#0x00 ;043 / 0x2B - 
	.db #0x00,#0x00,#0x00,#0x00,#0x00,#0x20,#0x20,#0x40 ;044 / 0x2C - 
	.db #0x00,#0x00,#0x00,#0x78,#0x00,#0x00,#0x00,#0x00 ;045 / 0x2D - 
	.db #0x00,#0x00,#0x00,#0x00,#0x00,#0x60,#0x60,#0x00 ;046 / 0x2E - 
	.db #0x00,#0x00,#0x08,#0x10,#0x20,#0x40,#0x80,#0x00 ;047 / 0x2F - 
	.db #0x70,#0x88,#0x98,#0xA8,#0xC8,#0x88,#0x70,#0x00 ;048 / 0x30 - 
	.db #0x20,#0x60,#0xA0,#0x20,#0x20,#0x20,#0xF8,#0x00 ;049 / 0x31 - 
	.db #0x70,#0x88,#0x08,#0x10,#0x60,#0x80,#0xF8,#0x00 ;050 / 0x32 - 
	.db #0x70,#0x88,#0x08,#0x30,#0x08,#0x88,#0x70,#0x00 ;051 / 0x33 - 
	.db #0x10,#0x30,#0x50,#0x90,#0xF8,#0x10,#0x10,#0x00 ;052 / 0x34 - 
	.db #0xF8,#0x80,#0xE0,#0x10,#0x08,#0x10,#0xE0,#0x00 ;053 / 0x35 - 
	.db #0x30,#0x40,#0x80,#0xF0,#0x88,#0x88,#0x70,#0x00 ;054 / 0x36 - 
	.db #0xF8,#0x88,#0x10,#0x20,#0x20,#0x20,#0x20,#0x00 ;055 / 0x37 - 
	.db #0x70,#0x88,#0x88,#0x70,#0x88,#0x88,#0x70,#0x00 ;056 / 0x38 - 
	.db #0x70,#0x88,#0x88,#0x78,#0x08,#0x10,#0x60,#0x00 ;057 / 0x39 - 
	.db #0x00,#0x00,#0x20,#0x00,#0x00,#0x20,#0x00,#0x00 ;058 / 0x3A - 
	.db #0x00,#0x00,#0x20,#0x00,#0x00,#0x20,#0x20,#0x40 ;059 / 0x3B - 
	.db #0x18,#0x30,#0x60,#0xC0,#0x60,#0x30,#0x18,#0x00 ;060 / 0x3C - 
	.db #0x00,#0x00,#0xF8,#0x00,#0xF8,#0x00,#0x00,#0x00 ;061 / 0x3D - 
	.db #0xC0,#0x60,#0x30,#0x18,#0x30,#0x60,#0xC0,#0x00 ;062 / 0x3E - 
	.db #0x70,#0x88,#0x08,#0x10,#0x20,#0x00,#0x20,#0x00 ;063 / 0x3F - 
	.db #0x70,#0x88,#0x08,#0x68,#0xA8,#0xA8,#0x70,#0x00 ;064 / 0x40 - 
	.db #0x20,#0x50,#0x88,#0x88,#0xF8,#0x88,#0x88,#0x00 ;065 / 0x41 - 
	.db #0xF0,#0x48,#0x48,#0x70,#0x48,#0x48,#0xF0,#0x00 ;066 / 0x42 - 
	.db #0x30,#0x48,#0x80,#0x80,#0x80,#0x48,#0x30,#0x00 ;067 / 0x43 - 
	.db #0xE0,#0x50,#0x48,#0x48,#0x48,#0x50,#0xE0,#0x00 ;068 / 0x44 - 
	.db #0xF8,#0x80,#0x80,#0xF0,#0x80,#0x80,#0xF8,#0x00 ;069 / 0x45 - 
	.db #0xF8,#0x80,#0x80,#0xF0,#0x80,#0x80,#0x80,#0x00 ;070 / 0x46 - 
	.db #0x70,#0x88,#0x80,#0xB8,#0x88,#0x88,#0x70,#0x00 ;071 / 0x47 - 
	.db #0x88,#0x88,#0x88,#0xF8,#0x88,#0x88,#0x88,#0x00 ;072 / 0x48 - 
	.db #0x70,#0x20,#0x20,#0x20,#0x20,#0x20,#0x70,#0x00 ;073 / 0x49 - 
	.db #0x38,#0x10,#0x10,#0x10,#0x90,#0x90,#0x60,#0x00 ;074 / 0x4A - 
	.db #0x88,#0x90,#0xA0,#0xC0,#0xA0,#0x90,#0x88,#0x00 ;075 / 0x4B - 
	.db #0x80,#0x80,#0x80,#0x80,#0x80,#0x80,#0xF8,#0x00 ;076 / 0x4C - 
	.db #0x88,#0xD8,#0xA8,#0xA8,#0x88,#0x88,#0x88,#0x00 ;077 / 0x4D - 
	.db #0x88,#0xC8,#0xC8,#0xA8,#0x98,#0x98,#0x88,#0x00 ;078 / 0x4E - 
	.db #0x70,#0x88,#0x88,#0x88,#0x88,#0x88,#0x70,#0x00 ;079 / 0x4F - 
	.db #0xF0,#0x88,#0x88,#0xF0,#0x80,#0x80,#0x80,#0x00 ;080 / 0x50 - 
	.db #0x70,#0x88,#0x88,#0x88,#0xA8,#0x90,#0x68,#0x00 ;081 / 0x51 - 
	.db #0xF0,#0x88,#0x88,#0xF0,#0xA0,#0x90,#0x88,#0x00 ;082 / 0x52 - 
	.db #0x70,#0x88,#0x80,#0x70,#0x08,#0x88,#0x70,#0x00 ;083 / 0x53 - 
	.db #0xF8,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x00 ;084 / 0x54 - 
	.db #0x88,#0x88,#0x88,#0x88,#0x88,#0x88,#0x70,#0x00 ;085 / 0x55 - 
	.db #0x88,#0x88,#0x88,#0x88,#0x50,#0x50,#0x20,#0x00 ;086 / 0x56 - 
	.db #0x88,#0x88,#0x88,#0xA8,#0xA8,#0xD8,#0x88,#0x00 ;087 / 0x57 - 
	.db #0x88,#0x88,#0x50,#0x20,#0x50,#0x88,#0x88,#0x00 ;088 / 0x58 - 
	.db #0x88,#0x88,#0x88,#0x70,#0x20,#0x20,#0x20,#0x00 ;089 / 0x59 - 
	.db #0xF8,#0x08,#0x10,#0x20,#0x40,#0x80,#0xF8,#0x00 ;090 / 0x5A - 
	.db #0x70,#0x40,#0x40,#0x40,#0x40,#0x40,#0x70,#0x00 ;091 / 0x5B - 
	.db #0x00,#0x00,#0x80,#0x40,#0x20,#0x10,#0x08,#0x00 ;092 / 0x5C - 
	.db #0x70,#0x10,#0x10,#0x10,#0x10,#0x10,#0x70,#0x00 ;093 / 0x5D - 
	.db #0x20,#0x50,#0x88,#0x00,#0x00,#0x00,#0x00,#0x00 ;094 / 0x5E - 
	.db #0x00,#0x00,#0x00,#0x00,#0x00,#0x00,#0xF8,#0x00 ;095 / 0x5F - 
	.db #0x40,#0x20,#0x10,#0x00,#0x00,#0x00,#0x00,#0x00 ;096 / 0x60 - 
	.db #0x00,#0x00,#0x70,#0x08,#0x78,#0x88,#0x78,#0x00 ;097 / 0x61 - 
	.db #0x80,#0x80,#0xB0,#0xC8,#0x88,#0xC8,#0xB0,#0x00 ;098 / 0x62 - 
	.db #0x00,#0x00,#0x70,#0x88,#0x80,#0x88,#0x70,#0x00 ;099 / 0x63 - 
	.db #0x08,#0x08,#0x68,#0x98,#0x88,#0x98,#0x68,#0x00 ;100 / 0x64 - 
	.db #0x00,#0x00,#0x70,#0x88,#0xF8,#0x80,#0x70,#0x00 ;101 / 0x65 - 
	.db #0x10,#0x28,#0x20,#0xF8,#0x20,#0x20,#0x20,#0x00 ;102 / 0x66 - 
	.db #0x00,#0x00,#0x68,#0x98,#0x98,#0x68,#0x08,#0x70 ;103 / 0x67 - 
	.db #0x80,#0x80,#0xF0,#0x88,#0x88,#0x88,#0x88,#0x00 ;104 / 0x68 - 
	.db #0x20,#0x00,#0x60,#0x20,#0x20,#0x20,#0x70,#0x00 ;105 / 0x69 - 
	.db #0x10,#0x00,#0x30,#0x10,#0x10,#0x10,#0x90,#0x60 ;106 / 0x6A - 
	.db #0x40,#0x40,#0x48,#0x50,#0x60,#0x50,#0x48,#0x00 ;107 / 0x6B - 
	.db #0x60,#0x20,#0x20,#0x20,#0x20,#0x20,#0x70,#0x00 ;108 / 0x6C - 
	.db #0x00,#0x00,#0xD0,#0xA8,#0xA8,#0xA8,#0xA8,#0x00 ;109 / 0x6D - 
	.db #0x00,#0x00,#0xB0,#0xC8,#0x88,#0x88,#0x88,#0x00 ;110 / 0x6E - 
	.db #0x00,#0x00,#0x70,#0x88,#0x88,#0x88,#0x70,#0x00 ;111 / 0x6F - 
	.db #0x00,#0x00,#0xB0,#0xC8,#0xC8,#0xB0,#0x80,#0x80 ;112 / 0x70 - 
	.db #0x00,#0x00,#0x68,#0x98,#0x98,#0x68,#0x08,#0x08 ;113 / 0x71 - 
	.db #0x00,#0x00,#0xB0,#0xC8,#0x80,#0x80,#0x80,#0x00 ;114 / 0x72 - 
	.db #0x00,#0x00,#0x78,#0x80,#0xF0,#0x08,#0xF0,#0x00 ;115 / 0x73 - 
	.db #0x40,#0x40,#0xF0,#0x40,#0x40,#0x48,#0x30,#0x00 ;116 / 0x74 - 
	.db #0x00,#0x00,#0x90,#0x90,#0x90,#0x90,#0x68,#0x00 ;117 / 0x75 - 
	.db #0x00,#0x00,#0x88,#0x88,#0x88,#0x50,#0x20,#0x00 ;118 / 0x76 - 
	.db #0x00,#0x00,#0x88,#0xA8,#0xA8,#0xA8,#0x50,#0x00 ;119 / 0x77 - 
	.db #0x00,#0x00,#0x88,#0x50,#0x20,#0x50,#0x88,#0x00 ;120 / 0x78 - 
	.db #0x00,#0x00,#0x88,#0x88,#0x98,#0x68,#0x08,#0x70 ;121 / 0x79 - 
	.db #0x00,#0x00,#0xF8,#0x10,#0x20,#0x40,#0xF8,#0x00 ;122 / 0x7A - 
	.db #0x18,#0x20,#0x20,#0x40,#0x20,#0x20,#0x18,#0x00 ;123 / 0x7B - 
	.db #0x20,#0x20,#0x20,#0x00,#0x20,#0x20,#0x20,#0x00 ;124 / 0x7C - 
	.db #0xC0,#0x20,#0x20,#0x10,#0x20,#0x20,#0xC0,#0x00 ;125 / 0x7D - 
	.db #0x40,#0xA8,#0x10,#0x00,#0x00,#0x00,#0x00,#0x00 ;126 / 0x7E - 
	.db #0x00,#0x20,#0x50,#0x88,#0x88,#0x88,#0xF8,#0x00 ;127 / 0x7F - 
	.db #0x70,#0x88,#0x80,#0x80,#0x88,#0x70,#0x20,#0x60 ;128 / 0x80 - 
	.db #0x90,#0x00,#0x00,#0x90,#0x90,#0x90,#0x68,#0x00 ;129 / 0x81 - 
	.db #0x10,#0x20,#0x70,#0x88,#0xF8,#0x80,#0x70,#0x00 ;130 / 0x82 - 
	.db #0x20,#0x50,#0x70,#0x08,#0x78,#0x88,#0x78,#0x00 ;131 / 0x83 - 
	.db #0x48,#0x00,#0x70,#0x08,#0x78,#0x88,#0x78,#0x00 ;132 / 0x84 - 
	.db #0x20,#0x10,#0x70,#0x08,#0x78,#0x88,#0x78,#0x00 ;133 / 0x85 - 
	.db #0x20,#0x00,#0x70,#0x08,#0x78,#0x88,#0x78,#0x00 ;134 / 0x86 - 
	.db #0x00,#0x70,#0x80,#0x80,#0x80,#0x70,#0x10,#0x60 ;135 / 0x87 - 
	.db #0x20,#0x50,#0x70,#0x88,#0xF8,#0x80,#0x70,#0x00 ;136 / 0x88 - 
	.db #0x50,#0x00,#0x70,#0x88,#0xF8,#0x80,#0x70,#0x00 ;137 / 0x89 - 
	.db #0x20,#0x10,#0x70,#0x88,#0xF8,#0x80,#0x70,#0x00 ;138 / 0x8A - 
	.db #0x50,#0x00,#0x00,#0x60,#0x20,#0x20,#0x70,#0x00 ;139 / 0x8B - 
	.db #0x20,#0x50,#0x00,#0x60,#0x20,#0x20,#0x70,#0x00 ;140 / 0x8C - 
	.db #0x40,#0x20,#0x00,#0x60,#0x20,#0x20,#0x70,#0x00 ;141 / 0x8D - 
	.db #0x50,#0x00,#0x20,#0x50,#0x88,#0xF8,#0x88,#0x00 ;142 / 0x8E - 
	.db #0x20,#0x00,#0x20,#0x50,#0x88,#0xF8,#0x88,#0x00 ;143 / 0x8F - 
	.db #0x10,#0x20,#0xF8,#0x80,#0xF0,#0x80,#0xF8,#0x00 ;144 / 0x90 - 
	.db #0x00,#0x00,#0x6C,#0x10,#0x7C,#0x90,#0x6C,#0x00 ;145 / 0x91 - 
	.db #0x3C,#0x50,#0x90,#0x9C,#0xF0,#0x90,#0x9C,#0x00 ;146 / 0x92 - 
	.db #0x60,#0x90,#0x00,#0x60,#0x90,#0x90,#0x60,#0x00 ;147 / 0x93 - 
	.db #0x90,#0x00,#0x00,#0x60,#0x90,#0x90,#0x60,#0x00 ;148 / 0x94 - 
	.db #0x40,#0x20,#0x00,#0x60,#0x90,#0x90,#0x60,#0x00 ;149 / 0x95 - 
	.db #0x40,#0xA0,#0x00,#0xA0,#0xA0,#0xA0,#0x50,#0x00 ;150 / 0x96 - 
	.db #0x40,#0x20,#0x00,#0xA0,#0xA0,#0xA0,#0x50,#0x00 ;151 / 0x97 - 
	.db #0x90,#0x00,#0x90,#0x90,#0xB0,#0x50,#0x10,#0xE0 ;152 / 0x98 - 
	.db #0x50,#0x00,#0x70,#0x88,#0x88,#0x88,#0x70,#0x00 ;153 / 0x99 - 
	.db #0x50,#0x00,#0x88,#0x88,#0x88,#0x88,#0x70,#0x00 ;154 / 0x9A - 
	.db #0x20,#0x20,#0x78,#0x80,#0x80,#0x78,#0x20,#0x20 ;155 / 0x9B - 
	.db #0x18,#0x24,#0x20,#0xF8,#0x20,#0xE0,#0x5C,#0x00 ;156 / 0x9C - 
	.db #0x88,#0x50,#0x20,#0xF8,#0x20,#0xF8,#0x20,#0x00 ;157 / 0x9D - 
	.db #0xC0,#0xA0,#0xA0,#0xC8,#0x9C,#0x88,#0x88,#0x8C ;158 / 0x9E - 
	.db #0x18,#0x20,#0x20,#0xF8,#0x20,#0x20,#0x20,#0x40 ;159 / 0x9F - 
	.db #0x10,#0x20,#0x70,#0x08,#0x78,#0x88,#0x78,#0x00 ;160 / 0xA0 - 
	.db #0x10,#0x20,#0x00,#0x60,#0x20,#0x20,#0x70,#0x00 ;161 / 0xA1 - 
	.db #0x20,#0x40,#0x00,#0x60,#0x90,#0x90,#0x60,#0x00 ;162 / 0xA2 - 
	.db #0x20,#0x40,#0x00,#0x90,#0x90,#0x90,#0x68,#0x00 ;163 / 0xA3 - 
	.db #0x50,#0xA0,#0x00,#0xA0,#0xD0,#0x90,#0x90,#0x00 ;164 / 0xA4 - 
	.db #0x28,#0x50,#0x00,#0xC8,#0xA8,#0x98,#0x88,#0x00 ;165 / 0xA5 - 
	.db #0x00,#0x70,#0x08,#0x78,#0x88,#0x78,#0x00,#0xF8 ;166 / 0xA6 - 
	.db #0x00,#0x60,#0x90,#0x90,#0x90,#0x60,#0x00,#0xF0 ;167 / 0xA7 - 
	.db #0x20,#0x00,#0x20,#0x40,#0x80,#0x88,#0x70,#0x00 ;168 / 0xA8 - 
	.db #0x00,#0x00,#0x00,#0xF8,#0x80,#0x80,#0x00,#0x00 ;169 / 0xA9 - 
	.db #0x00,#0x00,#0x00,#0xF8,#0x08,#0x08,#0x00,#0x00 ;170 / 0xAA - 
	.db #0x84,#0x88,#0x90,#0xA8,#0x54,#0x84,#0x08,#0x1C ;171 / 0xAB - 
	.db #0x84,#0x88,#0x90,#0xA8,#0x58,#0xA8,#0x3C,#0x08 ;172 / 0xAC - 
	.db #0x20,#0x00,#0x00,#0x20,#0x20,#0x20,#0x20,#0x00 ;173 / 0xAD - 
	.db #0x00,#0x00,#0x24,#0x48,#0x90,#0x48,#0x24,#0x00 ;174 / 0xAE - 
	.db #0x00,#0x00,#0x90,#0x48,#0x24,#0x48,#0x90,#0x00 ;175 / 0xAF - 
	.db #0x90,#0x48,#0x24,#0x90,#0x48,#0x24,#0x90,#0x48 ;176 / 0xB0 - 
	.db #0xA8,#0x54,#0xA8,#0x54,#0xA8,#0x54,#0xA8,#0x54 ;177 / 0xB1 - 
	.db #0x6C,#0xB4,#0xD8,#0x6C,#0xB4,#0xD8,#0x6C,#0xB4 ;178 / 0xB2 - 
	.db #0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20 ;179 / 0xB3 - 
	.db #0x20,#0x20,#0x20,#0xE0,#0x20,#0x20,#0x20,#0x20 ;180 / 0xB4 - 
	.db #0x20,#0x20,#0xE0,#0x20,#0xE0,#0x20,#0x20,#0x20 ;181 / 0xB5 - 
	.db #0x50,#0x50,#0x50,#0xD0,#0x50,#0x50,#0x50,#0x50 ;182 / 0xB6 - 
	.db #0x00,#0x00,#0x00,#0xF0,#0x50,#0x50,#0x50,#0x50 ;183 / 0xB7 - 
	.db #0x00,#0x00,#0xE0,#0x20,#0xE0,#0x20,#0x20,#0x20 ;184 / 0xB8 - 
	.db #0x50,#0x50,#0xD0,#0x10,#0xD0,#0x50,#0x50,#0x50 ;185 / 0xB9 - 
	.db #0x50,#0x50,#0x50,#0x50,#0x50,#0x50,#0x50,#0x50 ;186 / 0xBA - 
	.db #0x00,#0x00,#0xF0,#0x10,#0xD0,#0x50,#0x50,#0x50 ;187 / 0xBB - 
	.db #0x50,#0x50,#0xD0,#0x10,#0xF0,#0x00,#0x00,#0x00 ;188 / 0xBC - 
	.db #0x50,#0x50,#0x50,#0xF0,#0x00,#0x00,#0x00,#0x00 ;189 / 0xBD - 
	.db #0x20,#0x20,#0xE0,#0x20,#0xE0,#0x00,#0x00,#0x00 ;190 / 0xBE - 
	.db #0x00,#0x00,#0x00,#0xE0,#0x20,#0x20,#0x20,#0x20 ;191 / 0xBF - 
	.db #0x20,#0x20,#0x20,#0x3C,#0x00,#0x00,#0x00,#0x00 ;192 / 0xC0 - 
	.db #0x20,#0x20,#0x20,#0xFC,#0x00,#0x00,#0x00,#0x00 ;193 / 0xC1 - 
	.db #0x00,#0x00,#0x00,#0xFC,#0x20,#0x20,#0x20,#0x20 ;194 / 0xC2 - 
	.db #0x20,#0x20,#0x20,#0x3C,#0x20,#0x20,#0x20,#0x20 ;195 / 0xC3 - 
	.db #0x00,#0x00,#0x00,#0xFC,#0x00,#0x00,#0x00,#0x00 ;196 / 0xC4 - 
	.db #0x20,#0x20,#0x20,#0xFC,#0x20,#0x20,#0x20,#0x20 ;197 / 0xC5 - 
	.db #0x20,#0x20,#0x3C,#0x20,#0x3C,#0x20,#0x20,#0x20 ;198 / 0xC6 - 
	.db #0x50,#0x50,#0x50,#0x5C,#0x50,#0x50,#0x50,#0x50 ;199 / 0xC7 - 
	.db #0x50,#0x50,#0x5C,#0x40,#0x7C,#0x00,#0x00,#0x00 ;200 / 0xC8 - 
	.db #0x00,#0x00,#0x7C,#0x40,#0x5C,#0x50,#0x50,#0x50 ;201 / 0xC9 - 
	.db #0x50,#0x50,#0xDC,#0x00,#0xFC,#0x00,#0x00,#0x00 ;202 / 0xCA - 
	.db #0x00,#0x00,#0xFC,#0x00,#0xDC,#0x50,#0x50,#0x50 ;203 / 0xCB - 
	.db #0x50,#0x50,#0x5C,#0x40,#0x5C,#0x50,#0x50,#0x50 ;204 / 0xCC - 
	.db #0x00,#0x00,#0xFC,#0x00,#0xFC,#0x00,#0x00,#0x00 ;205 / 0xCD - 
	.db #0x50,#0x50,#0xDC,#0x00,#0xDC,#0x50,#0x50,#0x50 ;206 / 0xCE - 
	.db #0x20,#0x20,#0xFC,#0x00,#0xFC,#0x00,#0x00,#0x00 ;207 / 0xCF - 
	.db #0x50,#0x50,#0x50,#0xFC,#0x00,#0x00,#0x00,#0x00 ;208 / 0xD0 - 
	.db #0x00,#0x00,#0xFC,#0x00,#0xFC,#0x20,#0x20,#0x20 ;209 / 0xD1 - 
	.db #0x00,#0x00,#0x00,#0xFC,#0x50,#0x50,#0x50,#0x50 ;210 / 0xD2 - 
	.db #0x50,#0x50,#0x50,#0x7C,#0x00,#0x00,#0x00,#0x00 ;211 / 0xD3 - 
	.db #0x20,#0x20,#0x3C,#0x20,#0x3C,#0x00,#0x00,#0x00 ;212 / 0xD4 - 
	.db #0x00,#0x00,#0x3C,#0x20,#0x3C,#0x20,#0x20,#0x20 ;213 / 0xD5 - 
	.db #0x00,#0x00,#0x00,#0x7C,#0x50,#0x50,#0x50,#0x50 ;214 / 0xD6 - 
	.db #0x50,#0x50,#0x50,#0xFC,#0x50,#0x50,#0x50,#0x50 ;215 / 0xD7 - 
	.db #0x20,#0x20,#0xFC,#0x20,#0xFC,#0x20,#0x20,#0x20 ;216 / 0xD8 - 
	.db #0x20,#0x20,#0x20,#0xE0,#0x00,#0x00,#0x00,#0x00 ;217 / 0xD9 - 
	.db #0x00,#0x00,#0x00,#0x3C,#0x20,#0x20,#0x20,#0x20 ;218 / 0xDA - 
	.db #0xFC,#0xFC,#0xFC,#0xFC,#0xFC,#0xFC,#0xFC,#0xFC ;219 / 0xDB - 
	.db #0x00,#0x00,#0x00,#0x00,#0xFC,#0xFC,#0xFC,#0xFC ;220 / 0xDC - 
	.db #0xE0,#0xE0,#0xE0,#0xE0,#0xE0,#0xE0,#0xE0,#0xE0 ;221 / 0xDD - 
	.db #0x1C,#0x1C,#0x1C,#0x1C,#0x1C,#0x1C,#0x1C,#0x1C ;222 / 0xDE - 
	.db #0xFC,#0xFC,#0xFC,#0xFC,#0x00,#0x00,#0x00,#0x00 ;223 / 0xDF - 
	.db #0x00,#0x00,#0x68,#0x90,#0x90,#0x90,#0x68,#0x00 ;224 / 0xE0 - 
	.db #0x30,#0x48,#0x48,#0x70,#0x48,#0x48,#0x70,#0xC0 ;225 / 0xE1 - 
	.db #0xF8,#0x88,#0x80,#0x80,#0x80,#0x80,#0x80,#0x00 ;226 / 0xE2 - 
	.db #0xF8,#0x50,#0x50,#0x50,#0x50,#0x50,#0x98,#0x00 ;227 / 0xE3 - 
	.db #0xF8,#0x88,#0x40,#0x20,#0x40,#0x88,#0xF8,#0x00 ;228 / 0xE4 - 
	.db #0x00,#0x00,#0x78,#0x90,#0x90,#0x90,#0x60,#0x00 ;229 / 0xE5 - 
	.db #0x00,#0x50,#0x50,#0x50,#0x50,#0x68,#0x80,#0x80 ;230 / 0xE6 - 
	.db #0x00,#0x50,#0xA0,#0x20,#0x20,#0x20,#0x20,#0x00 ;231 / 0xE7 - 
	.db #0xF8,#0x20,#0x70,#0xA8,#0xA8,#0x70,#0x20,#0xF8 ;232 / 0xE8 - 
	.db #0x20,#0x50,#0x88,#0xF8,#0x88,#0x50,#0x20,#0x00 ;233 / 0xE9 - 
	.db #0x70,#0x88,#0x88,#0x88,#0x50,#0x50,#0xD8,#0x00 ;234 / 0xEA - 
	.db #0x30,#0x40,#0x40,#0x20,#0x50,#0x50,#0x50,#0x20 ;235 / 0xEB - 
	.db #0x00,#0x00,#0x00,#0x50,#0xA8,#0xA8,#0x50,#0x00 ;236 / 0xEC - 
	.db #0x08,#0x70,#0xA8,#0xA8,#0xA8,#0x70,#0x80,#0x00 ;237 / 0xED - 
	.db #0x38,#0x40,#0x80,#0xF8,#0x80,#0x40,#0x38,#0x00 ;238 / 0xEE - 
	.db #0x70,#0x88,#0x88,#0x88,#0x88,#0x88,#0x88,#0x00 ;239 / 0xEF - 
	.db #0x00,#0xF8,#0x00,#0xF8,#0x00,#0xF8,#0x00,#0x00 ;240 / 0xF0 - 
	.db #0x20,#0x20,#0xF8,#0x20,#0x20,#0x00,#0xF8,#0x00 ;241 / 0xF1 - 
	.db #0xC0,#0x30,#0x08,#0x30,#0xC0,#0x00,#0xF8,#0x00 ;242 / 0xF2 - 
	.db #0x18,#0x60,#0x80,#0x60,#0x18,#0x00,#0xF8,#0x00 ;243 / 0xF3 - 
	.db #0x10,#0x28,#0x20,#0x20,#0x20,#0x20,#0x20,#0x20 ;244 / 0xF4 - 
	.db #0x20,#0x20,#0x20,#0x20,#0x20,#0x20,#0xA0,#0x40 ;245 / 0xF5 - 
	.db #0x00,#0x20,#0x00,#0xF8,#0x00,#0x20,#0x00,#0x00 ;246 / 0xF6 - 
	.db #0x00,#0x50,#0xA0,#0x00,#0x50,#0xA0,#0x00,#0x00 ;247 / 0xF7 - 
	.db #0x00,#0x18,#0x24,#0x24,#0x18,#0x00,#0x00,#0x00 ;248 / 0xF8 - 
	.db #0x00,#0x30,#0x78,#0x78,#0x30,#0x00,#0x00,#0x00 ;249 / 0xF9 - 
	.db #0x00,#0x00,#0x00,#0x00,#0x30,#0x00,#0x00,#0x00 ;250 / 0xFA - 
	.db #0x04,#0x04,#0x08,#0x08,#0x90,#0x70,#0x20,#0x00 ;251 / 0xFB - 
	.db #0xA0,#0x50,#0x50,#0x50,#0x00,#0x00,#0x00,#0x00 ;252 / 0xFC - 
	.db #0x40,#0xA0,#0x20,#0x40,#0xE0,#0x00,#0x00,#0x00 ;253 / 0xFD - 
	.db #0x00,#0x00,#0x30,#0x30,#0x30,#0x30,#0x00,#0x00 ;254 / 0xFE - 
	.db #0xFC,#0xFC,#0xFC,#0xFC,#0xFC,#0xFC,#0xFC,#0xFC ;255 / 0xFF - 
