# SSH v1.00

(c)2019-2026 Oduvaldo Pavan Junior - ducasp@gmail.com


[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/R6R2BRGX6)

# CHANGELOG v1.00
    - Base is Telnet 1.34
    - Support to Keyboard Interactive, User public key, anonymous and regular
      username/password authentication
    - Blink support is enabled by default; use b to disable it
    - MSX2ANSI DEC Special Graphics (ACS) line drawing
    - MSX2ANSI underline, double underline and strike-through (SGR 4/21/24/9/29)
    - LINUX profile setup also sets `NCURSES_GPM_TERMS=` to an empty value.
      With `TERM=linux`, ncurses can attach to a host GPM daemon; on a
      remote pty that can leave htop waiting for input until a keypress.
      Hosts without GPM are unaffected.
    - Support MSX 1 (why? not sure, but it does)

# DESCRIPTION

This is a SSH PTY client that allow you to connect to a SSH server / BBSs and
interact with it. If an MSX2 or better is used, it will be able to receive and 
show ANSI escape codes / colors. It should be MSX1 friendly as long as your 
UNAPI adapter is compatible with MSX1.

# USAGE

ssh server:port [a] [b] [k] [p] [o] [r] [c]

server:port: 192.168.0.1 or conchaos.synchro.net

(NOTE: :port is optional, and if it is not provided, will assume default ssh port,
22)

a - Will try anonymous connection, even though documment I don't think any place
supports it.

b - Disables blink support for faster rendering. Blink is on by default.

k - Keyboard Interactive authentication.

p - public key authentication, uses the key loaded or generated in the implementation
to authenticate the user

o - turns off ANSI rendering and uses MSX DOS text rendering (slow, no colors,
why someone would do it on a MSX2 or better? :)

r - if downloads do not work, try using this key, synchronet BBSs unfortunately seem to
not like the timing of MSX and they do not work no matter what.

c - turns off custom CP437 that is loaded ONLY when a MSX1 is detected

The active profile controls these keys:

| Profile | Select with | F1-F5 | HOME | End | PgUp/PgDn | INS | DEL | Wrap | Tabs |
|---|---|---|---|---|---|---|---|---|---|
| BBS ANSI | CTRL+SHIFT+F3 | `ESC[11~`..`ESC[15~` | `ESC[H` | `ESC[K` | `ESC[V`/`ESC[U` | `ESC[@` | `0x7F` | Immediate | Fixed |
| BBS XTERM | CTRL+SHIFT+F4 | `ESCOP`..`ESCOS`, `ESC[15~` | `ESCOH` | `ESCOF` | `ESC[5~`/`ESC[6~` | `ESC[2~` | `ESC[3~` | Immediate | Fixed |
| LINUX | CTRL+SHIFT+F5 | `ESC[[A`..`ESC[[E` | `ESC[1~` | `ESC[4~` | `ESC[5~`/`ESC[6~` | `ESC[2~` | `ESC[3~` | Deferred | Custom |

SSH starts in LINUX, with deferred wrap and custom tab stops. BBS ANSI and BBS
XTERM use immediate wrap and fixed 8-column tabs. CTRL+F4 still toggles
deferred/immediate wrap at runtime.

In the LINUX profile, pressing CTRL+SHIFT+F5 sends:

```sh
export LANG=C; export LANGUAGE=en; export TERM=linux; export NCURSES_GPM_TERMS=
```

Press it at a Linux shell prompt. SSH starts in LINUX, so the first press
sends the setup line. On a host where TERM is already correct, use this only
when you need the locale setup. The empty `NCURSES_GPM_TERMS` disables
ncurses's GPM mouse support for the session; hosts without GPM ignore it.

## Special keys

F1-F5, HOME, INS and DEL use the active profile. The profile table above shows
their sequences.

