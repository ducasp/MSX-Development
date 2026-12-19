[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/R6R2BRGX6)

# SFTP - MSX UNAPI SFTP client

SFTP.COM is a two-pane MSX-DOS 2 file manager for the SSH UNAPI SFTP
subsystem. The left pane browses the local MSX-DOS 2 directory; the right
pane connects to a remote SFTP server. It supports directory navigation,
single-file upload and download, rename, delete, host-key confirmation and
transfer progress.

## Requirements

- MSX-DOS 2
- MSX2 or greater machine (V9938/V9958) with at least 128 KB VRAM
- A TCP/IP UNAPI implementation and an SSH UNAPI implementation with SFTP
  support (functions 20-31)
- A configured network connection; `Connect KEY` also requires a user key
  already loaded in the SSH UNAPI implementation

## What it does

- Two-pane file manager layout with local and remote path titles, 24 visible
  entries per pane, scrollable long names and half-height per-pane indicators.
- Local pane: lists the current MSX-DOS 2 directory, adds `..`, enters and
  leaves directories, and shows file sizes.
- Remote pane: starts as `(not connected)`. After connecting, it lists the
  remote directory, supports `..`, and shows 64-bit file sizes.
- F1 opens the Connect form with `Server`, `Port` (default `22`), `Username`
  and a masked `Password` field. `Connect PWD` uses the entered password;
  `Connect KEY` uses the pre-loaded SSH user key. After validation the client
  connects immediately, shows the host-key fingerprint for an unknown host,
  and loads the remote directory. F1 while connected disconnects.
- F2 transfers the selected regular file to the other pane's current
  directory. Local selections upload; remote selections download. A
  ` Transfer ` popup shows upload/download progress with a 30-cell bar and
  numeric percentage, then closes automatically. The destination pane reloads
  on success.
- F3 opens Rename for the selected file or directory on either pane.
- F4 opens Delete with a `[ No ]`/`[ Yes ]` confirmation for the selected file
  or directory on either pane. Directories can only be deleted when empty.
- F5 opens the ` About ` popup (`SFTP SSH UNAPI CLIENT v0.90`).
- ESC exits when disconnected. When connected it asks
  `Disconnect session and exit?` first. The original screen mode, width, font
  and function-key strings are restored on exit.

### Keyboard

| Key | Main screen |
|---|---|
| Tab | Switch active pane |
| Up / Down | Move selection; scroll the list when needed |
| Left / Right | Scroll long names in the active pane |
| Enter | Enter the selected directory or `..`; does nothing on files |
| F1 | Connect when disconnected; disconnect when connected |
| F2 | Upload/download the selected file |
| F3 | Rename the selected file or directory |
| F4 | Delete the selected file or directory |
| F5 | Show About |
| ESC | Exit, or confirm disconnecting first |

Inside popups, Left/Right/Up/Down select buttons or move the text cursor,
Enter/Space activates the focused field, button or action, Backspace/Delete
edit text, and ESC cancels or closes the popup. Full popup controls are in
`MANUAL.MD`.

### Download names

Remote filenames that are not valid MSX-DOS 8.3 names are converted on
download: the last dot becomes the extension separator, unsupported
characters become `_`, the base is limited to 8 characters and the extension
to 3. Name collisions are auto-numbered using `~1` through `~9`; for example
`pkg-config-1.29.2.tar.gz` becomes `PKG_CONF.GZ`, then `PKG_CO~1.GZ`.

## What it does not do

- No recursive directory deletion; directories must be empty.
- No directory transfer and no recursive upload/download; transfers are one
  file at a time.
- No transfer cancellation or resume, and no overwrite confirmation. Uploads
  create or overwrite the remote basename; downloads auto-number instead of
  overwriting. A failed transfer may leave a partial file.
- No filesystem attributes or permission editing: no mkdir, chmod, chown,
  symlink handling, or stat-by-path operations.
- Downloads are rejected when the remote file size exceeds the 32-bit
  MSX-DOS local file size limit.
- Both panes keep at most 64 entries; entries beyond that limit are omitted.
- Local names are limited to MSX-DOS 8.3 display rules (15 characters in the
  saved local entry name), remote names to 127 characters and remote paths to
  255 characters.
- A remote directory reload that fails partway through can leave the previous
  listing partly overwritten.

## Build

See `BUILDINSTRUCTIONS.MD`. From `UNAPI\SFTP` run:

```powershell
powershell -ExecutionPolicy Bypass -File .\BUILD_SFTP_410.PS1
```

Output is `bin\Release\sftp.com` with `.ihx`, `.map` and `.noi` files. The
build uses SDCC 4.1.0 and the old Fusion-C ABI.
