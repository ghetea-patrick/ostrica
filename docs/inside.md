# Inside the sketch

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Want to know what happens when you type `ul`? Open [ul.cpp](../ostrica/src/commands/ul.cpp). Here’s the whole handler.

```cpp
Status ul(const Args& args) {
    return memory::access(memory::Action::Use, args.first, args.second);
}
```

The [command folder](../ostrica/src/commands/) works like that all the way down. Pick the two letters you’d type and add `.cpp`.

![The shell reads input. Franca picks the handler. File commands use paths and storage, locked use goes through memory and the driver, program execution uses the kernel and VM.](../images/modules.png)

## Follow a command

[The shell](../ostrica/src/shell.cpp) takes a line. [Franca](../ostrica/src/franca.cpp) looks up the command, checks the arguments and calls the handler. Every handler takes the same `Args` and returns a `Status`. [The message list](../ostrica/src/errors.cpp) gives each reply its three letters.

Try tracing `ed a Eggs`. [ed.cpp](../ostrica/src/commands/ed.cpp) gets a filename and the rest of the line. [Paths](../ostrica/src/paths.cpp) works out which folder owns `a`. [Storage](../ostrica/src/storage.cpp) finds room for the note. [Pages](../ostrica/src/pages.cpp) lays out the bytes and [the driver](../ostrica/src/driver.cpp) writes them.

That last step is where a locked save differs. The editor never needs the password.

[Memory](../ostrica/src/memory.cpp) keeps the lock and salt commands together. [Salt](../ostrica/src/salt.h) gives both paths the same two-digit check. Formatting builds a fresh header in the filesystem, then the driver writes the first digit last. The usual file writes stay disabled until a disk has passed its checks.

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
| Locked reads, writes and physical storage | [driver.cpp](../ostrica/src/driver.cpp) |
| The Uno pins, board clock and session clock | [board.cpp](../ostrica/src/board.cpp), [clock.cpp](../ostrica/src/clock.cpp) |
| Editing, undo and the shared work area | [editor.cpp](../ostrica/src/editor.cpp), [workspace.cpp](../ostrica/src/workspace.cpp) |
| Source parsing, instruction forms and decoding | [assembler.cpp](../ostrica/src/assembler.cpp), [isa.cpp](../ostrica/src/isa.cpp) |
| Launching, scheduling, signals and process I/O | [jobs.cpp](../ostrica/src/jobs.cpp), [kernel.cpp](../ostrica/src/kernel.cpp), [console.cpp](../ostrica/src/console.cpp) |
| Executing a single instruction | [vm.cpp](../ostrica/src/vm.cpp) |
| Limits, byte checks and number parsing | [config.h](../ostrica/src/config.h), [utility.cpp](../ostrica/src/utility.cpp) |
| LMO and SMO commands, salt checks and disk access | [memory.cpp](../ostrica/src/memory.cpp), [salt.h](../ostrica/src/salt.h) |
| Key derivation and block encryption | [scramble.cpp](../ostrica/src/scramble.cpp), [aes.cpp](../ostrica/src/aes.cpp) |

## Add a command

Start with [wd.cpp](../ostrica/src/commands/wd.cpp) for a command without arguments or [ct.cpp](../ostrica/src/commands/ct.cpp) for one that opens a file.

1. Give the handler its own file under `src/commands/` and declare it in [commands.h](../ostrica/src/commands.h).
2. In [franca.cpp](../ostrica/src/franca.cpp), add an `Id`, a row in `kCommands` and a case in `invoke`. The row supplies the name, minimum and maximum argument counts, policy and ID. The order is also the order in `hl`.
3. Pick the policy below. The handler gets up to two arguments. Missing optional ones are null. The shell clears its input buffer after dispatch, so finish using those pointers before you return.
4. Return a status. Use `franca::receipt` for file replies such as `+a`. New messages go in [errors.h](../ostrica/src/errors.h) and [errors.cpp](../ostrica/src/errors.cpp).

| Policy | When to use it |
| --- | --- |
| `Normal` | Ordinary commands that need the full shell. |
| `Recovery` | The command also works at `#`. |
| `Secret` | Both shells, with the first argument masked in the board’s echo. |
| `Text` | Keep the rest of the line together, including spaces. |
| `Launch` | A successful launch already gave a process its turn. |

> [!TIP]
> Check `hl`, try too many and too few arguments, then test in both shells. If your command touches a file, run it once on a plain disk and once under `ul`. Read it back after a restart.

## Add a driver

Ostrica targets the **Arduino Uno R3 with the ATmega328P**. For a sensor or another add-on, follow [board.cpp](../ostrica/src/board.cpp). Keep hardware calls in a small namespace, check the pin number before narrowing it to a byte and leave D0 and D1 free.

For a new instruction, add the opcode and operand form in [isa.cpp](../ostrica/src/isa.cpp) and its behavior in [vm.cpp](../ostrica/src/vm.cpp). Give it an unused number. Try a valid instruction and a malformed one before connecting hardware.

> [!IMPORTANT]
> Open files through `paths::open` and use the storage helpers. The driver’s `readByte`, `writeByte` and `writeBytes` honor a locked session. A grouped write fits inside one 16-byte block. Direct chip access bypasses the lock.

## Use your own sketch

Keep `ostrica.h`, `ostrica.cpp` and `src/` beside your sketch. The supplied sketch has two calls.

```cpp
#include "ostrica.h"

void setup() {
    ostrica::initialize();
}

void loop() {
    ostrica::run();
}
```

`run()` waits for a shell line and can spend time inside the editor or a program. Keep that in mind if your own loop has other jobs.

[How storage works](disk.md) · [What the scheduler does](kernel.md) · [Limits and review notes](references.md#limits-at-a-glance) · [How GitHub displays the pictures](references.md#how-the-pictures-appear-on-github)
