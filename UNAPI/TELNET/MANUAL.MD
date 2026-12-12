# TELNET Manual

MSX UNAPI TELNET Client v2.03

## Index

1. Capabilities
2. Profiles
3. Key Mappings
4. Command Line

## 1. Capabilities

TELNET is an ANSI terminal for MSX-DOS. On MSX2 and better, ANSI rendering requires at least 128 KB VRAM. On MSX1 it uses MSX-DOS text mode.

ANSI mode supports 16 colors, bold, reverse, concealed text, blink,
underline, double underline, strike-through, bright foreground and
background colors, ACS line drawing, DECSTBM scroll regions, auto-wrap,
custom tab stops, and cursor hide/show. It ignores OSC, DCS, APC and PM
control strings instead of printing their contents. It also accepts the
VT52 commands used by BBSs.

| Setting | Default | Change |
| --- | --- | --- |
| ANSI rendering | On for MSX2 and better with 128 KB VRAM; text mode on MSX1 | Start with `o` to force text mode |
| Blink | On | Start with `b` to disable blink |
| Custom CP437 font (MSX1) | On | Start with `c` to use the plain MSX font |
| Automatic download detection | On | Start with `a` to turn it off |
| Local echo | On | `CTRL+F2` toggles |
| Enter key | CR only | `CTRL+F3` toggles CR+LF |
| Wrap | Immediate in BBS ANSI and BBS XTERM; deferred in LINUX | `CTRL+F4` toggles |
| Tab stops | Fixed 8-column in BBS ANSI and BBS XTERM; custom in LINUX | Follows the terminal profile |
| Terminal profile | BBS ANSI | `CTRL+SHIFT+F3`, `CTRL+SHIFT+F4`, `CTRL+SHIFT+F5` |
| File transfer | X/YMODEM | `CTRL+F1` starts a transfer |

Blink is on by default. `b` does not alter the received data. It stops the renderer from drawing the blink phase, which makes redraws and scrolling faster.

## 2. Profiles

Switch profiles while connected:

- `CTRL+SHIFT+F3`: BBS ANSI
- `CTRL+SHIFT+F4`: BBS XTERM
- `CTRL+SHIFT+F5`: LINUX

### BBS ANSI

Use this for ANSI BBSs that follow ANSI.SYS and SyncTERM conventions. This is the default profile for TELNET. It uses immediate wrap, fixed 8-column tabs, and ANSI BBS sequences for the function, Home, End, Insert, Delete, Page Up and Page Down keys.

### BBS XTERM

Use this for BBSs and door games that expect xterm-style keys. It uses immediate wrap and fixed 8-column tabs. Home, End, Page Up, Page Down, Insert and Delete use xterm sequences. F1 through F4 use xterm sequences; F5 uses the normal F5 sequence.

### LINUX

Use this for Linux shells, SSH sessions, ncurses programs, and other systems that expect `TERM=linux`. It uses deferred wrap and custom tab stops. Shift+Tab sends the Linux backtab, and Backspace sends the Linux DEL code.

After the profile is active, press `CTRL+SHIFT+F5` again at the shell prompt. That sends:

```text
export LANG=C; export LANGUAGE=en; export TERM=linux
```

This second press is required. Without it the host may keep its old `TERM`, and full-screen programs will not be configured correctly.

## 3. Key Mappings

### Terminal keys

These keys are sent to the host. Their exact sequences follow the active profile.

| Key | Action |
| --- | --- |
| F1-F5 | Function keys F1-F5 |
| SHIFT+F1-F5 | Function keys F6-F10 |
| CTRL+SHIFT+F1/F2 | Function keys F11/F12 |
| Home | Home |
| SHIFT+Home | End |
| Insert | Insert |
| Delete | Delete |
| SELECT+Up | Page Up |
| SELECT+Down | Page Down |
| SELECT alone | Consumed; nothing is sent |
| SHIFT+Tab | Backtab. LINUX uses the Linux sequence; BBS ANSI and BBS XTERM use the BBS sequence |
| Backspace | LINUX sends DEL; BBS ANSI and BBS XTERM send the usual backspace |
| Arrow keys | Cursor keys |
| CTRL+Home | CTRL+K |
| CTRL+Ins | CTRL+R |
| Enter | CR, or CR+LF when toggled with `CTRL+F3` |

The function keys, Home, End, Page Up, Page Down, Insert, Delete, Shift+Tab and Backspace use profile-specific sequences. If a key does not work in one profile, switch profiles before changing the host configuration.

### TELNET commands

These keys control TELNET itself. They are not sent to the host.

| Key | Action |
| --- | --- |
| CTRL+F1 | Start an X/YMODEM transfer |
| CTRL+F2 | Toggle local echo |
| CTRL+F3 | Toggle CR / CR+LF |
| CTRL+F4 | Toggle deferred/immediate wrap |
| CTRL+F5 | Disconnect and exit |
| CTRL+SHIFT+F3 | Select BBS ANSI |
| CTRL+SHIFT+F4 | Select BBS XTERM |
| CTRL+SHIFT+F5 | Select LINUX; press again for the setup line |

## 4. Command Line

```text
telnet <server[:port]> [a] [b] [r] [o] [c]
```

`<server[:port]>` is the server name or IP address. The port is optional; the default is 23.

| Option | Effect |
| --- | --- |
| `a` | Turn off automatic download detection. Use it when a BBS misbehaves after sending a binary transfer offer. |
| `b` | Turn off blink support for faster rendering. |
| `r` | Use the alternate file-transfer behavior. Try it when X/YMODEM fails on a BBS. |
| `o` | Turn off ANSI rendering and use MSX-DOS text mode. |
| `c` | Turn off the custom CP437 font on MSX1. |

Examples:

```text
telnet bbs.hispamsx.org
telnet 192.168.0.10:23
telnet 192.168.0.10:23 b
telnet bbs.hispamsx.org o
telnet 192.168.0.10:34 a
```
