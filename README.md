# Ostrica

**One small computer, one serial cable, a whole little world.**

Ostrica is a small, resident operating environment designed for working with an embedded system directly from its serial terminal. It brings a shell, persistent filesystem, line editor, assembler and virtual machine together on the ATmega328P, so developers can create files, write programs and control hardware without uploading a new Arduino sketch for every operation.

Ostrica takes a practical approach to embedded computing: keep the interface straightforward, make the execution model easy to understand, and use the resources already available on the microcontroller. The goal is to provide a predictable environment that is useful for experimentation, hardware control and learning how a small computer works.

**Version:** 1.1.0 · **Target:** Arduino Uno R3, ATmega328P · **Language:** C++11

> [!TIP]
> Looking for release notes and other projects? Visit **[wowland.org](https://wowland.org)**.

## Why Ostrica?

A microcontroller normally runs a single firmware image. Making a small change, testing a different GPIO operation or trying a short program often means editing a sketch, compiling it and uploading it again.

Ostrica offers another way to work with that hardware.

- **Direct interaction** — work with files, programs and hardware through a compact serial command language.
- **Persistent storage** — keep source files and compiled programs in the Uno's internal EEPROM.
- **A self-contained programming environment** — edit, assemble and execute programs without a host-side assembler.
- **Two execution models** — use cooperative scheduling for ordinary processes, or Zen mode for uninterrupted execution.
- **A small instruction set** — work with registers, arithmetic, branches, terminal I/O and GPIO using 34 two-letter instructions.
- **Transparent behaviour** — inspect storage pages, executable bytes, process state and signed termination codes directly.
- **Lightweight integration** — use the Arduino AVR runtime and EEPROM driver without third-party dependencies, dynamic allocation or an external storage device.

Ostrica is an operating environment rather than a replacement for the Arduino bootloader or a native-code operating system. Its programs execute in a virtual machine; the Arduino core still handles the physical microcontroller's startup and interrupts.

## Contents

- [Getting started](#getting-started)
- [The terminal](#the-terminal)
- [Files and directories](#files-and-directories)
- [Writing your first program](#writing-your-first-program)
- [Commands](#commands)
- [The editor](#the-editor)
- [The instruction set](#the-instruction-set)
- [Processes and execution](#processes-and-execution)
- [Storage and recovery](#storage-and-recovery)
- [Messages and notation](#messages-and-notation)
- [Implementation](#implementation)
- [Memory footprint](#memory-footprint)
- [Good to know](#good-to-know)
- [Design philosophy](#design-philosophy)

## Getting started

### Hardware

Ostrica is tailored to the **Arduino Uno R3 with the Microchip ATmega328P**, the 8-bit AVR microcontroller running at 16 MHz on the Uno. Both the DIP and surface-mount implementations of that microcontroller use the same relevant resources.

| Resource | Arduino Uno R3 |
| --- | ---: |
| Flash memory | 32 KiB |
| Typical sketch flash allowance | 32,256 bytes with standard Uno bootloader |
| SRAM | 2 KiB |
| Internal EEPROM | 1,024 bytes |
| Digital I/O | D0–D13, plus A0–A5 as D14–D19 |
| Analog inputs | A0–A5, 10-bit ADC |
| PWM outputs | D3, D5, D6, D9, D10, D11 |
| Serial interface | Hardware UART, D0/D1 |

The runtime depends on the Uno's EEPROM geometry and pin numbering. It is not intended for the Uno R4, Mega, or an arbitrary Arduino-compatible board. The AVR build checks that the target MCU is the ATmega328P; the same MCU on another board does not by itself guarantee identical electrical or clock behaviour.

### Using the supplied sketch

The repository is arranged so the Arduino sketch can be opened directly:

```text
README.md
Ostrica/
    Ostrica.ino
    ostrica.cpp
```

1. Install the Arduino IDE and its **Arduino AVR Boards** core.
2. Open `Ostrica/Ostrica.ino`, keeping `ostrica.cpp` beside it in the `Ostrica` directory.
3. Select **Arduino Uno** and the board's serial port.
4. Verify the sketch, check the compiler's flash and SRAM report, then upload it.
5. Open the serial monitor or a compatible terminal with the settings below.

| Terminal setting | Value |
| --- | --- |
| Baud rate | 115200 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Line ending | LF, CR or CRLF |
| Local echo | Off |
| Software flow control | Off, if configurable |
| Character encoding | UTF-8 recommended |

A Unicode-capable terminal displays the stylised greeting. The rest of the interface is predominantly ASCII.

For Arduino CLI users, with the AVR core already installed:

```sh
arduino-cli compile --fqbn arduino:avr:uno Ostrica
arduino-cli upload --fqbn arduino:avr:uno --port /dev/ttyACM0 Ostrica
```

Replace `/dev/ttyACM0` with the actual board port. On Windows this may be a `COM` port.

### Integrating into another `.ino` project

`ostrica.cpp` is a normal C++ translation unit. Copy it into your sketch directory and declare the two public entry points in your `.ino` file:

```cpp
namespace ostrica {
void initialize();
void run();
}

void setup() {
    ostrica::initialize();
}

void loop() {
    ostrica::run();
}
```

This is the complete supplied sketch. `initialize()` configures serial at 115200 baud, waits 1500 ms, prints the greeting and mounts storage. `run()` handles the terminal, commands and process scheduling. The Arduino build system compiles the companion `.cpp` automatically.

> [!IMPORTANT]
> Do not also `#include "ostrica.cpp"` in the sketch. Doing so while Arduino compiles the same `.cpp` separately can create duplicate definitions. Ostrica owns the hardware serial stream, EEPROM layout and its own execution loop. It is not a nonblocking service to place beside another serial command parser or unrelated EEPROM writer. `run()` can wait for terminal input.

No third-party libraries are required. The implementation uses `Arduino.h`, `EEPROM.h`, `stdint.h`, `stdlib.h`, `string.h` and `avr/pgmspace.h` from the standard Arduino AVR toolchain.

### First startup

A fully erased EEPROM is initialized automatically. A valid Ostrica filesystem is mounted without clearing files. Other invalid or unrecognized EEPROM contents enter safe mode without automatically formatting them.

A normal session begins like this:

```text
𝒽ℯ𝓁𝓁ℴ
~$ vr
1.1.0
~$
```

If the prompt is `#` instead, the filesystem has not mounted. Use `df` and `ds` to inspect the image before deciding whether to initialize it with `ns`.

> [!CAUTION]
> `ns` is destructive. It initializes a new filesystem, discards all stored files and processes, and resets logical wear accounting. Save any needed EEPROM data elsewhere before using it. Uploading the sketch does not in itself request a filesystem format.

## The terminal

Ostrica uses a small symbolic language. Commands are lowercase and two letters long, instructions are uppercase and two letters long, and diagnostic blocks have matching 24-dot boundaries. File displays use three double quotes on their own lines instead. Read the arrows from the process’s point of view: `←` brings a byte in, `→` sends one out, and `=>` hands an exit code back to the terminal.

| Prompt or prefix | Meaning |
| --- | --- |
| `~$ ` | Shell in home directory |
| `A$ ` | Shell in directory A (similarly B–Z) |
| `/$ ` | Shell in the root directory index |
| `# ` | Safe-mode shell, independent of filesystem paths |
| `#00 \| ` | Zero-based editor line, or numbered diagnostic/listing |
| `#1 <- ` | Process 1 is requesting an input byte |
| `#1 -> ` | Output from process 1 |
| `#1` | Process 1 was launched |
| `1 => 0` | Process 1 terminated successfully |
| `@arg` | A symbolic status or error |

The help index numbers commands from one; the editor numbers physical source lines from zero. A process ID is neither of those numbers. The prefix determines the context.

The shell accepts at most 95 input bytes per line. CR or LF submits the line; the LF following a CR is ignored. Backspace and DEL remove a buffered byte. Spaces and tabs separate arguments. The command parser trims leading and trailing spaces and tabs; it does not implement pipelines, redirection, shell expansion, general quoting or command chaining. A line with unsupported control bytes or excess length is rejected rather than executing a truncated command.

> [!TIP]
> Use the serial monitor's Send button or Enter to submit one complete line at a time. At a numbered editor prompt, enter the source text without the displayed number. At a PID input prompt, enter data for that process, not a shell command.

### Help

```text
~$ hl
........................
#01 | hl
#02 | vr
#03 | ut
#04 | wc
#05 | wd
#06 | cd
#07 | ls
#08 | mk
#09 | tc
#10 | ed
#11 | ct
#12 | le
#13 | mv
#14 | cp
#15 | rm
#16 | ec
#17 | df
#18 | ds
#19 | ns
#20 | pg
#21 | go
#22 | zn
#23 | ps
#24 | pi
#25 | ex
#26 | kl
#27 | sg
#28 | on
#29 | of
........................
```

The terminal help intentionally lists names only. This README provides their syntax and behaviour. Help ordinals are generated from the commands available in the active mode rather than being fixed internal command IDs.

## Files and directories

The filesystem uses single-character names to keep its persistent metadata small. A directory is an uppercase letter `A`–`Z`; a file is a lowercase letter `a`–`z`. Home is `~`, and `/` is the root directory index.

There is one level of directories. Home and the uppercase directories contain files; root lists those directories and cannot directly contain files. Names are case-sensitive. There are no extensions, nested directories or arbitrary long names.

| Path | Meaning |
| --- | --- |
| `a` | File a in the current directory, if it is not root |
| `A/a` | File a in directory A |
| `/A/a` | Same explicit file |
| `~/a` | File a in home |
| `A`, `/A` | Directory A |
| `~` | Home |
| `/`, `..` | Root index |
| `.` | Current directory (directory argument only) |

Forms such as `./a`, `../a`, `/~/a` and nested paths are not supported. Use an explicit directory-qualified file path instead.

```text
~$ mk A
+A
~$ tc A/a
+a
~$ ls
@emp
~$ ls /
~ A
~$ cd A
A$ ls
a
A$ ed a "hello world"
+a
A$ ct a
"""
hello world
"""
A$ cd
~$ cp A/a b
=b
~$ ls
b
```

`ls` lists the current directory, not every file in EEPROM. `ls /` lists directories. In the example, home is empty until `cp` creates `~/b`.

Empty directories use five compact metadata entries. Home initially occupies one entry; its first file releases that entry. A directory with files is represented by those files' records. An uppercase directory disappears when its last file is removed or moved elsewhere; recreate it with `mk` if needed. Home always exists. If the current uppercase directory disappears, the shell returns to root. There are 26 available names per directory, with total file count constrained by the 253 usable pages.

### A path is a little address

Suppose you're in `A` and want a note in `C`. The slash is important: it separates the directory from the one-letter filename.

```text
A$ mk C
+C
A$ tc C/c
+c
A$ ed C/c "Lorem ipsum dolor sit amet."
+c
A$ ct c
@fnf
A$ ct C\c
@ivp
A$ ct C/c
"""
Lorem ipsum dolor sit amet.
"""
A$ rm C/c
-c
A$ ct C/c
@dnf
```

The first failed read looked for `A/c`; the second used an unsupported backslash. The third found the note. After removal, C has no files left, so the directory itself disappears. Those distinctions are why `@fnf`, `@ivp` and `@dnf` are different messages.

## Writing your first program

Ostrica programs are ordinary text files. The assembler converts them into three-byte virtual machine instructions and stores the result as another file. There is no need to recompile the Arduino sketch when changing a VM program.

### 1. Create a source file

Enter `ed s` in home and type the following five lines. The editor displays its own line numbers; do not type those prefixes. Save and leave with `^q`.

```text
~$ ed s
........................
[^o][^z][^y][^u][^s][^q][^x]
#00 | OO 'n'
#01 | II F
#02 | ZQ F [0]
#03 | OO 'y'
#04 | GG
#05 | ^q
+s
........................
```

The program prints `n`, requests a byte in register F, and branches back to instruction zero if F is zero. Otherwise it prints `y` and terminates. The brackets make `[0]` an absolute instruction index.

### 2. Assemble it

```text
~$ pg s b
+b
~$ ct b
"""
0000: 7E ED 00 19 | 00 00 CC 00 | 00 7E F8 00 | 00 00 00
"""
```

`pg` creates or replaces the destination file on successful assembly. `ct b` recognizes nontext content and displays the actual logical file bytes in hexadecimal. The offsets are relative to the file, not raw EEPROM addresses. Keep `s` to make subsequent edits.

### 3. Run it

```text
~$ go b
#1
#1 -> n
#1 <-
#1 -> n
#1 <- y
#1 -> y
1 => 0
~$ pi 1
#1 5/5 8 0
```

At the first `#1 <-` prompt, press Enter to supply zero. At the second, enter `y` followed by Enter. Any nonzero byte would take the same success path in this particular program. The input echo is separate from the program's `#1 -> y` output.

`1 => 0` is the termination receipt. `pi 1` shows that the process reached the end of its five instructions and completed eight instructions in total, including the repeated loop.

### 4. Choose how it executes

Use `go b` to start the program with a 16-instruction quantum. If it is still running when the quantum finishes, the shell returns and later shell lines advance the scheduler. Use `zn b` when a finite program should run directly to completion without returning to the shell between quanta.

```text
~$ zn b
#2
#2 -> n
#2 <- y
#2 -> y
2 => 0
```

> [!WARNING]
> Zen mode does not enforce a time quantum. A program that never exits and never reaches a cancellable input prompt can keep the shell unavailable until the board is reset. Begin with `go` while testing a new program.

### One more run: input is a byte

Here is a seven-instruction program from a real Uno session, with the terminal formatting used in 1.1.0. Start in directory A, save the following as `a`, and assemble it with `pg a b`.

```text
ZZ F
ZZ S
OO 'n'
II S
ZQ S [2]
OO 'y'
GG
```

```text
A$ go b
#1
#1 -> n
#1 <- 10
@arg
#1 <- 0
#1 -> y
1 => 0
A$ ps
........................
#1 | D | *7 | 7
........................
A$ go b
#2
#2 -> n
#2 <- ^c
2 => -9
A$ pi 2
#2 3/7 3 -9
```

`10` is two characters. `0` is one character, but its ASCII value is 48, so the zero branch is not taken. Press Enter on an empty input line if you want an actual zero byte. The second run is killed at instruction 3, before the input instruction has completed. The examples use the actual program and its register behaviour, with a new illustrative PID sequence.

## Commands

Ostrica provides 29 commands. The following table is a quick reference; the sections below describe each command individually.

In syntax examples, `f` means a file path, `D` a directory path, `S` a source path, `d` a destination path, and `PID` a positive decimal process identifier. These are placeholders, not literal brackets to type.

| No. | Command | Syntax | Purpose |
| ---: | --- | --- | --- |
| 01 | `hl` | `hl` / `hl cmd` | List commands |
| 02 | `vr` | `vr` | Version |
| 03 | `ut` | `ut` | Uptime in milliseconds |
| 04 | `wc` | `wc` | Approximate EEPROM write count |
| 05 | `wd` | `wd` | Working directory |
| 06 | `cd` | `cd` / `cd D` | Change directory |
| 07 | `ls` | `ls` / `ls D` | List directory contents |
| 08 | `mk` | `mk D` | Make an uppercase directory |
| 09 | `tc` | `tc f` | Touch an empty file |
| 10 | `ed` | `ed f` / `ed f text` | Edit or replace file contents |
| 11 | `ct` | `ct f` | Display complete file |
| 12 | `le` | `le f` | Preview file |
| 13 | `mv` | `mv S d` | Move or rename |
| 14 | `cp` | `cp S d` | Copy file |
| 15 | `rm` | `rm S` | Remove file or empty directory |
| 16 | `ec` | `ec` / `ec text` | Echo text |
| 17 | `df` | `df` | Storage metrics and file pages |
| 18 | `ds` | `ds` | Raw EEPROM dump |
| 19 | `ns` | `ns` | Initialize a new system |
| 20 | `pg` | `pg S d` | Assemble a program |
| 21 | `go` | `go f` | Launch with a time quantum |
| 22 | `zn` | `zn f` | Launch in Zen mode |
| 23 | `ps` | `ps` | Process list |
| 24 | `pi` | `pi PID` | Process information |
| 25 | `ex` | `ex PID` | Terminate a process |
| 26 | `kl` | `kl PID` | Kill a process |
| 27 | `sg` | `sg SIGNAL PID` | Send a signal |
| 28 | `on` | `on` | Software restart |
| 29 | `of` | `of` | Soft-off |

### `hl` — Help

**Syntax:** `hl` or `hl cmd`

List all commands available in the current mode, or select one command by its name. Help shows names and display ordinals only. Unknown names return `@unk`; known commands unavailable in safe mode return `@saf`.

```text
~$ hl zn
........................
#22 | zn
........................
```

### `vr` — Version

**Syntax:** `vr`

Print the installed Ostrica version. Available in both normal and safe mode.

```text
~$ vr
1.1.0
```

### `ut` — Uptime

**Syntax:** `ut`

Print the elapsed milliseconds since Ostrica initialized, restarted with `on`, or successfully formatted with `ns`. It is not a wall clock. The value depends on the board's running time.

```text
~$ ut
12742
```

### `wc` — Write count

**Syntax:** `wc`

Print the approximate number of tracked changed-byte EEPROM writes, rounded down to the nearest hundred. The `~` prefix means the value is an estimate. Persisted write reservations may make the count conservative after restart. See [Wear accounting](#wear-accounting).

```text
~$ wc
~500
```

### `wd` — Working directory

**Syntax:** `wd`

Print the current directory character. This is the same directory shown before `$` in the shell prompt.

```text
A$ wd
A
```

### `cd` — Change directory

**Syntax:** `cd` or `cd D`

Select an existing directory. With no argument, return to home. `cd /` and `cd ..` select root; `cd .` leaves the directory unchanged. A successful change is reflected in the next prompt without an additional receipt.

```text
~$ cd A
A$ cd ..
/$ cd
~$
```

### `ls` — List

**Syntax:** `ls` or `ls D`

List the lowercase file names in the current or specified directory, in alphabetical order. Listing root shows home and the existing uppercase directories. An empty file list prints `@emp`. Listing a different directory does not change the working directory.

```text
~$ ls /
~ A B
~$ ls A
a c
```

### `mk` — Make directory

**Syntax:** `mk D`

Create an uppercase directory using one empty-directory metadata entry. `mk A` creates A; `mk a` is invalid because lowercase names identify files. Duplicate directories return `@dex`; exhausted empty-directory entries return `@gfu`.

```text
~$ mk C
+C
```

### `tc` — Touch

**Syntax:** `tc f`

Create an empty file, occupying one four-byte storage page. An existing file is not truncated; attempting to touch it returns `@fex`. The parent directory must exist.

```text
~$ tc C/a
+a
```

### `ed` — Edit

**Syntax:** `ed f` or `ed f text`

Open the line editor, loading existing text if present. A new file is created when it is first successfully saved. Use `^q` to save and exit, or `^x` to discard unsaved changes. Nontext files cannot be opened in the interactive editor (`@txt`); an active executable is protected (`@fbu`).

The inline form replaces or creates a file directly with the supplied remainder of the command, without appending LF. Surrounding double quotes are stripped when the text starts and ends with a quote; an unmatched opening quote is rejected. There is no escape processing or general shell quoting.

```text
~$ ed a "hello world"
+a
~$ ct a
"""
hello world
"""
```

`ed a ""` creates or replaces `a` with an empty file. See [The editor](#the-editor) for multiline editing.

### `ct` — Cat

**Syntax:** `ct f`

Display a complete file between two lines of `"""`. Text is printed directly, followed by a terminal newline if the content did not end in LF. Empty files display two adjacent delimiter lines. Nontext files use the same delimiters around a hexadecimal dump, with 16 logical payload bytes per row and four-byte visual groups. No EEPROM header or padding is included in a file dump.

```text
~$ ct b
"""
0000: 7E ED 00 19 | 00 00 CC 00 | 00 7E F8 00 | 00 00 00
"""
```

Text detection examines the file content before display, not its name or first few bytes. Tabs, CR, LF and bytes 32–254 except DEL are considered text bytes; other control bytes trigger hexadecimal display. This is a byte-based test, not a complete UTF-8 validator. Every valid assembled instruction includes a nontext operand byte, so compiled programs always take the hexadecimal path. File copies and moves retain this behaviour without separate file-type metadata.

### `le` — Less

**Syntax:** `le f`

Display a compact preview rather than the whole file, also between two lines of `"""`. For text, stop after three LF-terminated lines or 64 payload bytes, whichever limit is reached first. For binary files, show at most three hexadecimal rows (48 payload bytes). The final row may be shorter. There is no scrolling pager or continuation prompt.

```text
~$ le a
"""
first line
second line
third line
"""
```

For the seven-instruction program from the previous example, compare the two commands:

```text
A$ le a
"""
ZZ F
ZZ S
OO 'n'
"""
A$ ct a
"""
ZZ F
ZZ S
OO 'n'
II S
ZQ S [2]
OO 'y'
GG
"""
```

A byte-limited text preview can end inside a multibyte character. Use `ct` to read the whole text file. As with `ct`, the complete file is classified before the preview is chosen, so nontext content beyond the preview limit still selects hexadecimal display.

### `mv` — Move

**Syntax:** `mv S d`

Move or rename a file. The destination may be an explicit file path or a directory path other than root, in which case the file keeps its lowercase name. An existing destination is not overwritten. A file move changes its persistent header rather than duplicating the payload.

```text
~$ mv a A/b
>b
~$ mv A C
>C
```

The second form renames an uppercase directory to an unused uppercase letter. Moving the current directory updates the prompt. Active executable records and directories containing them cannot be moved or renamed.

### `cp` — Copy

**Syntax:** `cp S d`

Copy a file to a new name or directory. The source remains intact; the destination must not exist. Text and binary payloads are copied exactly, subject to available contiguous storage. Directory trees are not copied.

```text
~$ cp C/b ~/a
=a
```

### `rm` — Remove

**Syntax:** `rm S`

Remove a file or an empty uppercase directory. All pages belonging to a removed file are erased to `FF`. Root and home are protected, nonempty directories cannot be removed, and runnable or stopped executables remain protected.

```text
~$ rm a
-a
```

If an uppercase directory loses its final file, the directory disappears. Removing the active directory or its final file may return the shell to root.

### `ec` — Echo

**Syntax:** `ec` or `ec text`

Print the remainder of the command literally, after shell whitespace trimming. With no argument, print an empty line. Quotes and backslashes have no special meaning for `ec`.

```text
~$ ec "hello world"
"hello world"
```

### `df` — Disk free

**Syntax:** `df`

Show storage statistics and the starting page of each file. All page counts and file page numbers are decimal. The file paths are enclosed in parentheses so identical lowercase names in different directories remain distinguishable. All labels occupy five columns before the space and pipe, keeping the pipes vertically aligned, including in safe mode.

```text
........................
fil   | 2
dir   | 2
use   | 22
max   | 231
fre   | 231
(A/a) | 2
(~/b) | 16
........................
```

This example represents two stored records occupying 22 pages on a filesystem with an uninterrupted 231-page free region. It is an example of a particular allocation, not a fixed report.

| Label | Meaning |
| --- | --- |
| `fil` | Number of file records |
| `dir` | Home plus existing uppercase directories; root is excluded |
| `use` | Occupied data pages |
| `max` | Largest contiguous erased run, in pages |
| `fre` | Total erased data pages |
| `(A/a)` | File path and its zero-based physical starting page |
| `eep` | EEPROM size in bytes, reported in safe mode |
| `sig` | Two raw filesystem signature bytes, reported in safe mode |

The physical byte address of page 16 is `16 × 4 = 64`, or `0x0040`. `max` can be smaller than `fre` when free pages are fragmented. See [Storage and recovery](#storage-and-recovery).

### `ds` — Disk dump

**Syntax:** `ds`

Display all 1,024 EEPROM bytes, including metadata, free pages and the reserved final page. The left column is the hexadecimal physical byte address; each row contains four groups of four bytes. The dump is read-only and available in safe mode.

A fresh initialized filesystem begins with:

```text
........................
0000: 04 03 00 7E | FF FF FF FF | FF FF FF FF | FF FF FF FF
0010: FF FF FF FF | FF FF FF FF | FF FF FF FF | FF FF FF FF
```

The actual dump continues through `03F0` and ends with the 24-dot separator. Unlike `ct`, `ds` includes EEPROM storage overhead and padding.

### `ns` — New system

**Syntax:** `ns`

Initialize a fresh filesystem, erase data pages and the reserved page, restore metadata, reset logical write accounting, discard VM processes, reset uptime and return to home. It is available in normal and safe mode. Success prints `@rdy`.

```text
# ns
@rdy
~$
```

> [!CAUTION]
> There is no confirmation prompt. `ns` destroys all stored files, and resetting the logical write counter does not reverse physical EEPROM wear.

### `pg` — Program

**Syntax:** `pg S d`

Assemble a text source file into a binary destination. The source and destination may be in different directories. A successful assembly creates or replaces the destination and prints its lowercase name. The destination need not already exist. Source and destination may be identical, but doing so replaces the source on success.

```text
~$ pg A/a ~/b
+b
```

Assembly errors report the status, physical source line and 24-caret marker before any destination write is attempted. Storage and active-executable restrictions still apply. The assembler's complete language is described in [The instruction set](#the-instruction-set).

### `go` — Go

**Syntax:** `go f`

Allocate a process for a compiled file and immediately execute its first quantum, at most 16 instructions. A successful launch prints `#PID`. A continuing process remains runnable and resumes on later scheduling passes. Input instructions display `#PID <- `; output uses `#PID -> `. Termination prints `PID => status`.

```text
~$ go b
#1
#1 -> n
#1 <- y
#1 -> y
1 => 0
```

Empty files, text files and files with an invalid executable length return `@biv`. The VM validates each fetched instruction before executing it. A binary may still contain invalid instructions and terminate with a signed VM fault.

### `zn` — Zen

**Syntax:** `zn f`

Launch a compiled file and execute it without the 16-instruction quantum limit. The process uses the same registers, decoder, I/O, GPIO and fault handling as `go`. Other processes do not execute instructions during this run. The shell resumes when the Zen process exits, faults or is cancelled at an input prompt.

```text
~$ zn b
#2
#2 -> n
#2 <- y
#2 -> y
2 => 0
```

> [!WARNING]
> Zen is exclusive, cooperative execution, not a priority setting. If a program never reaches termination or an input prompt, commands such as `kl` cannot be entered. A hardware reset is the reliable way to recover from such a loop. While waiting at `#PID <- `, type `^c` and Enter or send Ctrl+C to kill the process (`-9`). `^x` or Ctrl+X remains available for input cancellation (`-13`).

### `ps` — Processes

**Syntax:** `ps`

List allocated process slots, including retained terminated processes. The fields are PID, state, program counter and completed instruction ticks, separated by ` | `. The `*` marks the program counter (the next instruction index, or the end index after normal termination). The output is delimited with 24 dots. An empty process table prints `@emp`.

```text
........................
#1 | R | *4 | 16
#2 | D | *5 | 5
........................
```

| State | Meaning |
| --- | --- |
| `R` | Runnable |
| `T` | Stopped by signal |
| `D` | Dead; status retained until slot reuse |

The display is a snapshot before the scheduling pass that follows the command. A process may therefore advance after `ps` prints its state.

### `pi` — Process information

**Syntax:** `pi PID`

Inspect one process: PID, current instruction index / instruction count, completed instruction ticks and signed exit code. The PID argument is a decimal number without the `#` prefix.

```text
~$ pi 1
#1 5/5 8 0
```

This reports process 1 at the end of five instructions, with eight completed instructions and status zero. A live process has status zero until it terminates. `@pfn` indicates the requested PID is absent.

### `ex` — Exit

**Syntax:** `ex PID`

Queue signal 15 (TERM) for a process. It is delivered at the next scheduling boundary and ends that process with `-15`. This is a VM termination signal, not a user-defined handler or a request to stop the whole OS.

```text
~$ ex 1
1 => -15
```

### `kl` — Kill

**Syntax:** `kl PID`

Queue signal 9 (KILL). On delivery, terminate the selected process with `-9`. KILL cannot be replaced by another pending signal. The binary becomes writable again when no live or stopped process references it.

```text
~$ kl 2
2 => -9
```

### `sg` — Signal

**Syntax:** `sg SIGNAL PID`

Queue one of four supported decimal signal numbers. The order is signal first, PID second.

| Number | Signal | Effect |
| ---: | --- | --- |
| 9 | KILL | Terminate, status -9 |
| 15 | TERM | Terminate, status -15 |
| 18 | CONT | Resume a stopped process |
| 19 | STOP | Stop a runnable process |

```text
~$ sg 19 1
~$ ps
........................
#1 | T | *4 | 16
........................
~$ sg 18 1
```

A successful signal queue has no generic acknowledgement; termination receipts appear when applicable. Unsupported signals return `@sig`, missing PIDs return `@pfn`, and signaling a dead process returns `@pde`. See [Processes and execution](#processes-and-execution).

### `on` — On

**Syntax:** `on`

Perform a software restart. Clear the VM process table, reset Ostrica uptime, remount storage and select home if the mount succeeds. A normal restart prints `@rdy`; a failed mount returns to safe mode. No physical MCU reset, bootloader invocation or EEPROM formatting is requested. It is the only command accepted in soft-off mode.

### `of` — Off

**Syntax:** `of`

Suspend normal commands and scheduling. Print `@off` and retain the current shell prompt. A nonempty line other than `on` returns `@onr`. The board remains electrically powered.

```text
~$ of
@off
~$ ls
@onr
~$ on
@rdy
~$
```

Neither `on` nor `of` resets GPIO outputs. They are software operations, not power switches or electrical safety controls.

## The editor

The editor is a line-oriented workspace rather than a full-screen editor. Existing text is displayed with zero-based physical line numbers, followed by the number for the next appended line. A new line is stored with LF; when an existing file ends without LF, appending inserts the missing separator first.

```text
~$ ed a
........................
[^o][^z][^y][^u][^s][^q][^x]
#00 | first
#01 | second
#02 | ^z
-
#01 | ^y
#01 | second
#02 | ^q
+a
........................
```

### Controls

| Typed control | Keyboard equivalent | Behaviour |
| --- | --- | --- |
| `^o` | Ctrl+O | Display visible text with line numbers, or `@emp` |
| `^z` | Ctrl+Z | Undo one visible line |
| `^y` | Ctrl+Y | Redo one retained line |
| `^u` | Ctrl+U | Clear all visible text, retaining redo history |
| `^s` | Ctrl+S | Save and remain in the editor |
| `^q` | Ctrl+Q | Save and exit after success |
| `^x` | Ctrl+X | Exit without saving unsaved changes |

Type the two-character caret form followed by Enter, or send the corresponding raw control byte at a clean editor prompt. Raw controls act immediately without Enter. Some terminals intercept Ctrl+S and Ctrl+Q for flow control; the typed forms work without relying on those keyboard shortcuts. A line that exactly matches one of these control forms cannot be entered as literal interactive text; inline `ed` can store such text.

Undo and redo operate on entire lines. They do not store a separate copy of the file: the editor maintains visible length and retained length within the same 758-byte workspace. Redo advances through the retained bytes. Clearing with `^u` is reversible through repeated `^y`; appending a new line after undo replaces the old redo branch. Saving does not discard the history during that editor session.

Think of the history as a movable boundary inside the same buffer:

```text
                   visible | retained redo history
write first, second: first second |
^z                 : first        | second
^y                 : first second |
^z, write third     : first third  | (old second discarded)
```

Undo moves the visible boundary back; redo moves it forward. Saving writes just the visible bytes to EEPROM. Nothing needs to be duplicated to keep an undo history.

The editor does not support random-access cursor positioning or arbitrary replacement of a middle line. To change an earlier line, undo to that line and enter the remaining text again, or clear and re-enter the file. The history is not persisted when leaving the editor.

> [!NOTE]
> `^x` leaves the most recent saved EEPROM version intact. A failed ordinary save leaves the editor open with its visible content; use `^x` if you decide not to keep it. If a storage mutation invalidates the filesystem mount, the editor exits into safe mode. The shared workspace cannot exceed 758 bytes, and the per-line input limit is 95 bytes.

The numbered editor prompt describes the physical file lines, including blank lines. Assembly instruction numbering is a separate concept: comments and blank lines do not generate executable instructions.

## The instruction set

Ostrica programs execute on a small register-based virtual machine. The assembler and the VM share the instruction definitions, so the accepted operand forms and the decoder's validation rules agree. Instructions are not AVR machine instructions and cannot directly address arbitrary SRAM or hardware registers.

### Registers and values

| Index | Register | Role |
| ---: | --- | --- |
| 0 | `F` | General purpose |
| 1 | `S` | General purpose |
| 2 | `T` | General purpose |
| 3 | `Q` | General purpose |
| 4 | `C` | General purpose |
| 5 | `X` | General purpose |
| 6 | `H` | General purpose |
| 7 | `O` | Constant zero, read-only |

All seven writable registers and the last-result latch begin at zero when a process is created. Each register holds a 16-bit word. Signed arithmetic interprets it as a two's-complement value in the range -32768 to 32767; arithmetic results wrap modulo 65536. Multiplication and division use widened intermediates, including the division of -32768 by -1, whose wrapped result is -32768. Bitwise operations work on the word representation. An instruction that writes a register also updates the signed last-result latch with the wrapped value. Branches using that latch therefore test the stored result rather than an independent carry or overflow flag.

The assembler uses the following operand forms:

| Operand | Meaning | Examples |
| --- | --- | --- |
| `r` | Register | `F`, `Q`, `O` |
| `v` | Register or ordinary immediate | `S`, `-5`, `0x7F`, `'A'` |
| `t` | Relative or absolute branch target | `-1`, `F`, `[3]`, `[S]` |

Ordinary immediates range from -127 to +127, inclusive. Use decimal, C-style octal or hexadecimal numbers, with an optional sign. For example, `10`, `012` and `0xA` denote the same value. A single ASCII character in single quotes denotes its byte value, provided it fits the immediate range; `'A'` is 65 and `' '` is 32. Character literals contain exactly one byte and do not support backslash escapes or multibyte characters. Larger 16-bit values can be constructed through arithmetic in registers.

`O` can be read but never written. For example, `CC F O` is valid and sets F to zero; `CC O F` is rejected. An operand that denotes a pin, branch condition or value rather than a writable destination may read O.

### Writing assembly

Use one instruction per physical line. Whitespace separates operands, and mnemonics and register names are uppercase and case-sensitive. Commas are not operand separators.

```text
CC F 3
DD F
IF F -1
GG
```

Blank lines and lines beginning with `;` or `#` are ignored. Outside character literals, `;` or `|` starts an end-of-line comment. An optional numbered listing prefix such as `#00 | ` or `00 | ` is accepted; the printed number does not assign an instruction address. CR bytes are ignored. There are no labels, macros, includes, expressions, native assembly instructions or relocation directives.

A source file can occupy at most 758 bytes, each physical source line at most 95 bytes, and each token at most 15 bytes. These limits include the effects of any listing prefixes or comments stored as part of the source. The assembler rejects invalid source bytes, unknown instructions, invalid operands and malformed tokenization before writing an executable.

### Complete instruction reference

Every instruction is listed below, with its decimal base opcode. The mnemonic is the text entered into the editor; the base number is used by the binary encoder.

#### Control and branches

| Base | Instruction | Behaviour |
| ---: | --- | --- |
| 0 | `GG` | Terminate successfully with status 0 |
| 1 | `NN` | Terminate unsuccessfully with status -6 |
| 2 | `EZ` | No operation |
| 3 | `IF r t` | Branch if r is nonzero |
| 4 | `ZQ r t` | Branch if r equals zero |
| 5 | `EQ t` | Branch if the last result equals zero |
| 6 | `BQ t` | Branch if the last result is bigger than or equal to zero |
| 7 | `SQ t` | Branch if the last result is smaller than or equal to zero |
| 8 | `BT t` | Branch if the last result is bigger than zero |
| 9 | `ST t` | Branch if the last result is smaller than zero |
| 10 | `NE t` | Branch if the last result is not equal to zero |
| 11 | `JU t` | Unconditional jump |

Q denotes equality, not query. `ZQ` tests the selected register; `EQ`, `BQ`, `SQ`, `BT`, `ST` and `NE` test the signed last-result latch. `IF` and `ZQ` test the register's raw zero/nonzero value. A branch does not itself modify a register or the latch. Ordinary fall-through beyond the final instruction also terminates successfully.

#### Arithmetic and logic

| Base | Instruction | Behaviour |
| ---: | --- | --- |
| 12 | `AD r v` | Add: r = r + v |
| 13 | `SB r v` | Subtract: r = r - v |
| 14 | `ML r v` | Multiply: r = r × v |
| 15 | `DV r v` | Signed division, truncating toward zero |
| 16 | `MO r v` | Signed remainder |
| 17 | `AN r v` | Bitwise AND: r = r & v |
| 18 | `OR r v` | Bitwise OR: r = r OR v |
| 19 | `XR r v` | Bitwise XOR: r = r XOR v |
| 20 | `NO r v` | Bitwise complement of v, stored in r |
| 21 | `PP r` | Increment r by one |
| 22 | `DD r` | Decrement r by one |
| 23 | `ZZ r` | Set r to zero |
| 24 | `CC r v` | Copy v to r |

All destinations in this group must be writable registers. `NO` complements its second operand, not necessarily the existing value of its destination. Division by zero and modulo by zero terminate with distinct codes, -4 and -5. Signed remainder follows truncation toward zero, so `-5 MO 2` as an arithmetic expression has remainder -1.

#### Terminal I/O

| Base | Instruction | Behaviour |
| ---: | --- | --- |
| 25 | `II r` | Request one terminal byte, store it in r |
| 26 | `OO v` | Output the low eight bits of v |
| 29 | `RX r` | Request one terminal byte, same behaviour as II |
| 30 | `TX v` | Output the low eight bits of v, same behaviour as OO |

The input instructions require writable destination registers and update the last-result latch. Output does not change the latch. The terminal layer identifies the process and safely represents its bytes; these instructions do not expose a separate raw UART channel. See [Process input and output](#process-input-and-output).

#### Hardware I/O

| Base | Instruction | Behaviour |
| ---: | --- | --- |
| 27 | `HI v` | Configure digital pin v as output and set it HIGH |
| 28 | `LO v` | Configure digital pin v as output and set it LOW |
| 31 | `DI r v` | Configure digital pin v as input; store its digital level in r |
| 32 | `AI r v` | Read analog channel/pin v into r |
| 33 | `PW r v` | PWM on the pin number held in r, with duty v |

`DI` and `AI` write their first register and update the result latch. `PW` reads the first register as a pin number; it does not replace that register with a result. `HI`, `LO` and `PW` do not update the latch. Invalid pin numbers and PWM duty values fault before the Arduino hardware call.

### Relative and absolute branches

Every one of the nine branch instructions accepts both relative and absolute destinations. The default is relative to the branch instruction's own program counter, not to the following instruction.

| Target | Interpretation |
| --- | --- |
| `3` | Current PC + 3 |
| `-1` | Current PC - 1 |
| `0` | Current PC; repeat the branch if taken |
| `F` | Current PC + signed value of F |
| `[3]` | Executable instruction index 3 |
| `[F]` | Absolute executable instruction index held in F |

Absolute numeric targets use unsigned decimal notation from `[0]` to `[254]`; they must still resolve to an instruction that exists in the actual executable. Absolute register operands also must resolve to an existing nonnegative index. Brackets are only allowed for branch targets. Ordinary relative immediates follow the -127 to +127 range.

For example, the following loop subtracts one from F until it is zero:

```text
CC F 3
DD F
IF F -1
GG
```

At PC 2, the relative target -1 returns to PC 1. The absolute equivalent is:

```text
CC F 3
DD F
IF F [1]
GG
```

A taken branch outside `0` through `instructionCount - 1` terminates the process with -3. Branching to exactly `instructionCount` is invalid, although ordinary fall-through to that index is successful. An untaken conditional branch does not check the destination against the file length; its encoded operand form must still be valid.

> [!IMPORTANT]
> Editor line numbers count physical lines; branch addresses count emitted instructions. A blank line or comment does not emit an instruction. If using the editor's visible indices as branch destinations, keep that distinction in mind.

### Example — Count down

Enter the following source, assemble it and run it using `zn` or `go`:

```text
CC F 3
CC S '0'
AD S F
OO S
OO 10
DD F
IF F -5
GG
```

The loop returns from instruction 6 to instruction 1, recreates the ASCII digit base, prints the current digit and a line feed, and decrements F. In Zen mode, a first process produces:

```text
~$ zn b
#1
#1 -> 3
#1 -> 2
#1 -> 1
1 => 0
```

With `go`, output may be split across scheduling passes. Both modes execute the same instructions and produce the same register results.

### Example — GPIO

To turn on the Uno's onboard LED, assemble and execute:

```text
HI 13
GG
```

To turn it off, execute `LO 13` followed by `GG`.

For PWM with duty 200 on pin 9:

```text
CC F 9
CC S 127
AD S 73
PW F S
GG
```

| Operation | Supported Uno pins or values |
| --- | --- |
| Digital input/output | D2–D19, including A0–A5 as D14–D19 |
| Analog input | Channel 0–5, or digital alias 14–19 |
| PWM output | D3, D5, D6, D9, D10, D11 |
| PWM duty | 0–255 |
| Digital level | 0 or 1 |
| ADC reading | Normally 0–1023 |

D0 and D1 are reserved for the hardware UART and are rejected by digital GPIO instructions. Analog channel zero refers to A0, not UART pin D0. Digital and analog reads configure input mode without an internal pull-up; a floating input may be unstable. `AI F 0` reads A0 into F. `OO F` then prints the low eight bits as a byte, not the decimal representation of an ADC reading.

> [!CAUTION]
> GPIO state is physical state shared by all processes. A process exit, soft-off or software restart does not reset output pins. Use appropriate resistors, external drivers and loads within the microcontroller's electrical limits. Ostrica validates pin numbers and duty ranges; it cannot detect incorrect wiring or excessive current.

### Assembly diagnostics

When assembly fails, Ostrica prints the relevant status and the original physical source line. The 24-carets marker identifies the complete line, not a particular character column.

```text
@opr
#03 | ZQ A 1
^^^^^^^^^^^^^^^^^^^^^^^^
```

Here A is not a VM register. The displayed source is read from the original file, so it remains accurate even though the assembler emits bytes into the shared workspace. Invalid diagnostic control bytes appear as `?` rather than being sent to the terminal. Empty or comment-only source returns `@src` at line zero. An assembly rejection leaves the source and an existing destination intact.

| Status | Assembly condition |
| --- | --- |
| `@asm` | Malformed tokenization or too many tokens |
| `@opc` | Unknown mnemonic |
| `@ocn` | Incorrect operand count |
| `@opr` | Invalid register, value or addressing form |
| `@src` | No executable instructions |
| `@buf` | Source line, source or output exceeds capacity |
| `@chr` | Invalid source byte |

### Binary representation

Each instruction occupies three bytes: `[encoded opcode, operand 1, operand 2]`. A two-operand instruction uses the first register's index in byte 1 and the second register index or immediate in byte 2. A single-operand instruction uses byte 1. Unused operand positions must be zero. There is no binary header or debug source map.

| Operand form | Encoded opcode |
| --- | --- |
| Register / no immediate / relative register branch | Base opcode |
| Ordinary immediate, including relative immediate branch | Base + 100 |
| Absolute register branch | Base + 150 |
| Absolute numeric branch | Base + 200 |

An ordinary immediate is stored as its signed value plus 127. Absolute numeric destinations are stored directly without bias. Base opcodes range from 0 to 33; only branch instructions accept absolute forms. The decoder rejects unsupported addressing forms, invalid register indices, nonzero unused operand bytes and reserved immediate byte `FF`.

| Assembly | Encoded bytes (decimal) | Encoded bytes (hex) |
| --- | --- | --- |
| `GG` | 0 0 0 | `00 00 00` |
| `CC F 3` | 124 0 130 | `7C 00 82` |
| `JU 3` | 111 130 0 | `6F 82 00` |
| `JU -1` | 111 126 0 | `6F 7E 00` |
| `JU [3]` | 211 3 0 | `D3 03 00` |
| `JU [F]` | 161 0 0 | `A1 00 00` |
| `ZQ F [3]` | 204 0 3 | `CC 00 03` |
| `II F` | 25 0 0 | `19 00 00` |
| `OO 'n'` | 126 237 0 | `7E ED 00` |

The maximum theoretical executable length is 756 bytes, or 252 instructions, provided enough contiguous EEPROM is available. The source and destination both require storage unless assembling in place. `FF` is excluded from stored payload; zero bytes are valid. A VM register or terminal input can still contain the value 255.

## Processes and execution

Ostrica maintains eight process slots. Each process has its own PID, registers, last-result latch, instruction counter, completed-instruction count, binary reference, pending signal and exit status. Processes execute directly from their file's EEPROM extent rather than copying the binary to SRAM.

PIDs range from 1 to 65535. Allocation wraps without colliding with an allocated or retained PID. Dead slots can be reused; `ps` and `pi` can inspect a dead process until reuse, but there is no separate wait/reap command or persistent process table.

### Cooperative scheduling

| Execution mode | Start | Subsequent behaviour |
| --- | --- | --- |
| Ordinary | `go f` | Execute the new process immediately for up to 16 instructions, then return to the shell |
| Zen | `zn f` | Execute the new process exclusively, without a quantum limit, until termination |

After an ordinary submitted shell line, the scheduler applies pending signals and selects the next runnable slot in round-robin order. It executes at most 16 instructions. Empty shell lines also advance scheduling; unknown commands or rejected command arguments are still submitted shell lines. An invalid or overflowing serial input line does not advance it. The scheduler does not run in safe mode, soft-off mode, while waiting for a shell line or while the editor is open. A successful `go` or `zn` supplies its own execution pass, so no additional process is run after that command. A failed launch leaves the ordinary scheduling rule in effect.

This is an instruction-count quantum, not a wall-clock duration. EEPROM reads, serial transmission and a requested input can take different amounts of real time. A process waiting at its input prompt owns the terminal until a byte is submitted or the request is cancelled; the kernel does not execute another process during that wait. There is no hardware preemption, background worker, separate task stack or asynchronous process I/O.

For example, `JU 0` repeats its own instruction. A program containing only that instruction can safely be tested with `go`: each shell scheduling pass advances it by at most 16 instructions, and `kl PID` can terminate it when the shell is active. The same program launched with `zn` can prevent the shell from returning until hardware reset.

### Process input and output

The shell, editor and VM share one physical UART. Ostrica gives the currently active context ownership of that terminal rather than letting a running program opportunistically consume shell characters.

When `II` or `RX` executes, the process prints `#PID <- ` and waits for one submitted byte. A normal process may request input within its quantum; the input instruction completes and counts toward the quantum only when the byte has been accepted.

| Input at `#1 <- ` | Result |
| --- | --- |
| `y` then Enter | ASCII byte 121 |
| `0` then Enter | ASCII byte 48, not numeric zero |
| Enter on an empty line | Numeric byte 0 |
| `\x00` | Numeric byte 0 |
| `\xFF` | Numeric byte 255 |
| `\x0A` | Numeric byte 10 (LF) |
| `^c` then Enter, or raw Ctrl+C | Kill the waiting process with status -9 |
| `^x` then Enter, or raw Ctrl+X at a clean prompt | Cancel process with status -13 |
| `10` then Enter | `@arg` — two characters, not one byte |

A single printable ASCII character or tab is accepted directly. The four-character hexadecimal escape uses lowercase `x` and two hexadecimal digits (either case). It allows every byte, including control bytes and 255, without requiring the terminal to send them raw. The line reader supports backspace, LF, CR and CRLF. Invalid byte sequences produce `@chr`, excess input length `@buf`, and other malformed values `@arg`; the same process input prompt reappears. Killing or cancelling a waiting process does not complete the pending instruction or increment its tick count. Raw Ctrl+C acts immediately, even during a partially entered or invalid line; typed `^c` acts when the line is submitted. The hex escape `\x03` still delivers an ordinary byte with value 3. Neither control interrupts a computation that never reaches an input prompt.

When `OO` or `TX` executes, the process sends the low byte of its operand to the terminal renderer. A contiguous output line begins with `#PID -> `. Printable ASCII is displayed directly except the backslash byte, which is escaped as `\x5C`. LF completes the line. Other bytes, including CR, NUL, DEL, high bytes and terminal escape characters, appear as `\xHH` with uppercase hexadecimal digits. This makes the byte representation unambiguous and prevents a VM instruction from emitting an invisible terminal control sequence.

```text
#1 -> hello
#1 <- \x1B
#1 -> \x1B
1 => 0
```

A partial output line is closed before an input prompt, a termination receipt, a kernel panic or the end of a scheduling slice. Consequently, program output cannot run into the next shell prompt. A process may produce a new PID-prefixed line at the next quantum even if its own program did not emit LF. Output from different processes is never intentionally concatenated onto one line.

> [!TIP]
> Read the prompt before sending data. At `~$`, enter a command. At `#1 <-`, enter a byte for process 1. Do not paste a series of shell commands through a process input prompt: the active context consumes the next submitted line. At a waiting input prompt, use `^c` to kill it or `^x` to cancel the input and terminate the process.

### Example — Echo one byte

```text
II F
OO F
GG
```

After assembling this source to `b`, a fresh process might run as follows:

```text
~$ go b
#1
#1 <- \xFF
#1 -> \xFF
1 => 0
~$ pi 1
#1 3/3 3 0
```

The input parser converts the four typed characters into a single byte. F holds 255; `OO` outputs that byte in its safe terminal representation. The three instructions complete in the first quantum. Numeric zero is not confused with an unavailable UART byte because the input operation waits for a submission.

### Signals and executable protection

Signals are delivered at scheduling boundaries, not as hardware interrupts. The process stores one pending signal. KILL cannot be replaced; TERM can only be superseded by KILL; otherwise a newly queued supported signal replaces the pending one. STOP and CONT on a process already in the corresponding state are harmless. Signals cannot be delivered by entering shell commands while a process owns an input prompt or a nonterminating Zen execution.

Runnable and stopped processes retain references to their executable file. Removing, replacing, moving or renaming an affected executable or its containing directory returns `@fbu`. A copy to an unused destination is allowed. Once the final referencing process dies, the original file can be changed. `on` and `ns` clear the process table before remounting or formatting storage.

### Termination and VM exit codes

Every actual process termination prints `PID => status`. The same signed value is retained in the process record and shown by `pi`. Ordinary successful exit and fall-through return zero; failures return negative Ostrica VM codes.

| Status | Meaning |
| ---: | --- |
| 0 | `GG` or successful fall-through |
| -1 | Instruction fetch or executable extent failure |
| -2 | Invalid opcode or addressing form |
| -3 | Taken branch outside executable instruction range |
| -4 | Division by zero |
| -5 | Modulo by zero |
| -6 | Explicit failure (`NN`) |
| -7 | Reserved immediate byte `FF` |
| -8 | Invalid digital, analog or PWM pin |
| -9 | KILL signal or `^c` / Ctrl+C at a process input prompt |
| -10 | Invalid register or attempt to write O |
| -11 | PWM duty outside 0–255 |
| -12 | Malformed encoding, such as a nonzero unused operand |
| -13 | Input cancelled by `^x` or Ctrl+X |
| -15 | TERM signal |

These are signed VM statuses, not POSIX errno or host shell exit codes. A VM fault ends only the offending process. The program counter remains at the failed instruction when it failed before completion; `GG` and `NN` are completed instructions and advance the counter and ticks. Invalid instructions are decoded before hardware actions occur for that instruction. There is no whole-program static verifier: run binaries assembled from source you understand.

For instance, this program terminates with -4:

```text
CC F 5
DV F 0
GG
```

```text
~$ go b
#1
1 => -4
~$ pi 1
#1 1/3 1 -4
```

The `CC` completed, but the division failed before its tick was counted. Substituting `MO` for `DV` produces -5 instead. A bad taken branch produces -3, and an attempt to use `HI 0` produces -8 without changing the UART pin.

## Storage and recovery

The Uno's internal EEPROM is divided into four-byte pages. Ostrica uses a compact persistent representation rather than maintaining a large in-memory directory or allocation table. The first two pages store metadata, the next 253 pages store file records, and the final page is reserved.

### Geometry

| EEPROM byte address | Purpose |
| --- | --- |
| `0000` | Signature byte `04` |
| `0001` | Signature byte `03` |
| `0002` | Wear reservation in units of 500 writes, 0–200 |
| `0003`–`0007` | Five packed empty-directory entries, padded with `FF` |
| `0008`–`03FB` | 253 usable pages, four bytes each |
| `03FC`–`03FF` | Reserved final page, all `FF` |

A file occupies contiguous pages. Its first page contains the directory character, file name and up to two payload bytes. Each subsequent page contains `FF` followed by up to three payload bytes. Unused payload positions in the final page are padded with `FF`. A completely free page is four `FF` bytes. A continuation page has `FF` in its first position and a non-`FF` byte in its second position. A record ends at the next header, erased page or end of the data area.

```text
[directory] [name] [data0] [data1]
[FF]        [data2] [data3] [data4]
[FF]        [data5] [FF]    [FF]
```

A file `~/a` containing the five ASCII bytes `hello` occupies two pages:

```text
7E 61 68 65 | FF 6C 6C 6F
```

An empty `~/a` occupies `7E 61 FF FF`. A file containing a single byte `A` occupies `7E 61 41 FF`. When the file is removed, its complete extent becomes erased pages (`FF FF FF FF`). There are no tombstones. Payload byte `00` is allowed; `FF` is reserved for padding and erased storage. The representation has no NUL terminator, length field or separate type tag; the mount derives length from the record boundaries and padding.

For payload length L, a file uses one page if L is at most two bytes; otherwise it uses `1 + ceil((L - 2) / 3)` pages. A file can theoretically occupy all 253 data pages, giving a maximum payload of `2 + 252 × 3 = 758` bytes. Empty files still consume one page.

### A real EEPROM, four bytes at a time

This layout comes from a captured Uno session. The byte addresses and payload excerpts below are from that capture; the `df` display is rendered with the aligned 1.1.0 columns.

```text
Page   0–1     2–15       16–23     24–31      32–254       255
       +------+----------+---------+----------+------------+------+
       | meta | A/a      | ~/b     | A/b      | free       | FF   |
       +------+----------+---------+----------+------------+------+
Bytes  0000    0008       0040      0060       0080         03FC
```

```text
A$ df
........................
fil   | 3
dir   | 2
use   | 30
max   | 223
fre   | 223
(A/a) | 2
(~/b) | 16
(A/b) | 24
........................
```

The 14-page source file and the two eight-page executables occupy 30 data pages. The EEPROM header starts with `04 03 02 FF`: the signature is `04 03`, the wear reservation is two units of 500, and the empty-directory entries are all erased. Here are selected rows from `ds`:

```text
0000: 04 03 02 FF | FF FF FF FF | 41 61 5A 5A | FF 20 46 0A
0040: 7E 62 17 00 | FF 00 17 01 | FF 00 7E ED | FF 00 19 01
0050: FF 00 CC 01 | FF 02 7E F8 | FF 00 00 00 | FF 00 FF FF
0060: 41 62 17 00 | FF 00 17 01 | FF 00 7E ED | FF 00 19 01
```

`41 61` spells `A/a`; `7E 62` spells `~/b`; `41 62` spells `A/b`. Those are the two header bytes, not part of the file payload. The `FF` continuation markers make room for three data bytes per following page.

Now create `C/c` with `ed C/c "Lorem ipsum dolor sit amet. Lorem ipsum dolor sit amet."` after `mk C` and `tc C/c`. The new record begins at page 32 (`0080`). Here is the relevant part of the captured dump before removal:

```text
0080: 43 63 4C 6F | FF 72 65 6D | FF 20 69 70 | FF 73 75 6D
0090: FF 20 64 6F | FF 6C 6F 72 | FF 20 73 69 | FF 74 20 61
00A0: FF 6D 65 74 | FF 2E 20 4C | FF 6F 72 65 | FF 6D 20 69
00B0: FF 70 73 75 | FF 6D 20 64 | FF 6F 6C 6F | FF 72 20 73
00C0: FF 69 74 20 | FF 61 6D 65 | FF 74 2E FF | FF FF FF FF
```

After `rm C/c` returns `-c`, the same rows read:

```text
0080: FF FF FF FF | FF FF FF FF | FF FF FF FF | FF FF FF FF
0090: FF FF FF FF | FF FF FF FF | FF FF FF FF | FF FF FF FF
00A0: FF FF FF FF | FF FF FF FF | FF FF FF FF | FF FF FF FF
00B0: FF FF FF FF | FF FF FF FF | FF FF FF FF | FF FF FF FF
00C0: FF FF FF FF | FF FF FF FF | FF FF FF FF | FF FF FF FF
```

All 19 pages of the note are available again. The records before `0080` have not moved. These are excerpts, not a replacement for a complete 64-row dump.

### Allocation and mutation

Ostrica scans for the first sufficiently long contiguous erased region. When replacing a file, it shrinks or grows the existing extent if possible; otherwise it writes to a separate suitable extent and then erases the original. A file's unused trailing pages are erased. File moves can update the header without copying the payload. Every changed-byte write compares the EEPROM's current byte first, including during erasure.

Free capacity and contiguous capacity are different. `df` shows both `fre` and `max`; a file may fail to allocate even if total available pages appear sufficient. `@sfu` denotes insufficient capacity and `@frg` denotes fragmentation. There is no automatic compactor or defragmentation command.

The mount checks signature, wear metadata, the empty-directory stack, reserved page, valid record boundaries, padding and duplicate file names. It uses bounded scans and an 88-byte duplicate-name bitmap rather than a permanent SRAM page table. A failed structural check enters safe mode.

> [!WARNING]
> EEPROM mutations are not transactional. A power loss during a write, erase, rename or relocation can leave a partial, missing, duplicated or apparently valid but damaged record. Formatting invalidates the first signature byte and commits it last, but that is not a journal or rollback mechanism. The filesystem has no file content checksums, automatic repair or guarantee of recovering interrupted writes. Keep important source and data outside the board as well.

### Wear accounting

The EEPROM driver tracks changed-byte writes, not reads. Before a tracked write would exceed the reserved bucket, it persists the next 500-write reservation. On restart, the persisted upper bound is loaded. This conservative policy can overestimate the remaining work from an interrupted or partially used bucket by up to 499 writes per such bucket. `wc` rounds the displayed count down to hundreds.

| Policy | Value |
| --- | ---: |
| Reservation interval | 500 changed-byte writes |
| Wear warning (`@ewr`) | 80,000 tracked writes |
| Wear panic (`@ege`) | 100,000 tracked writes |

The reservation cell's own writes and formatting writes are excluded from the logical count. A successful `ns` resets logical accounting but not physical EEPROM wear. The count is an aggregate software policy, not a measurement of endurance of each cell. Rewriting `FF` is still an EEPROM write; the comparison avoids unnecessary identical writes but does not guarantee power-loss safety or extend the specified physical lifetime.

### Safe mode

A fully erased EEPROM initializes automatically. Any other image that does not mount remains available for read-only inspection through safe mode. Safe mode uses the `#` prompt without a working directory and provides seven commands:

```text
# hl
........................
#01 | hl
#02 | vr
#03 | df
#04 | ds
#05 | ns
#06 | on
#07 | of
........................
```

The `df` display in this mode shows the device size and the actual two signature bytes, rather than trying to interpret unmounted file records:

```text
# df
........................
eep   | 1024
sig   | 00 00
........................
```

The signature above is an example of an unrecognized image. A valid signature alone does not guarantee that the rest of the filesystem is structurally valid.

1. Run `vr` to identify the installed runtime.
2. Run `df` and `ds` to inspect the raw EEPROM image.
3. Capture the full `ds` output externally if data may be needed.
4. Use `ns` only when intentionally creating a new empty filesystem.
5. Use `on` to retry mounting without requesting a format, or `of` to suspend the terminal.

There is no automatic recovery of damaged files or import of a raw dump. A known command outside the recovery set produces `@saf`. The `ns` command remains intentionally destructive even in safe mode.

### Kernel panic

A kernel panic is different from a failed filesystem mount or VM fault. A fatal counter or wear limit prints its status and a boundary of exactly 24 exclamation marks, flushes serial and halts:

```text
@ege
!!!!!!!!!!!!!!!!!!!!!!!!
```

Reset or power-cycle the MCU to restart. The clock and tick guards halt near `0xFFFFF000` rather than allowing counter overflow. The hardware `millis()` counter reaches that region after about 49.7 days from MCU reset; `on` does not reset the physical clock. A persisted wear reservation at the panic threshold can cause the same panic on restart. A halted kernel does not accept `ns` or other commands; an exhausted image may require an external recovery/backup procedure. These guards are deliberate bounded-resource behaviour, not a guarantee of indefinite uptime.

## Messages and notation

Ostrica uses short status codes rather than paragraphs of terminal diagnostics. All status codes begin with `@` and have three lowercase letters. Successful operations that do not require a receipt print no generic status.

### Status reference

| Code | Meaning |
| --- | --- |
| `@rdy` | Ready after successful restart or format |
| `@off` | Soft-off entered |
| `@onr` | Only `on` is accepted in soft-off mode |
| `@emp` | Empty list, editor view or requested history boundary |
| `@unk` | Unknown shell command or help target |
| `@mis` | Missing required argument |
| `@ext` | Extra argument |
| `@arg` | Invalid argument, PID, quote or process input value |
| `@saf` | Command unavailable in safe mode |
| `@buf` | Input, editor, source or output buffer limit reached |
| `@chr` | Invalid serial, source or reserved payload byte |
| `@txt` | Existing file contains nontext bytes and cannot be opened in the interactive editor |
| `@ivp` | Invalid or unsupported path |
| `@dnf` | Directory not found |
| `@dex` | Directory already exists |
| `@dne` | Directory is not empty |
| `@dpr` | Root or home directory is protected |
| `@fnf` | File not found |
| `@fex` | Destination file already exists |
| `@fbu` | File busy: a runnable or stopped process references the affected executable |
| `@sam` | Source and destination are identical |
| `@gfu` | Empty-directory metadata is full |
| `@sfu` | Insufficient available data pages |
| `@frg` | Insufficient suitable contiguous allocation |
| `@eio` | Storage I/O or structural mutation failure |
| `@asm` | Malformed assembly tokenization |
| `@opc` | Unknown assembly opcode |
| `@ocn` | Incorrect assembly operand count |
| `@opr` | Invalid assembly register, value or addressing form |
| `@src` | No executable source instructions |
| `@biv` | Invalid binary launch: empty, text, invalid length or extent |
| `@ptf` | Process table full: eight runnable or stopped slots occupied |
| `@pfn` | Process not found |
| `@pde` | Process already dead |
| `@sig` | Unsupported or malformed signal |
| `@ewr` | EEPROM wear warning |
| `@ege` | EEPROM wear accounting exhausted; kernel panic |
| `@tke` | Tick counter nearing exhaustion; kernel panic |
| `@mse` | Millisecond clock nearing exhaustion or moving backwards; kernel panic |

The numeric codes printed by process termination are separate from these shell/status messages; see [Termination and VM exit codes](#termination-and-vm-exit-codes).

### Symbol reference

| Symbol | Context |
| --- | --- |
| `+a`, `+A` | Successful creation, file save, assembly or directory creation |
| `-a`, `-A` | Successful file or directory removal |
| `>a`, `>A` | Successful move or rename to the displayed name |
| `=a` | Successful file copy |
| `-` | Editor undo or clear acknowledgement |
| `$` | Normal shell prompt suffix |
| `#` | Recovery prompt, numbered listing or PID prefix |
| `\|` | Column separator, editor/listing boundary or dump grouping |
| `~` | Home directory or approximate-count prefix |
| `/` | Root/path separator or PC/instruction-count separator |
| `@` | Symbolic status prefix |
| `(A/a)` | File path in a storage report |
| `[]` | Editor control display or absolute assembly target |
| `^` | Control-key notation or diagnostic marker |
| `........................` | Ordinary diagnostic block boundary, 24 dots |
| `"""` | Start or end of a `ct` or `le` display |
| `*7` | Program counter at instruction index 7 in `ps` |
| `!!!!!!!!!!!!!!!!!!!!!!!!` | Fatal panic terminator, 24 exclamation marks |
| `^^^^^^^^^^^^^^^^^^^^^^^^` | Assembly error line marker, 24 carets |
| `#1 <-` | Process 1 input request |
| `#1 ->` | Process 1 output line |
| `1 => -4` | Process 1 termination receipt with signed status -4 |
| `R`, `T`, `D` | Runnable, stopped, dead process state |
| `?` | Substitution for invalid control bytes in assembly diagnostics |
| `:` | Hexadecimal dump address separator |
| `\xHH` | Hexadecimal terminal byte representation, H is a hex digit |
| `;`, `#`, `\|` | Assembly comment markers in their supported positions |
| `'A'` | Single-byte assembly character literal |

## Implementation

Ostrica keeps the runtime in one ordinary C++11 translation unit and a small Arduino entry-point sketch. The separation avoids Arduino's automatic prototype generation interfering with the runtime's internal types and namespaces. The implementation uses bounded buffers and fixed-size process records; it does not allocate memory dynamically.

### Organisation

| Namespace or component | Responsibility |
| --- | --- |
| `ostrica::config` | Compile-time limits, EEPROM geometry, time quantum, encoding and hardware constants |
| `ostrica::strings` | Flash-resident runtime strings, terminal delimiters, command names, mnemonics and status vocabulary |
| `ostrica::driver` | EEPROM access, changed-byte writes, wear reservations, time and checked hardware primitives |
| `ostrica::io` | Bounded line input, flash-aware printing, numbers, hexadecimal output, status and receipt emission |
| `ostrica::utility` | Byte classification, parsing, fixed-width arithmetic conversions and directory helpers |
| `ostrica::storage` | Page records, mount validation, allocation, file and directory operations |
| `ostrica::assembler` | Shared operand specifications, parsing, in-place assembly and strict instruction decoder |
| `ostrica::kernel` | Process records, scheduling, signals, VM execution and PID-aware terminal I/O |
| `ostrica::system` | Shell modes, command dispatch, editor, storage displays, panic and boot |
| `ostrica::initialize()`, `ostrica::run()` | Public Arduino integration entry points |

Types and enumerations use PascalCase; functions and data use camelCase; namespaces are lowercase; named compile-time constants use the `k` prefix. Fixed-width aliases are used where the embedded machine representation matters. Runtime text and names reside in the `strings` namespace and use AVR program memory. Single-character syntax remains a character value rather than a heap-backed string. The implementation uses shared command and instruction metadata, checked operand forms, bounded input modes and typed dispatch results to keep parsing, help and execution consistent.

The line editor, copy operations and assembler share a 758-byte workspace rather than allocating separate maximum-sized buffers. The assembler emits into that workspace in place. The VM fetches three bytes directly from EEPROM for each instruction; its register array holds seven writable 16-bit words. Its terminal input parser uses a five-byte local buffer, including the terminator, and its output renderer retains only the active output PID, not a separate output buffer per process.

### Limits at a glance

| Resource | Limit |
| --- | ---: |
| EEPROM | 1,024 bytes |
| Page size | 4 bytes |
| Usable pages | 253 |
| Maximum file / shared workspace | 758 bytes |
| Maximum binary | 756 bytes / 252 instructions |
| Shell / editor / source-line input | 95 bytes plus NUL |
| Assembler token | 15 bytes plus NUL |
| Process input | 4 bytes plus NUL before decoding |
| Text preview | 3 LF lines or 64 bytes |
| Binary preview | 3 rows / 48 bytes |
| File hex dump row | 16 bytes |
| Empty-directory metadata | 5 entries |
| Process slots | 8 |
| Ordinary quantum | 16 completed instructions maximum |
| Zen quantum | No instruction-count limit |
| Writable registers | 7 × 16 bits |
| Constant register | O, zero |
| Ordinary immediate | -127 to +127 |
| Absolute numeric target syntax | 0–254; must resolve to an actual instruction |
| PID range | 1–65535 |
| Serial baud rate | 115200 |
| Hardware startup delay | 1500 ms |
| Wear reservation | 500 changed-byte writes |
| Wear warning / panic | 80,000 / 100,000 |

## Memory footprint

The Uno has three different kinds of memory. Flash holds the firmware; SRAM holds the working state; EEPROM keeps your files when the power goes away.

| Resource | Capacity | Reported usage |
| --- | ---: | --- |
| Sketch flash | 32,256 bytes | **67%** |
| SRAM (global variables) | 2,048 bytes | **63%** |
| EEPROM | 1,024 bytes | 8 bytes metadata, 1,012 bytes file pages, 4 bytes reserved |

```text
Flash  [####################----------] 67%
SRAM   [###################-----------] 63% global variables
EEPROM [metadata |    file pages    | reserved]
```

> [!NOTE]
> The flash and global-variable percentages are the maintainer's reported Arduino build figures, not a fresh measurement of this release. The exact linked sizes depend on the Arduino core, compiler and build options. The remaining SRAM is shared by the stack and temporary local variables; it is not all available for files or processes. Check the Arduino IDE's memory report when compiling.

The runtime shares one 758-byte SRAM workspace among the editor, assembler and file operations. Eight fixed process slots hold registers and state, while instructions are fetched directly from EEPROM. Constant terminal strings are kept in program memory. No heap-backed file buffers or per-process copies of executable files are needed.

## Good to know

- Start with `go` when exploring a program. `zn` can keep the shell occupied indefinitely if the program never exits or asks for input.
- `^c` kills a process waiting for a terminal byte. It does not reset GPIO outputs or interrupt another process that is not waiting for input.
- Keep a copy of important files outside the board. EEPROM writes are not transactional, and `ns` is destructive.
- A preview is just that: `le` stops at its limit; `ct` shows the full file.
- Keep the Arduino core and hardware in mind. Ostrica is not a native-code or POSIX OS, a preemptive scheduler, or a certified real-time or electrical safety platform.

## Design philosophy

Ostrica is built around a simple idea: **working directly with a small computer should not require a large software environment.**

The terminal should be straightforward to read, the instruction set easy to understand, and the storage and execution models visible enough for developers to reason about them. The firmware should make deliberate use of the memory and hardware already available on the Uno, without hiding its constraints.

The intention is not to hide the microcontroller from the developer. It is to give the developer a small, self-contained way to work with it.
