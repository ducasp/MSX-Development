# SFTP - MSX UNAPI SFTP client manual

## What SFTP.COM does

SFTP.COM is a two-pane MSX-DOS 2 file manager for the SSH UNAPI SFTP
subsystem. The left pane browses the local MSX-DOS 2 directory. The right pane
browses a remote SFTP server after you connect.

It can:

- browse local and remote directories;
- upload and download single files with a progress bar and percentage;
- rename local and remote files and directories;
- delete local and remote files and empty directories;
- verify an unknown remote host key before finishing a connection;
- show connection, host-key, transfer, rename and delete messages in popups;
- display an About popup with the client version.

## Requirements

- MSX-DOS 2.
- MSX2 or greater machine (V9938/V9958) with at least 128 KB VRAM.
- A TCP/IP UNAPI implementation and an SSH UNAPI implementation with SFTP
  support.
- A working network connection and DNS configuration when using a server name
  instead of a numeric IP address.
- For Connect PWD: a username and password accepted by the server.
- For Connect KEY: a user key already loaded in the SSH UNAPI implementation.
  The SSH UNAPI implementation must also report public-key authentication
  support.
- Host-key confirmation requires host-key verification support in the SSH
  UNAPI implementation.

## Starting SFTP.COM

Start it from the MSX-DOS 2 prompt:

```text
SFTP
```

It takes no command-line arguments. On startup it opens the two-pane screen
and initializes the UNAPI interfaces. If no usable TCP/IP or SSH UNAPI
implementation is found, connection attempts show the initialization error.

The local pane starts in the current MSX-DOS directory. Changing folders in
the local pane changes the current MSX-DOS directory while SFTP.COM is
running; the original local directory is restored when SFTP.COM exits.

## Main screen

The screen is split into two panes:

- Left pane: `Local:` path and local MSX-DOS 2 entries.
- Right pane: `Remote:` path and remote SFTP entries.

Each pane shows 24 entries at a time. Directories end in `/`. Files show their
size when it fits on the line. Long lines scroll horizontally with Left and
Right; the footer arrows show whether more content exists in each direction.

Every non-root directory has a `..` entry at the top. Select it and press
Enter to go to the parent directory. Enter on a file does nothing.

The active pane is highlighted. The bottom full-height line shows the function
keys. The half-height line below it shows, for each pane, the active-pane
marker, local/remote icon, up/down list-scroll indicators, left/right
horizontal-scroll indicators, and a 16-position selection track.

While disconnected, the right pane shows `(not connected)` and the status line
shows `F1 - Connect`. While connected, it shows `F1 - Disconnect`.

## Main screen keys

| Key | Action |
|---|---|
| Tab | Switch the active pane |
| Up | Select the previous entry; scroll the list when needed |
| Down | Select the next entry; scroll the list when needed |
| Left | Scroll the active pane's long lines left |
| Right | Scroll the active pane's long lines right |
| Enter | Enter the selected directory or `..`; no action on a file |
| Space | No action on the main screen; used to activate buttons in dialogs |
| F1 | Open the Connect form when disconnected; disconnect when connected |
| F2 | Transfer the selected file to the other pane |
| F3 | Rename the selected file or directory |
| F4 | Delete the selected file or directory |
| F5 | Open the About popup |
| ESC | Exit; when connected, ask for confirmation first |

## Connecting and disconnecting (F1)

When disconnected, F1 opens the ` Connect ` form:

- `Server:` blank; hostname or IP address.
- `Port:` pre-filled with `22`; digits only, up to 5 digits.
- `Username:` blank.
- `Password:` blank; characters display as `*`.

The form starts on Server. Tab or Down moves to the next control and wraps
from the action row back to Server; Up moves to the previous control and wraps
from Server to the action row. Enter on a field moves to the next control.
When a field is focused, Left/Right move the editing cursor, printable ASCII
inserts at the cursor, Backspace deletes before the cursor, and Delete deletes
at the cursor or the last character when the cursor is at the end. Field text
scrolls inside a 42-character window as you type. Limits are 127 characters
for Server, 127 for Username, 511 for Password and 5 digits for Port.

