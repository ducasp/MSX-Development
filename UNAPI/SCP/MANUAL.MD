# SCP Manual

## What SCP does

SCP.COM copies one file at a time between MSX-DOS 2 and an SSH server.
Use PUT to send a local MSX file to the remote host, or GET to download
one remote file to the MSX.

Quick examples:

```
SCP PUT 192.168.0.10 HELLO.TXT /home/ducasp/hello.txt
SCP GET 192.168.0.10 /home/ducasp/hello.txt HELLO2.TXT
SCP GET 192.168.0.10:2222 /home/ducasp/hello.txt HELLO2.TXT p
```

The port defaults to 22. The trailing `p` in the last example is a login
option; GET still needs the local filename before any options.

SCP does not open a shell or copy folders and wildcards. Run it once for
each file. Transfer details and build notes are kept in README.MD and
BUILDINSTRUCTIONS.MD.

## Requirements

- MSX-DOS 2.
- An SSH UNAPI implementation that supports SCP.
- A TCP/IP UNAPI implementation with DNS support when using a host name
  instead of an IP address.
- For public-key login (`p`), an SSH implementation that supports it and
  a key pair already set up. Check your implementation documentation for
  key management details.

## Command line

```
SCP PUT <server[:port]> <local file> <remote path> [a] [k] [p]
SCP GET <server[:port]> <remote path> <local file> [a] [k] [p]
```

PUT sends the local MSX file to the remote path.
GET receives the remote path into the local MSX file.

`<server[:port]>`
  IPv4 address or host name. If `:port` is omitted, port 22 is used.

`[a]`
  Try anonymous authentication.

`[k]`
  Use keyboard-interactive authentication. This has not been tested yet
  as no SSH implementations currently support it.

`[p]`
  Use public key authentication if supported by the implementation.
  Check your implementation documentation for details on key management.

Options are single letters and are case-insensitive. Put them after the
server and the two paths. Only `a`, `k`, and `p` are accepted; other SSH
flags are not used by SCP.

## Login and host keys

By default SCP asks for a username and password. With `p` it asks for the
username only and uses the key pair set up in the SSH implementation.
With `a` it skips the username and password prompts.

If the SSH implementation supports host-key verification, SCP displays
the server's SHA-256 fingerprint the first time you connect and asks
whether to trust it. Press `Y` to add it and continue, or `N` to stop.
Do not accept a fingerprint you were not expecting.

Usernames appear as you type. Passwords are shown as `*` characters.

## Transfers and failures

PUT sends the local file to the remote path. GET creates the local file,
replacing an existing file with the same name, and writes the remote file
into it.

If a GET fails or you press ESC during it, the partial local file is left
on disk. A failed PUT leaves the local source file unchanged. The SSH
connection is closed after each transfer.

## Display and cancellation

SCP uses plain MSX-DOS text output. While transferring it shows a spinner
and byte count, updating about twice a second, then prints a final result
line. Press ESC during a transfer to cancel; SCP closes the local file and
asks the server to abort the transfer.

## Building

See BUILDINSTRUCTIONS.MD. Build with BUILD_SCP_410.PS1 using SDCC 4.1.0
and the old Fusion-C ABI. MSX2ANSI and XYMODEM are not used.
