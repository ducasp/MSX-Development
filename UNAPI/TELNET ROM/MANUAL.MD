# TELNET ROM Manual

MSX UNAPI TELNET ROM Client v2.03

## Index

1. Capabilities
2. Profiles
3. Key Mappings
4. Main Menu

## 1. Capabilities

TELNET ROM is an ANSI terminal supplied as a ROM cartridge. It requires MSX2 or better and a UNAPI TCP/IP implementation. It always renders ANSI at 80x25 through MSX2ANSI; there is no MSX-DOS text-mode fallback. File transfer is not available.

ANSI mode supports 16 colors, bold, reverse, concealed text, blink,
underline, double underline, strike-through, bright foreground and
background colors, ACS line drawing, DECSTBM scroll regions, auto-wrap,
custom tab stops, and cursor hide/show. It ignores OSC, DCS, APC and PM
control strings instead of printing their contents. It also accepts the
VT52 commands used by BBSs.

| Setting | Default | Change |
| --- | --- | --- |
| ANSI rendering | Always on | Not changeable |
| Blink | Always on | Not changeable |
| Local echo | On | `CTRL+F2` toggles |
| Enter key | CR only | `CTRL+F3` toggles CR+LF |
| Wrap | Immediate in BBS ANSI and BBS XTERM; deferred in LINUX | `CTRL+F4` toggles |
| Tab stops | Fixed 8-column in BBS ANSI and BBS XTERM; custom in LINUX | Follows the terminal profile |
| Terminal profile | BBS ANSI | `CTRL+SHIFT+F3`, `CTRL+SHIFT+F4`, `CTRL+SHIFT+F5` |
| File transfer | Not available | Not available |

The ROM has no command-line options. Settings are changed with the keys below or by selecting another profile.

## 2. Profiles

Switch profiles while connected:

- `CTRL+SHIFT+F3`: BBS ANSI
- `CTRL+SHIFT+F4`: BBS XTERM
- `CTRL+SHIFT+F5`: LINUX

### BBS ANSI

Use this for ANSI BBSs that follow ANSI.SYS and SyncTERM conventions. This is the default profile for TELNET ROM. It uses immediate wrap, fixed 8-column tabs, and ANSI BBS sequences for the function, Home, End, Insert, Delete, Page Up and Page Down keys.

### BBS XTERM

Use this for BBSs and door games that expect xterm-style keys. It uses immediate wrap and fixed 8-column tabs. Home, End, Page Up, Page Down, Insert and Delete use xterm sequences. F1 through F4 use xterm sequences; F5 uses the normal F5 sequence.

### LINUX

Use this for Linux shells, ncurses programs, and other systems that expect `TERM=linux`. It uses deferred wrap and custom tab stops. Shift+Tab sends the Linux backtab, and Backspace sends the Linux DEL code.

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

### TELNET ROM commands

These keys control the ROM client. They are not sent to the host.

| Key | Action |
| --- | --- |
| CTRL+F2 | Toggle local echo |
| CTRL+F3 | Toggle CR / CR+LF |
| CTRL+F4 | Toggle deferred/immediate wrap |
| CTRL+F5 | Disconnect and return to the main menu |
| CTRL+SHIFT+F3 | Select BBS ANSI |
| CTRL+SHIFT+F4 | Select BBS XTERM |
| CTRL+SHIFT+F5 | Select LINUX; press again for the setup line |

`CTRL+F1` is not used. The ROM has no file transfer.

## 4. Main Menu

The ROM starts with this menu:

```text
1 - Connect to HispaMSX BBS
2 - Connect to Sotano MSX BBS
3 - Connect to Terra Brasilis BBS
4 - Enter server name and port to connect to
```

Press `1` to `4`. Option `4` asks for the server name or IP address, then the port number. The port accepts up to 5 digits.

After a disconnect, press any key to return to the main menu.