The action row has `[ Connect PWD ]`, `[ Connect KEY ]` and `[ Cancel ]`.
Use Left/Right to select an action and Enter or Space to activate it. ESC
closes the form.

- `Connect PWD` requires Server, Port, Username and Password. If one is blank,
  a message popup says `All fields are required` and returns to the form with
  the fields intact.
- `Connect KEY` requires Server, Port and Username; Password is ignored. If
  one is missing, a message popup says `Server, Port and Username required`
  and returns to the form.

After validation, the client opens the connection immediately. A
` Connecting ` popup shows the server and port, username, and either the
masked password or `Using Pre-Loaded User Key`. It has no button; the client
continues automatically. Errors return to the Connect form with the fields
intact.

If the server's host key is not known, the client shows ` Unknown Host Key `
with the server and its SHA-256 fingerprint. `[ Reject ]` is selected first
and `[ Accept ]` is to its right. Left or Up selects Reject, Right or Down
selects Accept, Enter or Space confirms, and ESC acts as Reject. Accept saves
the host key, finishes connecting and loads the remote directory. Reject or
ESC closes the pending connection and returns to the Connect form.

When the connection succeeds, the right pane loads the remote directory and
the status line changes to `F1 - Disconnect`.

Pressing F1 while connected disconnects immediately. The right pane returns to
`(not connected)` and the status line returns to `F1 - Connect`.

## Transferring a file (F2)

Select a regular file and press F2:

- If the local pane is active, the file is uploaded to the remote pane's
  current directory using the same name.
- If the remote pane is active, the file is downloaded to the local pane's
  current directory.

F2 while disconnected shows `Not connected`. Selecting a directory or `..`
shows `Select a file`.

A centered ` Transfer ` popup shows `Uploading...` or `Downloading...`, the
filename, and a 30-cell progress bar with a numeric percentage. The popup has
no buttons and no cancel key; it closes automatically when the transfer
finishes.

On success the destination pane reloads. Errors are shown in a message popup.
A failed transfer may leave a partial local or remote file.

Uploads create or overwrite the remote file with the selected basename
without asking for confirmation.

Downloads convert the remote name to a valid MSX-DOS 8.3 name:

- the last dot separates the extension;
- letters are uppercased;
- characters other than `A-Z` and `0-9` become `_`;
- the base name is limited to 8 characters and the extension to 3;
- collisions are auto-numbered with `~1` through `~9`.

For example, `pkg-config-1.29.2.tar.gz` downloads as `PKG_CONF.GZ`; a second
download becomes `PKG_CO~1.GZ`. If all numbered names through `~9` already
exist, the transfer fails with `Local name exists`.

Remote files larger than the 32-bit MSX-DOS file size limit cannot be
downloaded; the client shows `Remote file too large`.

## Renaming (F3)

F3 opens the ` Rename: <name> ` popup for the selected file or directory in
the active pane. `..` is ignored. On the remote pane while disconnected, F3
shows `Not connected`.

