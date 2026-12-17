# When a program complains

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

You’ve just asked for `ct b` and got `@fnf`. Try `ls`. If the list says `a`, the file you wanted is one letter away.

> [!TIP]
> Start with the symbol. `@` is a message from Ostrica. `=>` gives you a program’s result. A row of exclamation marks means [the kernel halted](recovery.md#kernel-panics).

[When the assembler objects](#when-the-assembler-objects) · [What did it return?](#what-did-it-return) · [Three programs that assemble and still fail](#three-programs-that-assemble-and-still-fail) · [Passwords and salts](#passwords-and-salts) · [Messages](#messages)

## When the assembler objects

A row of 24 carets marks the **whole source line**. Read the three letters above it to find out what went wrong. Here’s the same destination surviving four bad attempts.

```text
~$ ed b "Egg Bacon"
+b
~$ ed s "oo F"
+s
~$ pg s b
@opc
#00 | oo F
^^^^^^^^^^^^^^^^^^^^^^^^
~$ ed s "CC F"
+s
~$ pg s b
@ocn
#00 | CC F
^^^^^^^^^^^^^^^^^^^^^^^^
~$ ed s "CC O 3"
+s
~$ pg s b
@opr
#00 | CC O 3
^^^^^^^^^^^^^^^^^^^^^^^^
~$ ed s "OO 'AB'"
+s
~$ pg s b
@asm
#00 | OO 'AB'
^^^^^^^^^^^^^^^^^^^^^^^^
~$ ct b
"""
Egg Bacon
"""
```

| Message | What went wrong | A line that works |
| --- | --- | --- |
| `@opc` | Lowercase `oo` isn’t an instruction. | `OO F` |
| `@ocn` | Copy needs a destination and a value. | `CC F 3` |
| `@opr` | O always reads zero. You can’t write to it. | `CC F O` |
| `@asm` | A character literal holds one byte. | `OO 'A'` |

Notice what stayed in `b`. Ostrica finishes assembling in memory before it writes a single byte to the destination. You can fix the text and try `pg s b` again.

Now leave a blank line and give the branch a register called A.

```text
~$ ed s
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | CC F 2
#01 | 
#02 | DD F
#03 | ZQ A 1
#04 | GG
#05 | ^q
+s
........................
~$ pg s b
@opr
#03 | ZQ A 1
^^^^^^^^^^^^^^^^^^^^^^^^
```

There’s no A in the register list. Try `ZQ F 1`. The error says `#03` because the editor counts the blank line. The jump itself is instruction **2**. A relative target of 1 goes to instruction 3, the `GG` on editor line 4. Both paths happen to end there. To make it count down, change the line to `IF F -1` instead.

An empty source has no instruction to complain about. You still get a marker at line zero.

```text
~$ tc s
+s
~$ pg s b
@src
#00 | 
^^^^^^^^^^^^^^^^^^^^^^^^
```

A file of comments alone gives the same `@src`. An overlong line or a result that won’t fit gives `@buf`. Bad source bytes get `@chr` and unprintable controls become `?` in the diagnostic. The line is read back from the source file, even when the assembler has already reused the beginning of its work area.

## What did it return?

Every process that terminates through the VM prints `PID => code`. `pi` keeps that final number for as long as the slot survives. A program fault ends just that process.

| Code | What happened |
| ---: | --- |
| 0 | `GG` or a natural step past the final instruction |
| −1 | The VM couldn’t fetch the next instruction from its file. |
| −2 | Unknown opcode or an addressing form that the instruction can’t use |
| −3 | A taken jump landed outside the program. |
| −4 | Division by zero |
| −5 | Remainder by zero |
| −6 | The program chose `NN`. |
| −7 | A stored immediate tried to use the reserved byte `FF`. |
| −8 | Invalid digital pin, analog channel or PWM pin |
| −9 | KILL, `kl` or `^c` at a process input prompt |
| −10 | Bad register number or a write to O |
| −11 | PWM duty outside 0 through 255 |
| −12 | Malformed instruction, such as a nonzero byte in an unused position |
| −15 | TERM or `ex` |

Here’s a program that gets one tick.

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

`CC` finished. `DV` failed before it could write a result or earn another tick. The PC stayed on the division at position 1. `GG` and `NN` both count as completed instructions, so an intentional exit advances the PC even when the program chooses a failure code.

## Three programs that assemble and still fail

```text
~$ ed s JU 3
+s
~$ pg s b
+b
~$ go b
#1
1 => -3
~$ pi 1
#1 0/1 0 -3
~$ ed s HI 1
+s
~$ pg s b
+b
~$ go b
#2
2 => -8
~$ pi 2
#2 0/1 0 -8
~$ ed t
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | CC F 9
#01 | PW F -1
#02 | GG
#03 | ^q
+t
........................
~$ pg t b
+b
~$ go b
#3
3 => -11
~$ pi 3
#3 1/3 1 -11
```

| Program | What failed | A fix |
| --- | --- | --- |
| `JU 3` by itself | `-3`. It tried to jump three instructions ahead in a one-instruction file. | Give the jump a destination inside the program. |
| `HI 1` | `-8`. Pin 1 belongs to serial. | Try `HI 13` for the onboard LED. |
| `PW F -1` with F set to 9 | `-11`. The pin is fine. The duty is out of range. | `PW F 0` turns PWM off. |

All three programs stopped at the instruction that failed. Only the third had completed anything, so it got one tick.

## Passwords and salts

Our test disk has salt 37 and the password `EggBac42`. We tried a different password, salt 00 and salt 36 before using the right pair.

```text
# ds ******** 37
@key
# ul ******** 00
@zer
# jb ******** 36
@key
# ul ******** 37
@lmo
~$ ct a
"""
Egg Bacon
"""
```

| Code | Meaning | What to do |
| --- | --- | --- |
| `@len` | Password length | Use exactly eight characters. |
| `@aln` | Invalid password character | Use ASCII letters and digits only. |
| `@mix` | All letters or all digits | Include at least one of each. |
| `@slt` | Invalid salt format | Use two decimal digits. Seven is `07`. |
| `@zer` | Salt 00 is reserved | Choose 01 through 99. |
| `@nom` | Plain header mismatch or an active locked session | Check `df`. Use `ok` on plaintext only. |
| `@key` | Decrypted digits didn’t match | Check both password and salt. The default is 42. |
| `@vol` | The reserved bytes or filesystem checks failed | Preserve a raw dump. A header write or conversion may already have happened. |
| `@lck` | Whole disk encrypted | Use `ul` to work on it. |
| `@lmo` | Locked session ready | Use ordinary file and program commands. |
| `@dec` | Physical disk decrypted and mounted | Safe to change the salt on this plaintext disk. |
| `@set` | Salt written and disk available | Remember the new digits for the next boot. |

> [!NOTE]
> No password at all on `pw`, `ul` or `jb` gets `@mis`. A bare `ds` is a valid request for a physical dump.

## Messages

The three letters after `@` are Ostrica talking to you. A number after `=>` is [a program’s exit code](#what-did-it-return). Most successful commands print their result and skip the extra “OK”.

### Shell and input

| Code | What it means | What to try |
| --- | --- | --- |
| `@rdy` | A restart, format or plaintext check succeeded. | Check the prompt for your folder. |
| `@off` | The session is suspended. | Send `on` to restart. |
| `@onr` | Only `on` works while suspended. | Send it by itself. |
| `@emp` | Empty listing, editor view or history in that direction | Check the folder with `wd` or the editor view with `^o`. |
| `@unk` | Unknown command or help target | Try `hl` and check the case. |
| `@mis` | Missing argument | `pg` needs two file names. |
| `@ext` | Extra argument | `vr` takes none. |
| `@arg` | Bad argument, PID, quote or input value | Check the current prompt. A waiting program accepts one byte. |
| `@saf` | That command needs a working disk. | Use `hl` at the recovery prompt. |
| `@buf` | A line, file, work area or binary exceeded its limit. | Check [the limits](references.md#limits-at-a-glance). |
| `@chr` | Unsupported input or source byte, or a reserved payload byte | At a process prompt use `\xHH` for arbitrary bytes. |
| `@txt` | The interactive editor found nontext bytes. | Inspect them with `ct`. |

### File and folder messages

| Code | What it means | What to try |
| --- | --- | --- |
| `@ivp` | Invalid path | Try `D/a`, `./a` or `../a`. |
| `@dnf` | Folder missing | Look at `ls /`. Did its last file move? |
| `@dex` | Folder already exists | Choose another uppercase letter. |
| `@dne` | Folder still has files | List it before removing anything. |
| `@dpr` | Root or home is protected | Choose a lettered folder for removal or renaming. |
| `@fnf` | The folder exists but the file is missing. | Check the lowercase name with `ls D`. |
| `@fex` | Target file already exists | Choose an unused destination. |
| `@fbu` | A runnable or stopped process still needs this file. | Check `ps` or work on a copy. |
| `@sam` | Both paths name the same file or folder. | Check the shortcuts. `/a` and `~/a` coincide. |
| `@gfu` | All five empty-folder slots are occupied. | Use one of those folders or remove an unused empty one. |
| `@sfu` | Too few data pages | Inspect `fre` with `df`. |
| `@frg` | No suitable contiguous stretch | Compare `max` with `fre` and check the replacement size. |
| `@eio` | Storage read, write or consistency check failed. | Keep a dump if available. A failed mutation can put you in recovery. |

### Programs and processes

| Code | What it means | What to try |
| --- | --- | --- |
| `@asm` | Malformed words, extra words or broken character literal | Look for a missing quote or a fourth word. |
| `@opc` | Unknown opcode | Check the uppercase mnemonic. |
| `@ocn` | Wrong operand count | Compare the line with the instruction table. |
| `@opr` | Invalid register, value or jump syntax | Check O, the immediate range and the brackets. |
| `@src` | No instructions to assemble | Add a line such as `GG`. |
| `@biv` | Empty, text or incorrectly sized executable, or bad file extent | Run `pg s b` and launch `b`. |
| `@ptf` | Eight runnable or stopped processes | Use `ps` to find one you can finish. |
| `@pfn` | No slot has that PID. | Check `ps` for the latest numbers. |
| `@pde` | The process has already ended. | `pi` still has its result until the slot is reused. |
| `@sig` | Bad signal number | Use `9`, `15`, `18` or `19` before the PID. |

### Warnings and stops

| Code | Meaning |
| --- | --- |
| `@ewr` | The write counter has reached the warning level. Back up important files. |
| `@ege` | The write budget has been exhausted. The kernel halts. |
| `@tke` | A process tick count or the scheduling count reached its guard. The kernel halts. |
| `@mse` | The clock moved backwards or reached its guard. The kernel halts. |