| Key | Action |
|---|---|
| F1-F5 | Active profile's F1-F5 |
| HOME | Home |
| SHIFT+HOME | End |
| SELECT+UP | Page Up |
| SELECT+DOWN | Page Down |
| INS | Insert |
| DEL | Delete |
| SHIFT+TAB | LINUX: `ESC Tab`; ANSI/XTERM: `ESC[Z` |
| Arrows | Cursor keys |
| SHIFT+F1-F5 | F6-F10 |
| CTRL+SHIFT+F1/F2 | F11/F12 |
| CTRL+HOME | CTRL+K |
| CTRL+INS | CTRL+R |

The client's own commands:

| Key | Action |
|---|---|
| CTRL+F1 | File transfer |
| CTRL+F2 | Echo on/off |
| CTRL+F3 | CR/CR-LF |
| CTRL+F4 | Deferred wrap on/off |
| CTRL+F5 | Exit |
| CTRL+SHIFT+F3 | BBS ANSI profile |
| CTRL+SHIFT+F4 | BBS XTERM profile |
| CTRL+SHIFT+F5 | Select LINUX; sends the setup line when active |

HOME requires a keyboard with a HOME key. END is SHIFT+HOME. Page Up and Page
Down are SELECT+UP and SELECT+DOWN. All other keys and CTRL combinations are
sent unchanged.

By default, echo is OFF. If for some reason that do not work, you can press
CTRL+F2 to change the current echo state.

By default, program will send only CR upon pressing ENTER. If that doesn't work
for the server/BBS you are using, press CTRL+F3 to change this behavior (there
are two possible behaviors: default, send only CR, non-default, send CR-LF).

To use the file download capabilities of this ssh client, once the server is
ready to send files, press CTRL+F1 and then type the filename if XMODEM is being
used, or Y if it is a YMODEM transfer, or G for YMODEM-G. On recent Synchronet BBSs this
feature do not seems to be working fully.

My recommendation is YMODEM-G, it is way faster due to not having to wait for
client confirmation before sending the next packet. Most BBS's, like HISPAMSX,
even though not listing YMODEM-G as an option, will use YMODEM-G if you choose
YMODEM at the BBS end and YMODEM-G after pressing CTRL+F1.

***KNOWN ISSUES***

    - XMODEM and YMODEM(G) transfers are a work in progress, at this moment it
      works on some BBSs, on others it just error. If you get errors, let me 
      know the file/BBS.
      
    - XMODEM and YMODEM performance will generaly always suck, sorry! Those 
      will send an ACK to the server after receiving a block, and the server
      will wait receiving the ACK before sending the next block, so, you have
      2x the ping to the server between each block. Let's say it is using 128 
      bytes per block, and 100ms ping, 200ms between 128 bytes packets... Yeah,
      it won't work at great speeds. Using 1024 bytes packets it gets better, 
      but HISPAMSX as an example will use XMODEM and YMODEM with 128 bytes 
      packets only. (I have a 180ms ping to HISPA server, so in my case this 
      means ~350 bytes per second!) Use YMODEM-G if possible, it streams and 
      is not ping/lag dependent, and most BBSs, even if not listing YMODEM-G,
      work with it if you choose YMODEM at BBS side and YMODEM-G on the MSX
      side. 

***IMPORTANT COMPILATION NOTES***

Remember to copy the files in fusion-c\lib and fusion-c\header to your fusion-c lib and header folders!
You will need the following libraries:

    - Konamiman's ASM.LIB ( https://www.konamiman.com/msx/sdcc/asmlib.zip )
    - Oduvaldo & Tobias Keizer MSX2ANSI.LIB ( https://github.com/ducasp/MSX-Development/tree/master/SDCC/MSX2ANSI )

The tested build uses SDCC 4.1.0 and the old Fusion-C ABI. See
BUILDINSTRUCTIONS.MD and run BUILD_SSH_410.PS1. SDCC 4.5's default runtime ABI
is not compatible with the current Fusion-C and ASMLIB libraries.

I recommend using Code::Blocks, it is a full featured UI that will allow you to check references, etc.

Redistribution and use of this source code or any derivative works, are
permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.
3. Redistributions may not be sold, nor may they be used in a commercial
   product or activity without specific prior written permission.
4. Source code of derivative works MUST be published to the public.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
