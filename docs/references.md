# Technical references

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

[The board](#the-board) · [Disk format](#disk-format) · [Pictures on GitHub](#how-the-pictures-appear-on-github) · [Review checklist](#working-in-a-small-space) · [Limits](#limits-at-a-glance)

## The board

The [Arduino Uno R3](https://docs.arduino.cc/hardware/uno-rev3/) uses a 16 MHz ATmega328P with 5 V logic. The [official pinout](https://docs.arduino.cc/static/c57a658e0f7afad334f6f73e82dfd83d/A000066-full-pinout.pdf) shows the physical headers. [Ostrica’s pin guide](pins.md) puts the program numbers beside the board labels.

The Arduino core starts the chip and handles interrupts. The sketch runs the shell and a virtual machine for your programs. The editor, assembler and file copy operations share a 758-byte work area. Executables stay in storage. Constant strings and the command and instruction tables live in program memory.

## Disk format

For a tour with examples, start with [a file on disk](disk.md) or [a locked session](memory.md). These are the parameters for reading the format in another tool.

The disk holds 64 independent 16-byte data units. [XTS-AES](https://csrc.nist.gov/pubs/sp/800/38/e/final) uses two AES-128 keys. The first handles data and the second turns the little-endian unit number into a different tweak for every position. Each unit is exactly one block. Knowing the usual first two digits gives no direct way to read off the key.

For an interoperable implementation, use [PBKDF2](https://www.rfc-editor.org/rfc/rfc8018#section-5.2) with [AES-CMAC-PRF-128](https://www.rfc-editor.org/rfc/rfc4615), 1,024 iterations and 32 output bytes. The password is the eight ASCII bytes, case intact. The derivation salt is the ten ASCII bytes `Ostrica2.0` followed by the two numeric digit bytes. Split the result in order into the data key and the tweak key. These are fixed disk-format parameters. Changing one requires converting existing volumes first.

[AES](https://csrc.nist.gov/pubs/fips/197/final) and [CMAC](https://www.rfc-editor.org/rfc/rfc4493) are implemented in the sketch. The two round-key schedules are computed as needed. [Follow the source](inside.md) from `memory.cpp` down to `driver.cpp`.

### What the checks can tell you

A password form of `ds` checks the first two decrypted bytes. That lets it show a damaged disk, and also means random bytes have a 1 in 65,536 chance of matching a particular pair. Before `jb` writes or `ul` starts a new session, Ostrica also checks the four reserved bytes at the end. Opening the filesystem checks the page structure. If that last part fails after `jb` converted the disk, the disk can already be plain.

The format is deterministic. The same bytes at the same position with the same key give the same result. Comparing two copies can reveal where something changed. These checks give no authentication or protection against tampering or rollback. The short password, 99 possible salts and modest iteration count leave room for offline guessing. Use another place for high-value secrets.

## How the pictures appear on GitHub

Commit `README.md`, `docs/` and `images/` together. GitHub starts at the file containing the link. Put a picture in the root README like this.

```markdown
![Numbers to use for Uno pins](images/pins.png)
```

From a guide in `docs/`, go up one level first.

```markdown
![Numbers to use for Uno pins](../images/pins.png)
```

The words between brackets are the alternative text. Each diagram is a **1,600 × 840 PNG**. Keep the capitalization of the filenames. To replace a diagram, commit a new image at the same path. [GitHub’s image guide](https://docs.github.com/en/get-started/writing-on-github/getting-started-with-writing-and-formatting-on-github/basic-writing-and-formatting-syntax#images) covers paths and display.

## Working in a small space

We use [Gerard Holzmann’s Power of Ten](https://www.synaptics.org/documents/nasa/10rules.pdf) as review guidance for the parts of Ostrica we control. Here’s what to keep an eye on when changing them.

| Rule | In this sketch |
| ---: | --- |
| 1 | Keep control flow direct. Functions return to their callers. File walks are iterative. |
| 2 | Bound scans by the disk, input buffer, slot table or counter. The terminal, program input and editor deliberately wait for user events. |
| 3 | Use fixed storage. The sketch allocates no heap objects. |
| 4 | Keep functions within a page. Fetch, operand handling, execution and pin operations have separate jobs. |
| 5 | Check geometry at compile time and reject invalid states at runtime. There’s no enforced average of two assertions per function. |
| 6 | Keep temporary data local. Hide persistent module details in internal namespaces. |
| 7 | Validate arguments and handle failures. Terminal output is best effort. Unused transmission counts are explicitly discarded. |
| 8 | Prefer typed constants. Use AVR macros for flash storage, the target guard and board facilities. |
| 9 | Use direct dispatch and single-level pointers. The registry stores command IDs. |
| 10 | Use strict compiler warnings, analysis and boundary tests. Check a real Uno build’s flash, globals and stack headroom before uploading changes. |

> [!NOTE]
> This checklist guides reviews. Interactive waits, assertion density and the Arduino runtime fall outside a strict application of all ten rules.

## Limits at a glance

| Resource | Limit |
| --- | --- |
| Disk | 256 four-byte pages, 253 for files |
| Names | 26 files per folder, 26 lettered folders plus home |
| Empty-folder stack | 5 slots, including home on a fresh disk |
| File or shared work area | 758 bytes |
| Binary | 756 bytes, 252 instructions |
| Shell, editor and assembly line | 95 bytes plus the terminator in RAM |
| Assembly word | 15 bytes |
| Process input | 4 typed bytes to describe one byte |
| Text preview | 3 lines or 64 bytes |
| Binary preview | 3 rows, 48 bytes |
| Process slots | 8 |
| Ordinary turn | Up to 16 completed instructions |
| Zen | No per-turn instruction limit |
| Registers | 7 writable 16-bit words and one constant zero |
| Ordinary immediate | −127 through 127 |
| Absolute numeric jump | 0 through 254 in the source, checked against the program when taken |
| PID | 1 through 65535 |
| Locked session | 32 key bytes, 16 cached bytes, block number and active flag |
| Password | 8 ASCII letters and digits, including both kinds |
| Salt | Two decimal digits, 01 through 99 |
