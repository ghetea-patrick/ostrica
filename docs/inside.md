# Inside the sketch

[Ostrica 2.0](../README.md)  /  [Commands](commands.md)  /  [Examples](examples.md)  /  [Messages](errors.md#messages)

One command, one file. If you’re wondering what `ul` does, [start with ul.cpp](../ostrica/src/commands/ul.cpp). It’s a short read.

[Where to make a change](#where-to-make-a-change) · [Add a command](#add-a-command) · [Add a driver](#add-a-driver) · [How the pictures appear on GitHub](#how-the-pictures-appear-on-github) · [Working in a small space](#working-in-a-small-space) · [Limits at a glance](#limits-at-a-glance)

The repository starts with [README.md](../README.md) and [ostrica/](../ostrica/). The folder name and the sketch name are both lowercase. Everything below `src` travels with the sketch.

![The sketch calls the shell. Franca dispatches a named handler. The handler works with storage, the kernel or memory. Only the driver touches EEPROM.](../images/modules.png)

Looking for a command? The name on the terminal is the filename. Open [cd.cpp](../ostrica/src/commands/cd.cpp) to follow a folder change or [pg.cpp](../ostrica/src/commands/pg.cpp) to follow a program from text to bytes.

[`hl`](../ostrica/src/commands/hl.cpp) · [`vr`](../ostrica/src/commands/vr.cpp) · [`ut`](../ostrica/src/commands/ut.cpp) · [`wc`](../ostrica/src/commands/wc.cpp) · [`wd`](../ostrica/src/commands/wd.cpp) · [`cd`](../ostrica/src/commands/cd.cpp) · [`ls`](../ostrica/src/commands/ls.cpp) · [`mk`](../ostrica/src/commands/mk.cpp) · [`tc`](../ostrica/src/commands/tc.cpp) · [`ed`](../ostrica/src/commands/ed.cpp) · [`ct`](../ostrica/src/commands/ct.cpp) · [`le`](../ostrica/src/commands/le.cpp) · [`mv`](../ostrica/src/commands/mv.cpp) · [`cp`](../ostrica/src/commands/cp.cpp) · [`rm`](../ostrica/src/commands/rm.cpp) · [`ec`](../ostrica/src/commands/ec.cpp) · [`df`](../ostrica/src/commands/df.cpp) · [`ds`](../ostrica/src/commands/ds.cpp) · [`ns`](../ostrica/src/commands/ns.cpp) · [`pg`](../ostrica/src/commands/pg.cpp) · [`go`](../ostrica/src/commands/go.cpp) · [`zn`](../ostrica/src/commands/zn.cpp) · [`ps`](../ostrica/src/commands/ps.cpp) · [`pi`](../ostrica/src/commands/pi.cpp) · [`ex`](../ostrica/src/commands/ex.cpp) · [`kl`](../ostrica/src/commands/kl.cpp) · [`sg`](../ostrica/src/commands/sg.cpp) · [`on`](../ostrica/src/commands/on.cpp) · [`of`](../ostrica/src/commands/of.cpp) · [`pw`](../ostrica/src/commands/pw.cpp) · [`ul`](../ostrica/src/commands/ul.cpp) · [`jb`](../ostrica/src/commands/jb.cpp) · [`ok`](../ostrica/src/commands/ok.cpp) · [`sm`](../ostrica/src/commands/sm.cpp)

## Where to make a change

| If you’re working on… | Start here |
| --- | --- |
| Setup and loop | [ostrica.ino](../ostrica/ostrica.ino), [ostrica.h](../ostrica/ostrica.h), [ostrica.cpp](../ostrica/ostrica.cpp) |
| The prompt, restart, soft off and recovery | [shell.cpp](../ostrica/src/shell.cpp), [safe.cpp](../ostrica/src/safe.cpp) |
| A command’s arguments, help entry or access in recovery | [franca.cpp](../ostrica/src/franca.cpp), [franca.h](../ostrica/src/franca.h), [commands.h](../ostrica/src/commands.h) |
| Status spellings, signed VM exits and receipts | [errors.cpp](../ostrica/src/errors.cpp), [errors.h](../ostrica/src/errors.h), [franca.cpp](../ostrica/src/franca.cpp) |
| Terminal input, formatting and file previews | [io.cpp](../ostrica/src/io.cpp), [view.cpp](../ostrica/src/view.cpp) |
| The current directory, its parent and all path spellings | [paths.cpp](../ostrica/src/paths.cpp) |
| File operations, empty folders and disk checks | [storage.cpp](../ostrica/src/storage.cpp), [pages.cpp](../ostrica/src/pages.cpp) |
| EEPROM writes, time and the pins | [driver.cpp](../ostrica/src/driver.cpp), [clock.cpp](../ostrica/src/clock.cpp) |
| Editing, undo and the shared work area | [editor.cpp](../ostrica/src/editor.cpp), [workspace.cpp](../ostrica/src/workspace.cpp) |
| Source parsing, instruction forms and decoding | [assembler.cpp](../ostrica/src/assembler.cpp), [isa.cpp](../ostrica/src/isa.cpp) |
| Launching, scheduling, signals and process I/O | [jobs.cpp](../ostrica/src/jobs.cpp), [kernel.cpp](../ostrica/src/kernel.cpp), [console.cpp](../ostrica/src/console.cpp) |
| Executing a single instruction | [vm.cpp](../ostrica/src/vm.cpp) |
| Limits, byte checks and number parsing | [config.h](../ostrica/src/config.h), [utility.cpp](../ostrica/src/utility.cpp) |
| Lock and salt workflows | [memory.cpp](../ostrica/src/memory.cpp), [scramble.cpp](../ostrica/src/scramble.cpp), [aes.cpp](../ostrica/src/aes.cpp) |

## Add a command

Each handler takes `const franca::Args&` and returns a `Status`. Commands share two argument slots. Missing optional arguments are null. The command line belongs to the shell and is cleared after dispatch. Don’t save a pointer to it.

1. Copy the shape of [wd.cpp](../ostrica/src/commands/wd.cpp) into its own file under `src/commands/`. Declare the handler in `commands.h`.
2. In `franca.cpp` add an `Id`, one row to `kCommands` and a direct case in `invoke`. The row supplies the two letters, minimum and maximum argument counts, policy and ID. Keep the existing order if you want to keep the help numbers.
3. Choose `Normal` by default. `Recovery` also enables the handler at `#`. `Secret` enables it there and masks the first argument. `Text` keeps the final argument together, including spaces. `Launch` tells the scheduler when a successful command already gave a process a turn.
4. Return a status or use `franca::receipt` for a successful file operation. New three-letter codes belong in `errors.h` and `errors.cpp`. Check `hl`, missing and extra arguments and both prompts.

The storage layer works with a parent and a name. `paths::resolve` turns a shell spelling into that pair and checks the parent. `paths::open` also finds the file and its page range. The editor, assembler and copy operation take turns using one 758-byte work area. Instruction fetches read the executable straight from EEPROM. Constant labels and command and instruction tables live in flash. There’s no heap allocation for a file or a process.

## Add a driver

The supported target is the **Arduino Uno R3 with the ATmega328P**. An add-on might read a sensor or drive something on a spare pin. Keep those board calls in a small namespaced module. Check pin numbers before narrowing them to bytes. Leave D0 and D1 free. Put user-facing names and errors in the command layer.

> [!IMPORTANT]
> A driver that stores data should go through the file helpers. Ordinary `driver::readByte`, `writeByte` and `writeBytes` honor the active session. A grouped write must stay inside one 16-byte block. Physical access belongs to formatting, the raw header, inspection and conversion. Going straight to EEPROM from a command would bypass the lock.

For an instruction, add the opcode and operand form in `isa` and its behavior in `vm`. Preserve old numeric opcodes so older programs keep working. Check both the assembler and a hand-built invalid instruction before putting the board back on a circuit.

Already have your own sketch? Keep `ostrica.h`, `ostrica.cpp` and `src/` beside it. Include the header and call the same two entry points as the supplied sketch.

```cpp
#include "ostrica.h"

void setup() {
    ostrica::initialize();
}

void loop() {
    ostrica::run();
}
```

`run()` waits for a shell line and can spend time inside the editor or a program. Plan around that if other code in your loop needs to run regularly.

## How the pictures appear on GitHub

Commit `README.md`, `docs/` and `images/` together. From the root README, the Markdown is `![Uno pin map](images/pins.png)`. A guide inside `docs/` goes up one level with `![Uno pin map](../images/pins.png)`. GitHub resolves each path from the document that uses it. The words inside the brackets are the alternative text.

All diagrams are **1,600 × 840 PNGs**. Keep the filenames and capitalization intact. You can replace one picture at the same path without editing the guide. There’s no separate image host to set up. [GitHub’s image guide](https://docs.github.com/en/get-started/writing-on-github/getting-started-with-writing-and-formatting-on-github/basic-writing-and-formatting-syntax#images) covers the syntax.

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

These are engineering checks for a hobby OS. The interactive waits, assertion density and the Arduino runtime are reasons to avoid claiming full NASA compliance.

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