The `Name:` field starts with the current name and the cursor at the end.
Left/Right move the cursor, printable ASCII inserts at the cursor, Backspace
and Delete remove characters, and the text scrolls in a 42-character window.
Local names are limited to 15 characters; remote names are limited to 127
characters. `/` and `\` are rejected; local names also reject `:`, `*` and
`?`.

Tab, Up, Down or Enter moves from the Name field to the buttons. Left/Right
select `[ OK ]` or `[ Cancel ]`, Enter or Space activates the selected button,
and ESC closes the popup directly. Tab, Up or Down from the buttons returns to
the Name field.

OK rejects an empty name, `.` or `..`, disallowed characters, names already in
the current listing, and remote names that would make the remote path too
long. These errors show the reason in a message popup and return to the
Rename form with the text intact. A successful rename shows `Renamed` in a
result popup; Enter, Space or ESC closes it. Cancel or ESC closes without a
result.

## Deleting (F4)

F4 opens a ` Delete: <name> ` popup for the selected file or directory in the
active pane. `..` is ignored. On the remote pane while disconnected, F4 shows
`Not connected`.

The popup asks `Delete this file?` or `Delete this directory?`. `[ No ]` is
selected first. Left or Up selects No, Right or Down selects Yes, Enter or
Space confirms, and ESC acts as No.

Confirming No shows `Cancelled`; confirming Yes deletes the entry and shows
`Deleted`. Errors show the reason instead. Enter, Space or ESC closes the
result popup and reloads the pane after a successful delete.

Directories can only be deleted when they are empty. Recursive deletion is not
supported.

## About (F5)

F5 opens the ` About ` popup:

```text
SFTP SSH UNAPI CLIENT v0.90
2026 Oduvaldo Pavan Junior
github.com/ducasp
```

Press Enter, Space or ESC to close it.

## Leaving SFTP.COM

Press ESC on the main screen.

- When disconnected, SFTP.COM exits immediately.
- When connected, a confirmation popup asks `Disconnect session and exit?`.
  `[ No ]` is selected first; Left/Up selects No, Right/Down selects Yes, Enter
  or Space confirms, and ESC also means No. Yes disconnects and exits; No
  returns to the main screen.

On exit, SFTP.COM disconnects any active session, restores the original screen
mode and width, restores the system font and function-key strings, clears the
screen, restores the initial local directory, and returns to MSX-DOS 2.

## Popup and form controls

### Message, result and About popups

Enter, Space or ESC closes the popup.

### Connect form

| Key | Action |
|---|---|
| Tab / Down | Move to the next field or action row |
| Up | Move to the previous field or action row |
| Enter | Move to the next field; on the action row activate the selected action |
| Space | Activate the selected action on the action row |
| Left / Right | Move the text cursor in a field; choose an action on the action row |
| Backspace | Delete the character before the cursor |
| Delete | Delete at the cursor, or the last character when at the end |
| Printable ASCII | Insert at the cursor; Port accepts digits only |
| ESC | Close the form |

### Host-key confirmation

| Key | Action |
|---|---|
| Left / Up | Select `[ Reject ]` |
| Right / Down | Select `[ Accept ]` |
| Enter / Space | Confirm the selected choice |
| ESC | Reject and return to the Connect form |

### Rename popup

| Key | Action |
|---|---|
| Left / Right | Move the text cursor in the Name field; choose `[ OK ]` or `[ Cancel ]` on the buttons |
| Up / Down / Tab | Switch between the Name field and buttons |
| Enter | Move from the Name field to the buttons; activate the selected button |
| Space | Activate the selected button |
| Backspace | Delete the character before the cursor |
| Delete | Delete at the cursor, or the last character when at the end |
| Printable ASCII | Insert at the cursor, except `/` and `\` (and `:`, `*`, `?` locally) |
| ESC | Cancel and close the popup |

### Delete and Exit confirmations

| Key | Action |
|---|---|
| Left / Up | Select `[ No ]` |
| Right / Down | Select `[ Yes ]` |
| Enter / Space | Confirm the selected choice |
| ESC | Cancel, act as No, or close the result popup |

### Transfer popup

No keys are accepted while a transfer is running. The popup closes
automatically when the transfer finishes or fails.

## Current limitations

- Both panes hold at most 64 entries. Entries beyond 64 are omitted.
- Local names are limited to MSX-DOS 8.3 display rules and 15 characters in
  the local entry buffer. Remote names are limited to 127 characters and
  remote paths to 255 characters.
- Remote directory loading can leave a partly overwritten listing if it fails
  partway through a reload.
- Directory deletion only works on empty directories. Recursive delete is not
  available.
- Transfers handle one file at a time. Directory transfers and recursive
  upload/download are not available.
- Transfers cannot be cancelled or resumed, and there is no overwrite
  confirmation. Uploads overwrite or create the remote basename; downloads
  auto-number collisions. A failed transfer may leave a partial file.
- Downloads are rejected for remote files larger than the 32-bit MSX-DOS
  local file size limit.
- File permissions, ownership, timestamps, symlink handling, mkdir, chmod and
  chown operations are not exposed. There is no directory creation command and
  no remote shell or terminal mode.
