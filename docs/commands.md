# All 34 commands

[Ostrica 2.0](../README.md)  /  [Commands](commands.md)  /  [Examples](examples.md)  /  [Messages](errors.md#messages)

Click a command for a worked example. The numbers follow `hl` at the normal prompt. **Both** means the command also works at `#`. Recovery has its own numbering.

> [!NOTE]
> `<file>` means you need a file. `[folder]` means you can leave the folder out. Leave the brackets themselves out too. Inside a program, brackets do a different job. They mark an absolute jump.

| No. | Command | Shell | What it does |
| ---: | --- | --- | --- |
| 01 | [`hl [command]`](examples.md#hl) | Both | List the commands you can run here, or show the number of one. |
| 02 | [`vr`](examples.md#vr) | Both | Print the installed version. |
| 03 | [`ut`](examples.md#ut) | Normal | Show uptime in milliseconds. |
| 04 | [`wc`](examples.md#wc) | Normal | Show the logical write count, rounded down to hundreds. |
| 05 | [`wd`](examples.md#wd) | Normal | Print the current folder. |
| 06 | [`cd [folder]`](examples.md#cd) | Normal | Change folders. Omit the folder to go home. |
| 07 | [`ls [folder]`](examples.md#ls) | Normal | List files here or in a folder. Root lists the folders themselves. |
| 08 | [`mk <folder>`](examples.md#mk) | Normal | Create an empty lettered folder. |
| 09 | [`tc <file>`](examples.md#tc) | Normal | Create a new empty file. |
| 10 | [`ed <file> [text]`](examples.md#ed) | Normal | Open the editor, or replace a file with the supplied text. |
| 11 | [`ct <file>`](examples.md#ct) | Normal | Show the whole file as text or hex. |
| 12 | [`le <file>`](examples.md#le) | Normal | Preview up to three lines or three hex rows. |
| 13 | [`mv <source> <destination>`](examples.md#mv) | Normal | Move a file, or rename a file or folder. |
| 14 | [`cp <file> <destination>`](examples.md#cp) | Normal | Copy a file. A folder destination keeps the filename. |
| 15 | [`rm <path>`](examples.md#rm) | Normal | Delete a file or an empty folder. |
| 16 | [`ec [text]`](examples.md#ec) | Normal | Echo the rest of the line. |
| 17 | [`df`](examples.md#df) | Both | Show usage and file locations. In recovery, show size and physical header. |
| 18 | [`ds [password] [salt]`](examples.md#ds) | Both | Dump all 1,024 bytes. A password requests a checked plaintext view. |
| 19 | [`ns [salt]`](examples.md#ns) | Both | **Erase the disk** and create a fresh one. Default salt 42. |
| 20 | [`pg <source> <destination>`](examples.md#pg) | Normal | Assemble source into a binary file. |
| 21 | [`go <program>`](examples.md#go) | Normal | Launch a program for up to 16 instructions. |
| 22 | [`zn <program>`](examples.md#zn) | Normal | Give the new program the terminal until it ends. |
| 23 | [`ps`](examples.md#ps) | Normal | List processes and their states. |
| 24 | [`pi <pid>`](examples.md#pi) | Normal | Read the position, ticks and exit code of a process. |
| 25 | [`ex <pid>`](examples.md#ex) | Normal | Send TERM. The process exits with -15. |
| 26 | [`kl <pid>`](examples.md#kl) | Normal | Send KILL. The process exits with -9. |
| 27 | [`sg <signal> <pid>`](examples.md#sg) | Normal | Send 9, 15, 18 or 19 to kill, terminate, resume or pause. |
| 28 | [`on`](examples.md#on) | Both | Restart Ostrica and discard the current session. |
| 29 | [`of`](examples.md#of) | Both | Suspend until `on`. Drop any locked session key. |
| 30 | [`pw <password>`](examples.md#pw) | Both | Encrypt the entire physical disk once and return to recovery. |
| 31 | [`ul <password> [salt]`](examples.md#ul) | Both | Use an encrypted disk through RAM. Keep the disk locked. |
| 32 | [`jb <password> [salt]`](examples.md#jb) | Both | Decrypt the whole disk back to plaintext. |
| 33 | [`ok <salt>`](examples.md#ok) | Both | Check a plaintext header and open the disk. |
| 34 | [`sm [salt]`](examples.md#sm) | Both | Overwrite only the two plaintext header bytes. Default salt 42. |

A file can be `a`, `D/a`, `./a` or another [path](files.md). A PID is the decimal number after `#`. For `sg`, put the signal first. For `ds`, a salt always comes after a password.

> [!IMPORTANT]
> `ns` immediately erases the disk. `sm` and `pw` assume physical plaintext. If you’re at `#` and you’re unsure what’s on the chip, start with `df` and `ds`. [Pick the right way in](memory.md).

[See a full session](sessions.md) · [Recover a disk](recovery.md) · [Browse the source files](../ostrica/src/commands/)
