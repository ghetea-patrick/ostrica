# Ostrica

**An operating system for the Arduino Uno. The whole disk fits in a kilobyte.**

Upload Ostrica once and pull up a terminal. You can leave a note for tomorrow, write a program that talks back, or turn on the little LED and have the board wait for you to turn it off. Change your mind halfway through? The editor, assembler and shell are already on the Uno.

**1.2.0** · Arduino Uno R3 · ATmega328P · C++11

[Get started](#get-started) · [Read the terminal](#read-the-terminal) · [Your first program](#your-first-program) · [Files and folders](#files-and-folders) · [The editor](#the-editor) · [All 29 commands](#all-29-commands) · [Assembly playground](#assembly-playground) · [All 34 instructions](#all-34-instructions) · [Processes](#processes) · [Inside EEPROM](#inside-eeprom) · [Recovery](#recovery) · [Messages](#messages) · [Inside the sketch](#inside-the-sketch)

**New in 1.2.0** · Use `./a`, `../a` and `/a` wherever you’d use a file. Use `^c` to leave the editor or stop a waiting program. Each command now has [its own source file](#inside-the-sketch). Existing Ostrica files and compiled programs keep their layout.

## Get started

Keep the [ostrica](ostrica/) folder together. Open [ostrica.ino](ostrica/ostrica.ino), upload it to your Uno and open the serial terminal. The includes are taken care of. The Arduino AVR core has everything you need.

> **Serial** · 115200 baud · 8 data bits · no parity · 1 stop bit  
> **Enter** · LF, CR or CRLF · local echo off · software flow control off  
> **Pins** · D0 receives and D1 sends. Leave both to the terminal.  
> **Greeting** · Give it about a second and a half. UTF-8 gets you the fancy hello.

Try saving breakfast and restarting Ostrica. Type the part after the `$`, one line at a time. Pick a spare letter if you already have something in `a`.

```text
𝒽ℯ𝓁𝓁ℴ
~$ vr
1.2.0
~$ ed a "Egg Bacon"
+a
~$ ct a
"""
Egg Bacon
"""
~$ on
@rdy
~$ ct a
"""
Egg Bacon
"""
```

There’s breakfast. `on` restarted the session. Your note spent the whole time in EEPROM.

A completely erased chip gets a fresh filesystem on first boot. An existing Ostrica disk opens as it is. See a lone `#` instead of `~$`? Head to [Recovery](#recovery) and have a look at the disk first.

> [!CAUTION]
> `ns` erases the entire disk as soon as you press Enter. You can try the examples without running it. The sessions below are independent, so letters and process numbers start fresh where it helps.

### What fits on the board?

| Memory | Room on the Uno | What goes there | Previous build estimate |
| --- | ---: | --- | ---: |
| Flash | 32 KiB, 32,256 bytes for a typical sketch | Ostrica and the Arduino runtime | **67%** |
| SRAM | 2,048 bytes | Global variables, including the shared work area and process table, plus space for the stack | **63%** globals |
| EEPROM | 1,024 bytes | Your files and the few bytes that tell Ostrica how to find them | Depends on your files |

The two estimates come from the earlier build. This is the one place to update them from the Arduino compiler report. Local variables and calls still need room in the SRAM left over after globals.

| What you want to do | Pins to use | What the program sees |
| --- | --- | --- |
| Read or set a digital level | D2–D13, plus A0–A5 as D14–D19 | Pin numbers `2` through `19` |
| Read an analog input | A0–A5 | Channel `0`–`5` or pin `14`–`19`, reading `0`–`1023` |
| Use PWM | D3, D5, D6, D9, D10, D11 | Duty `0`–`255` |

The Arduino core still starts the chip and handles interrupts. Your Ostrica programs run in a virtual machine (VM). You can change those programs right at the prompt.

## Read the terminal

The quickest way to tell who’s listening is to look at the left edge.

```text
╭─────────────────────────────────────────────╮
│ Who gets the next line?                     │
├─────────────────────────────────────────────┤
│ ~$          Give the shell a command.       │
│ #00 |       Give the editor a line of text. │
│ #1 <-       Give process 1 a byte.          │
│ #           You’re in the recovery shell.   │
╰─────────────────────────────────────────────╯
```

`D$` means you’re in folder `D`. `/$` puts you at the folder list. `~$` is home. When you type `cd D` and all you get back is `D$`, that’s the answer.

| You see | How to read it |
| --- | --- |
| `#01 \| hl` | First entry in the help list. Help counts from one. |
| `#00 \| OO F` | First line of a file. The editor counts from zero. |
| `#1` | The board just started process 1. |
| `#1 -> A` | Process 1 printed the letter A. |
| `#1 <- A` | You sent process 1 the letter A. |
| `1 => 0` | Process 1 finished successfully. |
| `@mis` | A command needs another argument. [Look up a message](#messages). |
| `+a` · `=a` · `>a` · `-a` | Saved or created, copied, moved, removed. The letter is the name you ended up with or removed. |
| `"""` | The start or end of a file display. The quotes stay out of the file. |
| `........................` | The 24 dots around a report, list or editor session. |

A shell or editor line holds **95 bytes**. Spaces and tabs separate arguments. The shell trims the outer whitespace. Backspace and Delete each take back one byte. Accented letters can take more than one. A line with a bad control byte or too many bytes gets rejected as a whole. Pressing Enter after a long paste won’t accidentally run just the part that fit.

Send one line at a time. There’s no command chaining, redirection or pipe between commands. A bar in a listing belongs to the display. A bar in [assembly](#writing-source) has a job of its own.

### How to get out

| Where you are | What to send | What happens |
| --- | --- | --- |
| Numbered editor line | `^q` | Save and return to the shell after a successful write. |
| Numbered editor line | `^c` | Leave immediately, keeping the last save. |
| A process asking for a byte | `^c` | Kill that process. Its exit code is `-9`. |
| Shell, process 1 still running | `kl 1` | Kill process 1 at the next scheduling pass. |

Type the caret and the lowercase letter, then press Enter. A terminal that sends the actual **Ctrl+C** byte works too. In the editor, use the shortcut at an empty prompt. At a process input prompt it works even halfway through a bad line. Some terminals keep Ctrl+C for themselves. The typed form works there.

`^c` works while Ostrica is reading input. A program running flat out in [Zen mode](#zn) may never ask. Try `go` first if there’s a loop involved.

## Your first program

Here’s one whose entire job is to finish.

```text
~$ ed s GG
+s
~$ pg s b
+b
~$ go b
#1
1 => 0
~$ pi 1
#1 1/1 1 0
```

The text file `s` contains `GG`. The assembler `pg` turns that into program `b`. `go` starts it and prints the process ID, or PID. Then `GG` returns zero. The last line says process 1 reached the end of one instruction, completed one instruction and exited with code zero.

### A program with a question

Let’s give it something to do. In this example `s` starts empty. If you just ran the tiny example, open `ed s` and use `^u` to clear the old line first. Type only the words to the right of each `|`. Finish with `^q` on its own line.

```text
~$ ed s
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | OO 'n'
#01 | II F
#02 | ZQ F [0]
#03 | OO 'y'
#04 | GG
#05 | ^q
+s
........................
~$ pg s b
+b
~$ ct b
"""
0000: 7E ED 00 19 | 00 00 CC 00 | 00 7E F8 00 | 00 00 00
"""
```

The `+s` is the save. The `+b` means assembly succeeded. The 15 bytes between the quotes are your five instructions, three bytes apiece. The bars in the dump group **four** bytes at a time. Follow the [bytecode example](#reading-the-binary) if you’d like to split them up yourself.

| Position | Instruction | What happens |
| ---: | --- | --- |
| 0 | `OO 'n'` | Print `n`. |
| 1 | `II F` | Wait for a byte and put it in register F. |
| 2 | `ZQ F [0]` | If F is zero, go back to position 0. |
| 3 | `OO 'y'` | Print `y`. |
| 4 | `GG` | Finish with zero. |

Try three runs. On the first one, send a blank line and then `y`. On the second, try `10` and then `0`. On the third, send `^c`.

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
~$ go b
#2
#2 -> n
#2 <- 10
@arg
#2 <- 0
#2 -> y
2 => 0
~$ go b
#3
#3 -> n
#3 <- ^c
3 => -9
~$ pi 3
#3 1/5 1 -9
```

**One blank line bought us three extra instructions.** Process 1 visited positions `0 1 2` twice, then `3 4` once. That’s how a five-instruction program got to eight ticks.

Process 2 asked for one byte. `10` has two characters, so you got `@arg` and another try. The character `0` has the value 48. Any nonzero byte gets you a `y` here, including `n`. We may have made this question a little too easy.

Process 3 finished just one instruction. It was waiting at position 1 when you killed it, so the read never earned its tick. That explains all four parts of `#3 1/5 1 -9`.

### One byte at a time

At `#1 <-` the program has the terminal. A command like `ps` is two characters and earns you `@arg`. Enter one printable ASCII character, one tab, an empty line or a four-character hex escape.

| Send | Byte received | Try it when… |
| --- | ---: | --- |
| Enter alone or `\x00` | 0 | You want to take the zero branch. |
| `0` | 48 | You want the digit zero. |
| `y` | 121 | You want a lowercase y. |
| `\x0A` | 10 | You want a line feed. |
| `\x03` | 3 | You want the value of Ctrl+C as data. |
| `\xFF` | 255 | You want the largest byte. |

Use a lowercase `x` and either case for the two hex digits. Five or more input bytes give `@buf`. Unsupported raw bytes give `@chr`. A malformed escape or two ordinary letters give `@arg`. The process asks again.

To see what came through, save these three lines as `s` and run `pg s b`.

```text
II F
OO F
GG
```

```text
~$ go b
#1
#1 <- \xFF
#1 -> \xFF
1 => 0
~$ go b
#2
#2 <- \x03
#2 -> \x03
2 => 0
~$ go b
#3
#3 <- \x5C
#3 -> \x5C
3 => 0
```

Each run reads one byte, prints its low eight bits and exits with zero. Backslash itself comes out as `\x5C`, so you can tell an escape from ordinary text. Line feed closes the line. Other control bytes and bytes above printable ASCII appear as `\xHH` with uppercase digits. An escape byte stays visible, even if your terminal would usually treat it as the start of a command.

## Files and folders

Pick an uppercase letter for a folder and a lowercase letter for a file. That’s the whole naming scheme. You can have `A/a`, `B/a` and `~/a` at the same time. Home is `~`. The folder list lives at `/`.

### Two breakfasts, one letter

```text
~$ ed /a "Egg Bacon"
+a
~$ mk D
+D
~$ cd D
D$ ed ./a "Apple Banana Orange"
+a
D$ ct a
"""
Apple Banana Orange
"""
D$ ct ../a
"""
Egg Bacon
"""
D$ ct /a
"""
Egg Bacon
"""
D$ ls .
a
D$ ls ..
~ D
D$ cd ..
/$ wd
/
/$ ls ~
a
/$ cd
~$
```

The prompt tells you which `a` you’ll get. In `D`, `./a` is fruit. Walk up to the folder list and ask for `a` and you’ll get Egg Bacon.

**When a file path points at the root, Ostrica looks in home.** That gives `/a` and `../a` a place to live while keeping the same disk format. There’s only one copy of `~/a`. `ls /` still lists folders. Use `ls ~` to see the files those shortcuts reach.

| From `D$` | From `~$` | From `/$` | The file you get |
| --- | --- | --- | --- |
| `a`, `./a`, `D/a`, `/D/a` | `D/a`, `/D/a` | `D/a`, `/D/a` | `D/a` |
| `~/a`, `/a`, `../a` | `a`, `./a`, `~/a`, `/a`, `../a` | `a`, `./a`, `~/a`, `/a`, `../a` | `~/a` |

These spellings work everywhere a file goes, including both sides of `pg`, `mv` and `cp`. The same shortcuts work for a program passed to `go` or `zn`.

| Folder argument | Where it goes | Example |
| --- | --- | --- |
| `.` | The folder you’re in | `ls .` |
| `..` | The root index, even from root itself | `cd ..` |
| `/` | The root index | `ls /` |
| `~` | Home, from anywhere | `cd ~` |
| `D` or `/D` | Folder D | `ls /D` |

When a file’s destination is a folder, `cp` and `mv` keep the filename. In `D`, `cp a ..` and `cp a /` both target `~/a`. Use `cp a ../b` to give the copy a new name. The special folders already exist, so `mk /` gives `@dex`. Attempts to remove or rename root or home give `@dpr`.

### Where did the file go?

```text
~$ mk D
+D
~$ ct D/a
@fnf
~$ ct /~/a
@ivp
~$ ct E/a
@dnf
~$ ct D/a/b
@ivp
~$ ed D/a Apple
+a
~$ rm D/a
-a
~$ ct D/a
@dnf
```

There’s only one level of folders. `/~/a`, `D/a/b`, `../../a` and backslashes get `@ivp`. The first `ct D/a` gives `@fnf` because D exists and the file doesn’t. The last gives `@dnf` because D went away with its last file.

### The five empty folders

A file carries its folder letter with it. An empty folder has no file to carry that letter, so Ostrica keeps a little stack of names in the first few bytes of EEPROM. There are **five slots**. Freshly formatted home takes one.

```text
~$ mk A
+A
~$ mk B
+B
~$ mk C
+C
~$ mk D
+D
~$ mk E
@gfu
~$ tc a
+a
~$ mk E
+E
~$ ls /
~ A B C D E
~$ tc C/c
+c
~$ rm C/c
-c
~$ ls /
~ A B D E
```

```text
╭──────────────────────────────────────────────────╮
│ Empty folders in EEPROM                          │
├──────────────────────────────────────────────────┤
│                      03    04    05    06    07  │
│ Fresh disk           ◆ ~   ◇     ◇     ◇     ◇   │
│ mk A through mk D    ◆ ~   ◆ A   ◆ B   ◆ C   ◆ D │
│ tc a                 ◆ A   ◆ B   ◆ C   ◆ D   ◇   │
│ mk E                 ◆ A   ◆ B   ◆ C   ◆ D   ◆ E │
│ tc C/c               ◆ A   ◆ B   ◆ D   ◆ E   ◇   │
│ rm C/c               ◆ A   ◆ B   ◆ D   ◆ E   ◇   │
╰──────────────────────────────────────────────────╯
```

**◆** A stored letter · **◇** An unused slot with value `FF`

`mk E` ran out of empty-folder slots. There were still 253 file pages free. The first `tc a` gives home a file and frees its slot. That’s all it took for `mk E` to work.

Watch C. Saving `C/c` takes C off the stack and closes the gap. Removing its last file leaves no record of C anywhere. If you were in C, the next prompt would be `/$`. Moving its last file out has the same effect. Home always exists, even after its slot has been reused.

## The editor

`ed a Egg Bacon` writes the whole file in one go. `ed a` opens it for a longer conversation. The editor shows what’s there and waits at the next line number. A new file comes into existence on its first save.

```text
~$ ed a
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | Egg Bacon
#01 | Apple Banana Orange
#02 | ^z
-
#01 | ^y
#01 | Apple Banana Orange
#02 | ^s
+a
#02 | Toast
#03 | ^c
........................
~$ ct a
"""
Egg Bacon
Apple Banana Orange
"""
```

We saved breakfast, added toast and changed our minds. `^c` left both saved lines alone. A lone `-` is the editor acknowledging a line you took back.

| Type and press Enter | Shortcut | What you get |
| --- | --- | --- |
| `^o` | Ctrl+O | Show the visible lines with their numbers, or `@emp` for an empty view. |
| `^z` | Ctrl+Z | Take back the last visible line. |
| `^y` | Ctrl+Y | Restore the next line and print it with its number. |
| `^u` | Ctrl+U | Clear the visible text. You can still redo it. |
| `^s` | Ctrl+S | Write the visible text and stay here. |
| `^q` | Ctrl+Q | Save, then leave on success. |
| `^c` | Ctrl+C | Leave without another save. |

Raw shortcuts act immediately at a clean prompt. If your terminal uses Ctrl+S and Ctrl+Q for flow control, type the caret forms. A control needs a line of its own. To save a literal two-character control as the entire file, use `ed a "^q"` at the shell.

### How much can you undo?

```text
╭───────────────────────────────────────────────────────────────────╮
│ One work area, two sides                                          │
├───────────────────────────────────────────────────────────────────┤
│                      Visible                 Redo                 │
│ Two lines            ◆ Egg Bacon  ◆ Fruit    ◇                    │
│ After ^z             ◆ Egg Bacon             ◈ Fruit              │
│ After ^y             ◆ Egg Bacon  ◆ Fruit    ◇                    │
│ After ^u             ◇                       ◈ Egg Bacon  ◈ Fruit │
│ After ^y             ◆ Egg Bacon             ◈ Fruit              │
│ Add Toast            ◆ Egg Bacon  ◆ Toast    ◇                    │
╰───────────────────────────────────────────────────────────────────╯
```

Here **Fruit** stands for the entire `Apple Banana Orange` line. **◆** is visible, **◈** can be restored and **◇** is empty. Undo slides the boundary back one line. Redo slides it forward. All the bytes fit in the same 758-byte work area.

Open the saved file again and try the bottom half of the diagram.

```text
~$ ed a
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | Egg Bacon
#01 | Apple Banana Orange
#02 | ^u
-
#00 | ^y
#00 | Egg Bacon
#01 | Toast
#02 | ^y
@emp
#02 | ^o
#00 | Egg Bacon
#01 | Toast
#02 | ^q
+a
........................
```

The new line replaces the old redo history, which is why the second `^y` gets `@emp`. A save keeps history available until you leave the editor. To change a line in the middle, undo back to it, then enter the rest again.

Every interactive line ends in a line feed, even a blank one. Inline `ed` leaves that final byte off. If you append to an inline note, Ostrica adds the missing separator. Undoing that append takes the separator back out too.

> [!NOTE]
> A failed save caused by space or fragmentation leaves you in the editor. Undo a line and try again, or leave with `^c`. A storage failure that takes the filesystem offline ends the session and opens the recovery shell.

## All 29 commands

Click a name to jump to a session. `f` stands for a file, `D` for a folder and `pid` for a process number. Choose your own letters. Square brackets belong to jump targets in assembly.

| # | Command | Try | What comes back |
| ---: | --- | --- | --- |
| 01 | [`hl`](#hl) | `hl pg` | A numbered name, or the whole index with `hl` |
| 02 | [`vr`](#vr) | `vr` | Installed version |
| 03 | [`ut`](#ut) | `ut` | Milliseconds since startup or restart |
| 04 | [`wc`](#wc) | `wc` | Approximate changed-byte count |
| 05 | [`wd`](#wd) | `wd` | Current folder |
| 06 | [`cd`](#cd) | `cd D` | The prompt in the new folder |
| 07 | [`ls`](#ls) | `ls /` | Names in order, or `@emp` |
| 08 | [`mk`](#mk) | `mk D` | `+D` |
| 09 | [`tc`](#tc) | `tc D/a` | `+a` for a new empty file |
| 10 | [`ed`](#ed) | `ed a` | The editor, or `+a` after a save |
| 11 | [`ct`](#ct) | `ct a` | The whole file |
| 12 | [`le`](#le) | `le a` | The beginning of the file |
| 13 | [`mv`](#mv) | `mv a D/b` | `>b` |
| 14 | [`cp`](#cp) | `cp a D/b` | `=b` |
| 15 | [`rm`](#rm) | `rm D/b` | `-b` |
| 16 | [`ec`](#ec) | `ec Egg Bacon` | `Egg Bacon` |
| 17 | [`df`](#df) | `df` | Free pages and a map of your files |
| 18 | [`ds`](#ds) | `ds` | All 1,024 EEPROM bytes in hex |
| 19 | [`ns`](#ns) | **Erases the disk** | `@rdy` on a fresh filesystem |
| 20 | [`pg`](#pg) | `pg s b` | `+b` for the compiled program |
| 21 | [`go`](#go) | `go b` | A PID and up to 16 instructions of work |
| 22 | [`zn`](#zn) | `zn b` | A PID, then the program has the terminal until it ends |
| 23 | [`ps`](#ps) | `ps` | Occupied process slots |
| 24 | [`pi`](#pi) | `pi 1` | Position, ticks and exit code |
| 25 | [`ex`](#ex) | `ex 1` | `1 => -15` when TERM is delivered |
| 26 | [`kl`](#kl) | `kl 1` | `1 => -9` when KILL is delivered |
| 27 | [`sg`](#sg) | `sg 19 1` | A pending signal, visible in the next process state or exit |
| 28 | [`on`](#on) | `on` | A new session, `@rdy` if the disk opens |
| 29 | [`of`](#of) | `of` | `@off` |

### hl

**Help** · `hl` or `hl command`

`hl` lists what you can run at this prompt. Ask for one name and you get its position in that same list. Zen keeps its number even when you skip the other 28.

```text
~$ hl zn
........................
#22 | zn
........................
~$ hl zz
@unk
~$ hl pg more
@ext
```

The recovery shell has a shorter list and counts it from one again. A real command outside that list gets `@saf`. A name Ostrica has never heard of gets `@unk`.

### vr

**Version** · `vr`

```text
~$ vr
1.2.0
~$ VR
@unk
```

Uppercase is for assembly. At the shell even a very enthusiastic `VR` gets `@unk`.

### ut

**Uptime** · `ut`

Here’s an example twelve and a half seconds into a session.

```text
~$ ut
12500
```

`ut` prints one decimal number in milliseconds. It includes time spent waiting for input. A successful `ns` or a restart starts the session clock over. The board’s own millisecond counter keeps going through a software restart.

### wc

**Write count** · `wc`

```text
~$ wc
~0
~$ tc a
+a
~$ wc
~0
~$ on
@rdy
~$ wc
~500
```

That little `~` means “about”. The display rounds down to hundreds. EEPROM remembers a reservation in groups of 500, and a restart picks up at the end of the reserved group. That’s why a single empty file can appear to cost 500 writes after `on`. [Read the counter byte](#the-write-counter) to see where that number came from.

### wd

**Working directory** · `wd`

```text
~$ wd
~
~$ cd /
/$ wd
/
/$ cd
~$ wd
~
```

One character and a newline. Handy when you’re reading a saved terminal log and want a line with just the folder name.

### cd

**Change directory** · `cd` or `cd D`

```text
~$ mk D
+D
~$ cd /D
D$ cd .
D$ cd ..
/$ cd ~
~$ cd Z
@dnf
~$ wd
~
```

No argument takes you home. `.` stays put. `..` goes up to `/`. A missing folder leaves you right where you were. `cd a` earns `@ivp` because lowercase letters are files.

### ls

**List** · `ls` or `ls D`

```text
~$ ls
@emp
~$ mk B
+B
~$ mk A
+A
~$ tc B/z
+z
~$ tc B/d
+d
~$ ls /
~ A B
~$ ls B
d z
~$ ls .
@emp
```

`ls` and `ls .` ask about the current folder. Files come out alphabetically. At root, home goes first and the other folders follow alphabetically, including empty ones. Listing a different folder leaves the prompt alone.

### mk

**Make a folder** · `mk D`

```text
~$ mk /D
+D
~$ mk D
@dex
~$ mk .
@dex
~$ mk apple
@arg
```

`D` and `/D` create the same folder, wherever you’re standing. `@dex` means the name is taken. `@arg` asks for a folder name. If `@gfu` turns up even though `df` has plenty of room, check the [five empty folders](#the-five-empty-folders).

### tc

**Touch** · `tc f`

```text
~$ tc f
+f
~$ tc f
@fex
~$ ct f
"""
"""
~$ tc Z/f
@dnf
```

A brand-new file gets a header and zero bytes of content. The two lines of quotes are what an empty file looks like. Calling `tc` again leaves any existing contents alone. Make the parent folder first if you see `@dnf`.

### ed

**Edit** · `ed f` or `ed f text`

```text
~$ ed f Egg Bacon
+f
~$ ed f "Apple Banana Orange"
+f
~$ ed f "Banana
@arg
~$ ct f
"""
Apple Banana Orange
"""
~$ ed f ""
+f
~$ ct f
"""
"""
```

With text on the same line, `ed` replaces the whole file. Quotes around the text preserve leading and trailing spaces. If the text starts with a double quote it needs a closing one, too. `""` makes a zero-byte file. There’s no escape processing inside the quotes.

Omit the text to enter [the editor](#the-editor). Interactive editing checks for text and gives `@txt` on a binary. An inline replacement can overwrite a binary, so double-check the letter. Either form respects the `@fbu` lock on a program that’s still in use.

### ct

**Cat** · `ct f`

```text
~$ ed s GG
+s
~$ pg s b
+b
~$ ct s
"""
GG
"""
~$ ct b
"""
0000: 00 00 00
"""
```

The text `GG` takes two bytes. Its executable takes three, all zero. `ct` looks through the entire file to choose a display. Tabs, carriage returns, line feeds and printable bytes count as text. It also lets through high bytes up to `FE`. Other control bytes and `7F` switch the display to hex.

The offset at the left of a hex row starts at zero **inside that file**. The quotes, row offsets and final display newline never get written back.

### le

**Less** · `le f`

Suppose `f` holds a four-line shopping list.

```text
~$ le f
"""
Apple
Banana
Orange
"""
~$ ct f
"""
Apple
Banana
Orange
Egg Bacon
"""
```

For text you get up to three lines or 64 bytes, whichever comes first. For binary you get up to three rows of 16 bytes. The preview ends at the closing quotes with no extra marker. `ct` will settle the question of whether you remembered breakfast.

### mv

**Move or rename** · `mv source destination`

```text
~$ mk A
+A
~$ ed a Apple
+a
~$ mv a A
>a
~$ cd A
A$ mv . B
>B
B$ mv ./a ../b
>b
/$ ls /
~
/$ ct ~/b
"""
Apple
"""
```

`mv a A` keeps the filename. `mv . B` renames the current folder and the prompt follows. `mv ./a ../b` changes both the folder and the filename. B has just lost its only file, so you land at root.

A file move changes the header in place. A folder rename updates its empty slot or the parent letter on every file it contains. The whole folder gets checked for active programs before any renaming starts. An occupied target gets `@fex` for a file or `@dex` for a folder. A folder rename never merges two folders.

### cp

**Copy a file** · `cp source destination`

```text
~$ mk D
+D
~$ ed a Apple
+a
~$ cp a D
=a
~$ cd D
D$ cp ./a ../b
=b
D$ cp a .
@sam
D$ cp a /
@fex
D$ ls ~
a b
```

`cp a .` would copy a file onto itself, hence `@sam`. `cp a /` would overwrite an existing home file, hence `@fex`. A copy needs its own free pages. You can copy a busy executable to a free name and edit the copy. Folders themselves can only be renamed or removed.

### rm

**Remove** · `rm f` or `rm D`

```text
~$ mk D
+D
~$ tc D/a
+a
~$ rm D
@dne
~$ rm D/a
-a
~$ rm D
@dnf
~$ rm /
@dpr
~$ rm ~
@dpr
```

`@dne` means there’s still a file inside. If you remove the very last file, the uppercase folder goes with it. For a folder you’ve just created and never filled, `rm D` returns `-D`. You can even `rm .` inside an empty lettered folder and land at `/$`.

There’s no trash folder or confirmation. The editor’s undo history ends when you leave it.

### ec

**Echo** · `ec` or `ec text`

```text
~$ ec Egg   Bacon
Egg   Bacon
~$ ec "Apple Banana"
"Apple Banana"
~$ ec

~$ vr
1.2.0
```

`ec` prints the rest of the line. Interior spaces and quotes survive. The command by itself prints a blank line. Seeing every key twice as you type? Turn off local echo in your terminal.

### df

**Disk free** · `df`

Try `mk D`, `mk B` and `ed D/a "Egg Bacon"` on a blank disk. Here’s the report.

```text
~$ df
........................
fil   | 1
dir   | 3
use   | 4
max   | 249
fre   | 249
(D/a) | 2
........................
```

| Field | How to read this disk |
| --- | --- |
| `fil` | One file in use. |
| `dir` | Three folders. Home, B and D. The root index is left out. |
| `use` | Four data pages belong to files. |
| `max` | The largest uninterrupted free stretch is 249 pages. |
| `fre` | The total free space is 249 pages. |
| `(D/a)` | The file starts at physical page 2. Multiply by four to get byte address 8. |

The page numbers are decimal. A gap between `max` and `fre` means your free space is split into pieces. In recovery you’ll see `eep` and `sig` instead. We’ll [read the same file byte by byte](#inside-eeprom) in a moment.

### ds

**Disk dump** · `ds`

Here are the first two rows from the same disk.

```text
~$ ds
........................
0000: 04 03 01 7E | 42 FF FF FF | 44 61 45 67 | FF 67 20 42
0010: FF 61 63 6F | FF 6E FF FF | FF FF FF FF | FF FF FF FF
```

The full output has 64 rows, ending at `03F0` and another line of dots. Each row starts with a hexadecimal byte address and contains four groups of four bytes. You get the metadata, the free space and the reserved page too. You can run `ds` in recovery and save the output without changing a byte.

### ns

**New system** · `ns`

> [!CAUTION]
> This command erases all files, stops all processes and resets the logical write counter. It runs immediately in both shells. Capture anything you want to keep first.

```text
~$ ns
@rdy
~$ ls
@emp
~$ ls /
~
```

`@rdy` means the fresh disk passed its checks. The prompt is back home, uptime starts over and the only folder is `~`. To restart with your files intact, use [`on`](#on).

### pg

**Program** · `pg source destination`

```text
~$ mk D
+D
~$ ed D/s "OO 65"
+s
~$ pg D/s ~/b
+b
~$ ct /b
"""
0000: 7E C0 00
"""
~$ pg s
@mis
~$ go D/s
@biv
```

`OO 65` prints A. `pg` accepts a source in one folder and a destination in another. A successful assembly creates or replaces the destination. `pg s s` works too and trades the source for its binary. Separate letters make the next edit easier.

The short `pg s` is missing a destination. `go D/s` tried to run plain text. If the assembler shows a row of carets, [look at the line above them](#when-the-assembler-objects).

### go

**Go** · `go f`

Try the smallest loop with `ed s JU 0` and `pg s b`. It jumps back to itself forever. Use `go` for this one.

```text
~$ go b
#1
~$ pi 1
#1 0/1 16 0
~$
~$ pi 1
#1 0/1 48 0
~$ kl 1
1 => -9
```

The first turn finishes 16 instructions. `pi 1` takes a snapshot, then gives the process another turn. The blank shell line gives it one more. That’s why the next snapshot shows 48. The position stays at zero because that’s the only instruction.

A successful launch gives you `#` and a PID. A bad file gives `@biv`. Eight live slots give `@ptf`. You can stop this loop with `kl 1` whenever the shell comes back.

### zn

**Zen** · `zn f`

Here’s [the countdown](#count-down-from-three) running in one go.

```text
~$ zn b
#1
#1 -> 3
#1 -> 2
#1 -> 1
1 => 0
~$ pi 1
#1 8/8 20 0
```

All 20 ticks happen before you get another `$`. A program can still stop to ask for a byte. At that prompt `^c` works as usual.

> [!WARNING]
> A Zen program that loops forever without asking for input keeps the terminal. The shell can’t accept `kl` while the program owns it. A board reset may be the only way back. Keep the `JU 0` example on `go`.

### ps

**Processes** · `ps`

Using the one-instruction loop again, start two copies and pause the first.

```text
~$ ps
........................
@emp
........................
~$ go b
#1
~$ go b
#2
~$ sg 19 1
~$ ps
........................
#1 | T | *0 | 16
#2 | R | *0 | 32
........................
~$ kl 2
2 => -9
~$ ps
........................
#1 | T | *0 | 16
#2 | D | *0 | 48
........................
~$ ex 1
1 => -15
```

Read `#2 | R | *0 | 32` as “process 2 is runnable, its next position is 0 and it has completed 32 instructions.” The star marks the program counter. `T` means stopped and `D` means dead. A dead entry stays visible until another launch takes its slot.

Notice the second copy got another turn while we looked at the list. The [scheduler](#processes) runs after the report.

### pi

**Process information** · `pi pid`

Here’s process 1 from the question program after one blank answer and one `y`.

```text
~$ pi 1
#1 5/5 8 0
~$ pi 0
@arg
~$ pi 2
@pfn
```

```text
╭───────────────────────────────────────────────────────╮
│ Reading pi                                            │
├───────────────────────────────────────────────────────┤
│    #1          5/5            8             0         │
│    PID         PC / size      ticks         exit code │
╰───────────────────────────────────────────────────────╯
```

Positions and size count instructions. The stored exit field starts at zero. Check `ps` to tell whether a zero means “finished happily” or “still going.” Write a PID as a decimal number from 1 through 65535, without the `#`. A valid number with no matching slot gives `@pfn`.

### ex

**Exit** · `ex pid`

```text
~$ go b
#1
~$ ex 1
1 => -15
~$ pi 1
#1 0/1 16 -15
~$ ex 1
@pde
```

`ex 1` queues TERM for process 1. It ends with `-15` at the scheduling boundary. The loop finished 16 ticks before we asked. The second request found the dead slot and got `@pde`.

### kl

**Kill** · `kl pid`

```text
~$ go b
#1
~$ kl 1
1 => -9
~$ pi 1
#1 0/1 16 -9
~$ kl 40
@pfn
```

`kl` queues KILL. It has priority over every other pending signal. The exit code `-9` is the same one you get with `^c` while a program waits for input. PID 40 has no entry here.

### sg

**Signal** · `sg number pid`

The signal comes first. The process number comes second.

| Number | Name | What it does |
| ---: | --- | --- |
| 9 | KILL | Ends the process with `-9`, just like `kl` |
| 15 | TERM | Ends it with `-15`, just like `ex` |
| 18 | CONT | Lets a stopped process run again |
| 19 | STOP | Pauses a runnable process and keeps its registers |

```text
~$ go b
#1
~$ sg 19 1
~$ ps
........................
#1 | T | *0 | 16
........................
~$ sg 18 1
~$ ps
........................
#1 | R | *0 | 32
........................
~$ sg 12 1
@sig
~$ kl 1
1 => -9
```

STOP and CONT succeed quietly. Look at `T` and `R` to see the change. The continued loop got a turn before the next `ps`, bringing it to 32 ticks. `12` isn’t on the list, so it gets `@sig`.

### on

**Restart** · `on`

```text
~$ mk D
+D
~$ cd D
D$ tc a
+a
D$ on
@rdy
~$ ls D
a
~$ ps
........................
@emp
........................
```

`on` checkpoints the write count, drops the process table, resets the session clock and opens the disk again. Success brings `@rdy` and a home prompt. If the disk won’t open, you get the recovery prompt. There’s no second fancy hello until a hardware startup.

### of

**Soft off** · `of`

```text
~$ of
@off
~$ ls
@onr
~$ on
@rdy
~$ wd
~
```

The board stays powered and the prompt still appears. Scheduling pauses. Empty lines stay quiet and anything other than a bare `on` gets `@onr`. Waking up starts a fresh session. Output pins can keep their previous levels.

## Assembly playground

Try these one at a time. Pick spare letters for the text and the program. With `s` and `b`, the rhythm is `ed s`, enter the lines, `^q`, `pg s b`, then `go b`. Reusing the same source letter? `^u` at the first editor prompt clears the old text before you type.

### Count down from three

```text
CC F 3
CC S F
AD S '0'
OO S
OO 10
DD F
IF F [1]
GG
```

Why two registers for one digit? We want to count with **3** and print **the character 3**. Those are different bytes. F keeps the counter. S gets a copy and adds the value of `'0'`, which is 48.

| Trip | F at the start | S after `AD` | `OO S` prints | F after `DD` | Does `IF` jump? |
| ---: | ---: | ---: | --- | ---: | --- |
| 1 | 3 | 51 | `3` | 2 | Yes, to position 1 |
| 2 | 2 | 50 | `2` | 1 | Yes, to position 1 |
| 3 | 1 | 49 | `1` | 0 | No, go on to `GG` |

The line `OO 10` ends each row. The line `IF F [1]` jumps back to `CC S F` while F still has something in it. Jumping to `[0]` would set F back to 3 every time.

```text
~$ go b
#1
#1 -> 3
#1 -> 2
#1 -> 1
~$ pi 1
#1 4/8 16 0
#1 ->
1 => 0
~$ pi 1
#1 8/8 20 0
~$ zn b
#2
#2 -> 3
#2 -> 2
#2 -> 1
2 => 0
~$ pi 2
#2 8/8 20 0
```

In the first run, all three digits have appeared by tick 16. The third line feed is still waiting at position 4. The end of the turn closes the output line for you. When `pi 1` gives the program its next turn, that pending line feed produces the little empty `#1 ->` row. Zen runs all 20 instructions together, so each digit meets its own line feed.

### Wait for me at the LED

```text
HI 13
II F
LO 13
GG
```

On an Uno, pin 13 drives the onboard LED. `HI` turns it on. The read gives you time to see it. Send `x` to let the program reach `LO`.

```text
~$ go b
#1
#1 <- x
1 => 0
~$ pi 1
#1 4/4 4 0
```

All four steps finished. F holds the byte you sent. If you send `^c` at the read, the program exits with `-9` before it reaches `LO`. To switch the LED back off, run these two lines as a program.

```text
LO 13
GG
```

### Get to 200

Try `PW F 200` and the assembler will object. A literal like `200` is too big for this instruction. We can make it in a register.

```text
CC F 9
CC S 127
AD S 73
PW F S
GG
```

This sets PWM duty 200 on pin 9. There’s no `OO` here, so you get a PID and a zero exit receipt. The pin keeps its setting. `PW F 0` with F set to 9 takes it back to zero.

For a quick analog experiment, take a reading from A0 and ask whether it’s above zero.

```text
AI F 0
ZQ F [4]
OO 'Y'
GG
OO 'N'
GG
```

A nonzero reading prints `Y` and exits at position 3. A zero reading prints `N` and exits at position 5. Both return zero. `AI F 14` reads the same input. A lone `OO F` would send just the low byte, which can be a rather surprising way to display a number between 0 and 1023.

> [!NOTE]
> Processes share the real pins. Reading sets a pin to input without a pull-up, so a floating input may wander. Finishing a program, sending a signal, using `of` or restarting with `on` leaves outputs as they were. Pin checks can catch a bad number, but the board can’t check your wiring.

### When the assembler objects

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

## All 34 instructions

### Registers and values

Imagine seven small boxes you can write in and one that always hands you a zero. The order here is also the numbering used inside an executable.

```text
╭──────────────────────────────────────────────────────────────╮
│ Each process starts here                                     │
├──────────────────────────────────────────────────────────────┤
│ Register     F     S     T     Q     C     X     H     O     │
│ Index        0     1     2     3     4     5     6     7     │
│ Value        0     0     0     0     0     0     0     0     │
│              └───────────── writable ────────────┘     fixed │
╰──────────────────────────────────────────────────────────────╯
```

Every writable register holds 16 bits. Any instruction that writes a register also remembers its **last result**, starting at zero. That’s the value `EQ` and friends check. Output, jumps and pin writes leave it alone.

Arithmetic treats the 16 bits as a signed number from −32768 to 32767. Results wrap around. Add one to 32767 and you get −32768. The last result follows the stored value. Even −32768 divided by −1 is worked out in a wider temporary and wraps to −32768 on the way back. Bitwise operations work on all 16 bits.

| In the tables | What to type | Examples |
| --- | --- | --- |
| `r` | A register. Use a writable one for destinations. | `F`, `S`, `H` |
| `v` | A register, a number from −127 to 127, or one quoted ASCII byte | `O`, `-5`, `0x7F`, `'A'`, `' '` |
| `t` | A jump target, relative or absolute | `-1`, `F`, `[3]`, `[S]` |

A literal number inside an instruction is called an *immediate*. Decimal `10`, octal `012` and hexadecimal `0xA` all mean ten. The leading zero selects octal, so `08` gets `@opr`. Ordinary numbers can take a sign. Character literals take exactly one byte with no backslash escapes. Use `10` for a line feed.

`O` is the letter O. `CC F O` clears F. `CC O F` gets `@opr`. That’s one letter worth checking twice.

### Writing source

Use uppercase names and one instruction per line. Separate the pieces with spaces or tabs. Commas stick to the word beside them. There are no labels, expressions or macros to expand.

- Blank lines and lines beginning with `;` or `#` produce no instruction. Leading whitespace is fine.
- Outside a character literal, `;` or `|` starts a trailing comment. `OO ';'` prints a semicolon.
- A listing prefix like `#07 |` or `07 |` is accepted. Its number never assigns a jump address.
- Carriage returns are ignored. A line can have 95 bytes and a single word can have 15. Listing numbers and comments take up room in the file.
- The whole source can be 758 bytes. A program can have up to 252 instructions if there’s space for the result.

### Control and jumps

The number in the first column is the base opcode in decimal. Use the two-letter name in your program.

| Base | Write | What it does |
| ---: | --- | --- |
| 0 | `GG` | Finish successfully with 0. |
| 1 | `NN` | Finish deliberately with −6. |
| 2 | `EZ` | Spend one tick and continue. |
| 3 | `IF r t` | Jump when r is nonzero. |
| 4 | `ZQ r t` | Jump when r is zero. |
| 5 | `EQ t` | Jump when the last result is zero. |
| 6 | `BQ t` | Jump when the last result is zero or positive. |
| 7 | `SQ t` | Jump when the last result is zero or negative. |
| 8 | `BT t` | Jump when the last result is positive. |
| 9 | `ST t` | Jump when the last result is negative. |
| 10 | `NE t` | Jump when the last result is nonzero. |
| 11 | `JU t` | Always jump. |

**Which zero are we checking?** Start with `CC F 7` and then `ZZ S`. F still holds 7 and the last result is 0. `IF F 2` would jump. `EQ 2` would also jump. `ZQ F 2` would keep going.

### Where a jump lands

Count the emitted instructions from zero. The current position is the program counter, or PC. For a relative jump, add the distance to the position of the jump itself.

```text
CC F 3
DD F
IF F -1
GG
```

```text
╭──────────────────────────────────────────────────────╮
│ Follow F through the loop                            │
├──────────────────────────────────────────────────────┤
│ 0    CC F 3      F starts at 3                       │
│ 1    DD F        F becomes 2, then 1, then 0    ◀──╮ │
│ 2    IF F -1     F still has something left? ──────╯ │
│ 3    GG          F is zero. All done.                │
╰──────────────────────────────────────────────────────╯
```

At position 2, `-1` brings us to 1. Change the third line to `IF F [1]` and you get the same result. This program finishes with code 0 after eight ticks and prints no bytes.

| Target at PC 6 | Destination |
| --- | --- |
| `3` | 9 |
| `-1` | 5 |
| `0` | 6, the jump itself |
| `F` with F holding 2 | 8 |
| `[3]` | 3 |
| `[F]` with F holding 2 | 2 |

Every branch accepts these forms. Brackets mean an absolute instruction index. A number inside them must be unsigned decimal from `[0]` through `[254]`. It still has to land inside the program. Register targets use the signed contents of the register.

A jump to the exact end of a program fails with `-3`. Reaching the same place by finishing the last instruction succeeds with `0`. Only a taken jump checks the destination against the program length. The encoding itself is always checked.

### Arithmetic and logic

| Base | Write | What ends up in r |
| ---: | --- | --- |
| 12 | `AD r v` | r plus v |
| 13 | `SB r v` | r minus v |
| 14 | `ML r v` | r multiplied by v |
| 15 | `DV r v` | Signed quotient, rounded toward zero |
| 16 | `MO r v` | Signed remainder after that division |
| 17 | `AN r v` | Bitwise AND of r and v |
| 18 | `OR r v` | Bitwise OR of r and v |
| 19 | `XR r v` | Bitwise exclusive OR of r and v |
| 20 | `NO r v` | All 16 bits of v flipped |
| 21 | `PP r` | r plus one |
| 22 | `DD r` | r minus one |
| 23 | `ZZ r` | Zero |
| 24 | `CC r v` | A copy of v |

Start F at −5. `DV F 2` gives −2. Start again at −5 and `MO F 2` gives −1. A zero divisor ends the process with `-4` for division or `-5` for remainder. For `NO F S`, the value being flipped comes from S. Whatever was in F is replaced.

### The terminal

| Base | Write | What happens |
| ---: | --- | --- |
| 25 | `II r` | Wait for a byte and put it in r. |
| 26 | `OO v` | Print the low byte of v. |
| 29 | `RX r` | Receive a byte, just like `II`. |
| 30 | `TX v` | Send a byte, just like `OO`. |

All four use the [same terminal](#one-byte-at-a-time). `II` and `RX` update the last result. `OO` and `TX` leave it alone. Consecutive output bytes from a process share one prefix until a line feed, input request, end of a turn, exit or panic closes the line.

### The pins

| Base | Write | What happens |
| ---: | --- | --- |
| 27 | `HI v` | Make pin v an output and set it high. |
| 28 | `LO v` | Make pin v an output and set it low. |
| 31 | `DI r v` | Make digital pin v an input and read 0 or 1 into r. |
| 32 | `AI r v` | Read analog channel or pin v into r. |
| 33 | `PW r v` | Use the pin number in r and set its PWM duty to v. |

`DI` and `AI` write a register. `PW` reads both operands. Check the [pin table](#what-fits-on-the-board) if you get `-8`. Digital pins 0 and 1 belong to serial. Analog channel 0 is A0. A valid PWM pin with an out-of-range duty gives `-11`.

### Reading the binary

Three bytes buy one instruction. The first is the encoded opcode. The next two hold the operands in order. A one-operand instruction uses the first of those two bytes. Unused positions must be zero.

| What the last operand means | Add to the base | Store for the value |
| --- | ---: | --- |
| Register, relative register jump, or no immediate | 0 | Register index where needed |
| Ordinary number or relative numeric jump | 100 | Number plus 127 |
| Absolute jump through a register | 150 | Register index |
| Absolute jump to a number | 200 | The number itself |

For `OO 'n'`, start with 26 and add 100. That gives 126, or `7E` in hex. The letter n is 110. Add 127 and you get 237, or `ED`. Finish with one unused zero. There’s the first instruction from [the question program](#a-program-with-a-question).

| Source | Decimal bytes | Hex bytes |
| --- | --- | --- |
| `GG` | 0 0 0 | `00 00 00` |
| `CC F 3` | 124 0 130 | `7C 00 82` |
| `JU 3` | 111 130 0 | `6F 82 00` |
| `JU -1` | 111 126 0 | `6F 7E 00` |
| `JU [3]` | 211 3 0 | `D3 03 00` |
| `JU [F]` | 161 0 0 | `A1 00 00` |
| `ZQ F [0]` | 204 0 0 | `CC 00 00` |
| `II F` | 25 0 0 | `19 00 00` |
| `OO 'n'` | 126 237 0 | `7E ED 00` |

```text
╭──────────────────────────────────────────────────────────╮
│ Five instructions inside b                               │
├──────────────────────────────────────────────────────────┤
│ 7E ED 00    19 00 00    CC 00 00    7E F8 00    00 00 00 │
│ OO 'n'      II F        ZQ F [0]    OO 'y'      GG       │
╰──────────────────────────────────────────────────────────╯
```

There’s no executable header, source map or terminator. The file length gives you the instruction count. `FF` is reserved on disk. A process can still read byte 255, store it in a register and print it.

The decoder checks each instruction as it runs. A good first instruction tells you nothing about the next one. Use binaries you understand, especially when real pins are involved.

## Processes

There are eight slots. A process gets its own registers, last result, position, tick count, PID, pending signal and exit code. The program itself stays in EEPROM. Two processes running the same file can be at completely different points in it.

PIDs go from 1 to 65535, then wrap around, skipping numbers still in the table. A new launch takes the first unused or dead slot it finds. If you want the details of a finished process, ask `pi` before starting another one.

### Whose turn is it?

An ordinary turn, also called a quantum, is up to **16 completed instructions**. Additions are quick. Waiting for you to type a byte could take all afternoon. They each count as one when they finish.

```text
╭──────────────────────────────────────────────────────────╮
│ Two copies of JU 0                                       │
├──────────────────────────────────────────────────────────┤
│ Shell line       Who runs next?         Ticks on return  │
│ go b             ◆ New process 1        #1  16           │
│ go b             ◆ New process 2        #1  16    #2  16 │
│ Enter            ◆ Process 1            #1  32    #2  16 │
│ sg 19 1          ◇ Pause 1, run 2       #1  32    #2  32 │
│ sg 18 1          ◆ Resume 1, run 1      #1  48    #2  32 │
╰──────────────────────────────────────────────────────────╯
```

For each scheduling pass, Ostrica delivers pending signals, then looks for a runnable slot after the last one used. The search wraps around. A successful `go` or `zn` gives the new process its turn immediately and uses up that pass.

| What just happened | Will another ordinary turn run? |
| --- | --- |
| A shell command, a blank line or a command with bad arguments | Yes, if there’s a runnable process. |
| A launch failed | Yes, under the same rule. |
| A successful launch | The launched process already got this turn. |
| An invalid serial byte or a line that overflowed | No. The shell rejected the line before dispatch. |
| You’re typing at the shell or using the editor | The scheduler waits. Leaving the editor finishes the shell command. |
| A process asked for a byte | Only that process gets the terminal until the read finishes or you kill it. |
| Soft off or recovery | Scheduling is paused. |
| `on` or `ns` | The old process table is discarded. |

This is cooperative scheduling. There’s no background thread advancing a loop while you’re away. If the prompt comes back and you want to give a program more time, press Enter.

### Why can’t I change this file?

```text
~$ go b
#1
~$ sg 19 1
~$ rm b
@fbu
~$ cp b c
=c
~$ kl 1
1 => -9
~$ rm b
-b
```

Our loop is paused, but it still needs `b` to be there when it wakes up. `rm`, `mv`, an editor save, a new assembly into that name and a rename of the containing folder all respect that lock. You can read the executable or make a copy. Once the last process using `b` has ended, the lock goes away.

Each slot holds one pending signal. KILL stays put. Only KILL can replace TERM. Otherwise the most recent request wins. Pausing an already stopped process or continuing a runnable one is harmless. You can only issue shell signals when the shell has the terminal.

### What did it return?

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

## Inside EEPROM

Let’s read a disk with our own eyes. All you need are the outputs of `df` and `ds`. Each bar in `ds` separates four-byte pages. A row holds four pages. The address on the left counts bytes in hexadecimal. `df` counts pages in decimal.

```text
╭──────────────────────────────────────────────────────────────────╮
│ One kilobyte from end to end                                     │
├──────────────────────────────────────────────────────────────────┤
│ Pages        0–1           2–254                      255        │
│ Bytes        0000          0008                       03FC       │
│              ◈ Metadata    ◆ 253 file pages           ◇ Reserved │
│              8 bytes       1,012 bytes                4 bytes    │
╰──────────────────────────────────────────────────────────────────╯
```

| Address in hex | What you’re looking at |
| --- | --- |
| `0000`–`0001` | The magic number, two bytes in order, `04 03` |
| `0002` | The write reservation in units of 500 |
| `0003`–`0007` | The five empty-folder slots |
| `0008`–`03FB` | Data pages for file headers and contents |
| `03FC`–`03FF` | Reserved page. All four bytes must stay `FF`. |

A freshly initialized disk begins like this.

```text
~$ ds
........................
0000: 04 03 00 7E | FF FF FF FF | FF FF FF FF | FF FF FF FF
```

Read across the first eight bytes. `04 03` identifies the format. `00` means no writes have been reserved. `7E` is the character `~`, sitting in the first empty-folder slot. The next four slots are `FF`, ready for names.

### Find Egg Bacon in the dump

Here’s the disk we made for [`df`](#df). These are the only three commands that changed it.

```text
mk D
mk B
ed D/a "Egg Bacon"
```

```text
~$ ds
........................
0000: 04 03 01 7E | 42 FF FF FF | 44 61 45 67 | FF 67 20 42
0010: FF 61 63 6F | FF 6E FF FF | FF FF FF FF | FF FF FF FF
```

Start at address `0000` and read the first two groups.

```text
╭─────────────────────────────────────────────────────────╮
│ Eight bytes of metadata                                 │
├─────────────────────────────────────────────────────────┤
│ Address    00    01    02    03    04    05    06    07 │
│ Value      04    03    01    7E    42    FF    FF    FF │
│            └ magic ┘   ×500  ◆ ~   ◆ B   ◇     ◇     ◇  │
╰─────────────────────────────────────────────────────────╯
```

We have a valid signature and a reservation up to 500 writes. Home and B are empty. D has left the stack. Its name is about to turn up in a file header.

`df` gave us `(D/a) | 2`. Start at page 2, which is `2 × 4 = 8` bytes from the beginning. That lands us halfway across the first dump row.

```text
╭───────────────────────────────────────────────────────╮
│ D/a occupies four consecutive pages                   │
├───────────────────────────────────────────────────────┤
│ Page    Offset    Raw bytes        Read it as         │
│   2     0008      44 61 45 67      ◆ D/a    E   g     │
│   3     000C      FF 67 20 42      ◈        g   ␠   B │
│   4     0010      FF 61 63 6F      ◈        a   c   o │
│   5     0014      FF 6E FF FF      ◈        n   ◇   ◇ │
╰───────────────────────────────────────────────────────╯
```

**◆** File header · **◈** Continuation · **◇** Padding · **␠** A real space

- The first two bytes, `44 61`, spell D and a. The next two, `45 67`, give us **Eg**.
- A leading `FF` followed by a used byte continues the same file. Drop that marker and read `67 20 42` as **g**, space, **B**.
- `61 63 6F` gives us **aco**. The next page adds **n** and two padding bytes.
- The following page is entirely `FF`. It’s free.

Put the nine payload bytes together and you have **Egg Bacon**. There’s no extra line feed because we used inline `ed`. A saved editor line would add `0A` after the n.

### Now take it out

```text
~$ rm D/a
-a
~$ ds
........................
0000: 04 03 01 7E | 42 FF FF FF | FF FF FF FF | FF FF FF FF
0010: FF FF FF FF | FF FF FF FF | FF FF FF FF | FF FF FF FF
```

The same four pages are free again. D had one file and now has none, so D itself is gone. B and home are still in their two slots. The reservation byte is still `01`. We haven’t used up that group of writes.

### A second disk from the Uno

Here’s a larger example from an earlier board session. The source `A/a` occupies 14 pages. There are two copies of the executable, eight pages each. These selected rows come from the captured EEPROM image.

```text
╭───────────────────────────────────────────────────────────────────╮
│ Where the three files begin                                       │
├───────────────────────────────────────────────────────────────────┤
│ Page       0       2          16         24        32        255  │
│ Address    0000    0008       0040       0060      0080      03FC │
│            ◈       ◆ A/a      ◆ ~/b      ◆ A/b     ◇ free    ◇    │
╰───────────────────────────────────────────────────────────────────╯
```

```text
0000: 04 03 02 FF | FF FF FF FF | 41 61 5A 5A | FF 20 46 0A
0040: 7E 62 17 00 | FF 00 17 01 | FF 00 7E ED | FF 00 19 01
0050: FF 00 CC 01 | FF 02 7E F8 | FF 00 00 00 | FF 00 FF FF
0060: 41 62 17 00 | FF 00 17 01 | FF 00 7E ED | FF 00 19 01
```

The reservation is `02`, or 1,000. All five empty-folder slots are free. The header `41 61` says `A/a`. Skip the continuation marker and the first line reads `5A 5A 20 46 0A`, or `ZZ F` followed by a line feed.

Now compare `0040` and `0060`. Only the folder letter changes. Strip the first two bytes and the continuation markers from either copy. The first six content bytes are `17 00 00 17 01 00`. Base opcode `17` in hex is 23 in decimal. That’s `ZZ F` followed by `ZZ S`. You can read the program straight off the disk.

### How many pages will I need?

An empty `~/a` takes a whole page, `7E 61 FF FF`. A one-letter note containing A would be `7E 61 41 FF`. The header gives you two data bytes. Each extra page holds three more.

| Payload length | Pages needed | Why |
| ---: | ---: | --- |
| 0–2 bytes | 1 | Header and up to two bytes |
| 3–5 bytes | 2 | One continuation |
| 9 bytes | 4 | Two in the header, then three, three and one |
| 756 bytes | 253 | The biggest whole program, 252 instructions |
| 758 bytes | 253 | The biggest single file |

For a longer file, take two bytes off its length, divide by three, round up and add the header page. Working the other way, a free run of `n` pages can hold `3n − 1` bytes when `n` is at least one. A source and a separate binary both need room on disk.

`00` is ordinary data. `FF` is reserved for empty space, padding and continuation markers. A header or a completely erased page ends the preceding record, as does the end of the data area. There’s no extra length field or file-type byte.

### Plenty free, still won’t fit

```text
╭────────────────────────────────────────────╮
│ Six free pages in two pieces               │
├────────────────────────────────────────────┤
│ ◆ ◆ ◇ ◇ ◇ ◆ ◆ ◇ ◇ ◇ ◆ ◆                    │
│     └─3─┘     └─3─┘                        │
╰────────────────────────────────────────────╯
```

**◆** In use · **◇** Available

Imagine that’s all the free space left. `fre` is 6, `max` is 3. Our nine-byte note needs four pages together, so we get `@frg`. A new file that needs seven pages would get `@sfu`. Moving a file to a different folder changes its name bytes and leaves it on the same pages.

Ostrica looks for the first free stretch long enough. A replacement can shrink where it sits, or grow into empty pages right after it. Otherwise it needs a separate stretch to write the replacement before erasing the original. Old trailing pages are cleared when a file shrinks. There’s no automatic compaction.

> [!WARNING]
> Changes happen one byte at a time. If power goes away halfway through a save, move or erase, the next boot may see a partial record, a duplicate, a missing file or even a damaged file that still looks valid. Keep another copy of important work off the board. There’s no journal, content checksum or automatic rollback.

### The write counter

The driver compares each byte before writing it. Reading the disk costs no writes. Saving the same contents in place can leave every byte untouched. Changing a used byte back to `FF` still counts.

The counter at `0002` buys groups of 500 in advance. On the first tracked change Ostrica stores `01` there. Inside the same session it tracks the changes one by one. After a restart it picks up at the end of the saved group, even if you only used one write. That can add up to 499 unused writes each time a partially used reservation is left behind.

| Stored byte | Upper bound on restart | What to expect |
| --- | ---: | --- |
| `00` | 0 | Fresh logical count |
| `01` | 500 | First reservation |
| `02` | 1,000 | Second reservation |
| `A0` | 80,000 | `@ewr` wear warning |
| `C8` | 100,000 | `@ege` and a halt |

During a session the warning and halt follow the running count. On boot the stored bound takes over. The counter cell’s own updates and formatting writes are excluded. `wc` shows the running count rounded down to hundreds. It’s a software total across the disk. It can’t tell you how much life is left in an individual cell, and `ns` can’t undo physical wear.

## Recovery

A disk full of `FF` is easy to recognize. Ostrica initializes it automatically. If there’s anything else on the chip, Ostrica looks for the signature, checks the counter, checks the five packed folder slots and walks the data pages. The last page has to be empty. An 88-byte checklist tracks the 702 possible folder and file pairs during the scan. File names must be unique within each folder. Padding has to make sense. A folder on the empty stack can’t also have files.

If a structural check fails, you get a shorter menu and the disk stays available for inspection. This example starts with an EEPROM full of zeroes.

```text
𝒽ℯ𝓁𝓁ℴ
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
# df
........................
eep   | 1024
sig   | 00 00
........................
# ls
@saf
# on
#
```

`eep` is the disk size in bytes. `sig` shows the two actual bytes at the beginning. Even `04 03` can lead here if something farther along is wrong. `hl` and `vr` still work. `ls` needs a mounted disk and gets `@saf`.

1. Look at `df`. If the contents might matter, capture **all 64 rows** of `ds` outside the board.
2. Use `on` to try opening the disk again. A successful mount takes you home. `of` leaves the shell waiting for `on`.
3. Only use `ns` when you’re ready to lose the contents. It invalidates the first signature byte, clears the disk, sets up home and writes the signature back last.

The dump is a record you can inspect or keep. There’s no shell command to import it or automatically reconstruct a damaged file.

### When the board stops answering

A failed program usually leaves you at `$`. A disk that won’t mount leaves you at `#`. A kernel panic prints a status followed by 24 exclamation marks, flushes serial and halts.

```text
@ege
!!!!!!!!!!!!!!!!!!!!!!!!
```

`@ege` means the logical write limit was reached. `@tke` guards the global scheduling count and each process’s completed instructions. `@mse` guards the clock against going backwards or running out of range. The time and tick guards use `0xFFFFF000`. The chip’s millisecond counter gets there after about 49.7 days from a hardware reset.

A halted kernel can’t read `on` or `ns`. Resetting the board restarts the hardware clock. A stored wear reservation at the halt threshold survives a reset, so that case can require backing up and recovering the EEPROM externally.

## Messages

The three letters after `@` are Ostrica talking to you. A number after `=>` is [a program’s exit code](#what-did-it-return). Most successful commands print their result and skip the extra “OK”.

### Shell and input

| Code | What it means | What to try |
| --- | --- | --- |
| `@rdy` | A restart or format succeeded. | You’re home. |
| `@off` | The session is suspended. | Send `on` to restart. |
| `@onr` | Only `on` works while suspended. | Send it by itself. |
| `@emp` | Empty listing, editor view or history in that direction | Check the folder with `wd` or the editor view with `^o`. |
| `@unk` | Unknown command or help target | Try `hl` and check the case. |
| `@mis` | Missing argument | `pg` needs two file names. |
| `@ext` | Extra argument | `vr` takes none. |
| `@arg` | Bad argument, PID, quote or input value | Check the current prompt. A waiting program accepts one byte. |
| `@saf` | That command needs a working disk. | Use `hl` at the recovery prompt. |
| `@buf` | A line, file, work area or binary exceeded its limit. | Check [the limits](#limits-at-a-glance). |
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

## Inside the sketch

The repository starts with [README.md](README.md) and [ostrica/](ostrica/). The folder name and the sketch name are both lowercase. Everything below `src` travels with the sketch.

```text
╭──────────────────────────────────────────────────────────╮
│ What’s in the ZIP                                        │
├──────────────────────────────────────────────────────────┤
│ README.md                                                │
│ ostrica/                                                 │
│   ├─ ostrica.ino       setup and loop                    │
│   ├─ ostrica.h         initialize and run                │
│   ├─ ostrica.cpp       serial startup and shell handoff  │
│   ╰─ src/                                                │
│        ├─ commands/    one .cpp for each of the 29 names │
│        ╰─ shared .cpp and .h files listed below          │
╰──────────────────────────────────────────────────────────╯
```

Looking for a command? The name on the terminal is the filename. Open [cd.cpp](ostrica/src/commands/cd.cpp) to follow a folder change or [pg.cpp](ostrica/src/commands/pg.cpp) to follow a program from text to bytes.

[hl.cpp](ostrica/src/commands/hl.cpp) · [vr.cpp](ostrica/src/commands/vr.cpp) · [ut.cpp](ostrica/src/commands/ut.cpp) · [wc.cpp](ostrica/src/commands/wc.cpp) · [wd.cpp](ostrica/src/commands/wd.cpp) · [cd.cpp](ostrica/src/commands/cd.cpp)  
[ls.cpp](ostrica/src/commands/ls.cpp) · [mk.cpp](ostrica/src/commands/mk.cpp) · [tc.cpp](ostrica/src/commands/tc.cpp) · [ed.cpp](ostrica/src/commands/ed.cpp) · [ct.cpp](ostrica/src/commands/ct.cpp) · [le.cpp](ostrica/src/commands/le.cpp)  
[mv.cpp](ostrica/src/commands/mv.cpp) · [cp.cpp](ostrica/src/commands/cp.cpp) · [rm.cpp](ostrica/src/commands/rm.cpp) · [ec.cpp](ostrica/src/commands/ec.cpp) · [df.cpp](ostrica/src/commands/df.cpp) · [ds.cpp](ostrica/src/commands/ds.cpp)  
[ns.cpp](ostrica/src/commands/ns.cpp) · [pg.cpp](ostrica/src/commands/pg.cpp) · [go.cpp](ostrica/src/commands/go.cpp) · [zn.cpp](ostrica/src/commands/zn.cpp) · [ps.cpp](ostrica/src/commands/ps.cpp) · [pi.cpp](ostrica/src/commands/pi.cpp)  
[ex.cpp](ostrica/src/commands/ex.cpp) · [kl.cpp](ostrica/src/commands/kl.cpp) · [sg.cpp](ostrica/src/commands/sg.cpp) · [on.cpp](ostrica/src/commands/on.cpp) · [of.cpp](ostrica/src/commands/of.cpp)

### Where to make a change

| If you’re working on… | Start here |
| --- | --- |
| Setup and loop | [ostrica.ino](ostrica/ostrica.ino), [ostrica.h](ostrica/ostrica.h), [ostrica.cpp](ostrica/ostrica.cpp) |
| The prompt, restart, soft off and recovery | [shell.cpp](ostrica/src/shell.cpp), [safe.cpp](ostrica/src/safe.cpp) |
| A command’s arguments, help entry or access in recovery | [franca.cpp](ostrica/src/franca.cpp), [franca.h](ostrica/src/franca.h), [commands.h](ostrica/src/commands.h) |
| Status spellings, signed VM exits and receipts | [errors.cpp](ostrica/src/errors.cpp), [errors.h](ostrica/src/errors.h), [franca.cpp](ostrica/src/franca.cpp) |
| Terminal input, formatting and file previews | [io.cpp](ostrica/src/io.cpp), [view.cpp](ostrica/src/view.cpp) |
| The current directory, its parent and all path spellings | [paths.cpp](ostrica/src/paths.cpp) |
| File operations, empty folders and disk checks | [storage.cpp](ostrica/src/storage.cpp), [pages.cpp](ostrica/src/pages.cpp) |
| EEPROM writes, time and the pins | [driver.cpp](ostrica/src/driver.cpp), [clock.cpp](ostrica/src/clock.cpp) |
| Editing, undo and the shared work area | [editor.cpp](ostrica/src/editor.cpp), [workspace.cpp](ostrica/src/workspace.cpp) |
| Source parsing, instruction forms and decoding | [assembler.cpp](ostrica/src/assembler.cpp), [isa.cpp](ostrica/src/isa.cpp) |
| Launching, scheduling, signals and process I/O | [jobs.cpp](ostrica/src/jobs.cpp), [kernel.cpp](ostrica/src/kernel.cpp), [console.cpp](ostrica/src/console.cpp) |
| Executing a single instruction | [vm.cpp](ostrica/src/vm.cpp) |
| Limits, byte checks and number parsing | [config.h](ostrica/src/config.h), [utility.cpp](ostrica/src/utility.cpp) |

All of this lives under `ostrica`. Each command takes `const franca::Args&` and returns a `Status`. The registry in `franca.cpp` keeps the two-letter spelling, argument limits, policy and handler together. Help reads that same list. A text command keeps its last argument together, including spaces. A successful launch uses the current scheduling pass. The seven recovery entries are marked there too.

To add a command, give it a file in `src/commands/`, declare its function in `commands.h` and add a row in `franca.cpp`. A simple command can return a status directly. A file command can use `franca::receipt` to print the operation and name on success. `errors.cpp` handles the `@` and the three letters. There’s no second command switch to update.

The storage layer works with a parent and a name. `paths::resolve` turns a shell spelling into that pair and checks the parent. `paths::open` also finds the file and its page range. The editor, assembler and copy operation take turns using one 758-byte work area. Instruction fetches read the executable straight from EEPROM. Constant labels and command and instruction tables live in flash. There’s no heap allocation for a file or a process.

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

### Limits at a glance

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

**One last thing to try.** Save a note, unplug the Uno and come back tomorrow. `ct a` will still remember breakfast.
