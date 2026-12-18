# SCP v1.00

(c) 2026 Oduvaldo Pavan Junior - ducasp@gmail.com

## DESCRIPTION

SCP is a plain-text MSX-DOS 2 SCP client using the SSH UNAPI SCP subsystem.
It transfers a single file per invocation:

- `SCP PUT` sends one local MSX file to a remote POSIX path.
- `SCP GET` receives one remote POSIX file to a local MSX DOS 2 file.

It does not implement terminal emulation, ANSI rendering, PTY, wildcard
expansion, recursive transfers, seek/resume, or multiple files per invocation.

## USAGE

```
SCP PUT <server[:port]> <local file> <remote path> [a] [k] [p]
SCP GET <server[:port]> <remote path> <local file> [a] [k] [p]
```

Examples:

```
SCP PUT 192.168.0.10:22 TEST.TXT /home/user/test.txt
SCP GET 192.168.0.10:22 /home/user/test.txt TEST.TXT
SCP PUT server.example:2222 A:\DATA.BIN /tmp/data.bin p
```

| Argument | Meaning |
|---|---|
| `PUT` | Send a local MSX file to the remote path. |
| `GET` | Receive the remote path into the local MSX file. |
| `<server[:port]>` | Remote IPv4 address or host name; port defaults to 22. |
| `a` | Anonymous authentication (if supported by the implementation). |
| `k` | Keyboard-interactive authentication. Not tested yet; no SSH implementations currently support it. |
| `p` | Public key authentication if supported by the implementation. Check the implementation documentation for key management. |

Trailing authentication flags are case-insensitive. No other flags are
accepted. Password authentication is the default when neither `a`, `k`, nor
`p` is given.

If host-key verification is offered by the SSH UNAPI implementation, an
unknown host shows its SHA-256 fingerprint and asks whether to add it. If the
implementation supports the SCP capability, transfers use the UNAPI SCP file
functions (`SSH_SCP_OPEN`, `SSH_SCP_READ`, `SSH_SCP_WRITE`,
`SSH_SCP_CLOSE`). `SSH_CLOSE` ends the SSH session after the file operation.

MSX-DOS 2 is required. Local files are accessed with the DOS 2 file APIs; the
local file size for sends is obtained with DOS function 0x4A.

On a failed or ESC-cancelled receive, the local file is closed and the
partially received file is kept on disk. On a failed send, the local source
file is left untouched.

Progress is plain text and uses infrequent updates: an occasional spinner and
byte count, plus a final result line. No ANSI codes or screen mode changes are
used.

## COMPILATION NOTES

The tested build uses SDCC 4.1.0 and the old Fusion-C ABI. See
`BUILDINSTRUCTIONS.MD` and run `BUILD_SCP_410.PS1` on Windows. Do not use SDCC
4.5 with the current Fusion-C/ASMLIB libraries.

SCP uses Fusion-C and Konamiman's ASM.LIB only; it does not use MSX2ANSI or
XYMODEM.

Before running on hardware, check `bin\Release\scp.map` and `scp.noi`:

- All UNAPI buffers must be outside page 1 (`0x4000`-`0x7FFF`).
- The generated assembly for `scp.c` must contain `call _GetOSVersion`.
- The program code/data must not overlap the absolute buffer addresses in page 2.

## LICENSE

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
