# Try every command

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Wondering what `ed` does with a pair of quotes? Or why `ls` gives you a different list after `cd`? Pick a command below. Each example starts on its own. An empty prompt in the middle of a session means we pressed Enter.

> [!TIP]
> Keep the examples in another tab alongside the [command list](commands.md). If you’d rather see how everything fits together, try [a whole shell session](sessions.md).

[Basics](#basics) · [Files and text](#files-and-text) · [The disk](#the-disk) · [Programs and signals](#programs-and-signals) · [Power](#power) · [Locks and salts](#locks-and-salts)

## Basics

[`hl`](#hl) · [`vr`](#vr) · [`ut`](#ut) · [`wc`](#wc)

### hl

**Help** · `hl` or `hl command`

`hl` lists what you can run at this prompt. Ask for one name and you get its position in that same list. Zen keeps its number even when you skip the other 33.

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
2.0.0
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

That little `~` means “about”. The display rounds down to hundreds. The board remembers a reservation in groups of 500, and a restart picks up at the end of the reserved group. That’s why a single empty file can appear to cost 500 writes after `on`. [Read the counter byte](disk.md#the-write-counter) to see where that number came from.

## Files and text

[`wd`](#wd) · [`cd`](#cd) · [`ls`](#ls) · [`mk`](#mk) · [`tc`](#tc) · [`ed`](#ed) · [`ct`](#ct) · [`le`](#le) · [`mv`](#mv) · [`cp`](#cp) · [`rm`](#rm) · [`ec`](#ec)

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

`D` and `/D` create the same folder, wherever you’re standing. `@dex` means the name is taken. `@arg` asks for a folder name. If `@gfu` turns up even though `df` has plenty of room, check the [five empty folders](files.md#the-five-empty-folders).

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

Omit the text to enter [the editor](files.md#the-editor). Interactive editing checks for text and gives `@txt` on a binary. An inline replacement can overwrite a binary, so double-check the letter. Either form respects the `@fbu` lock on a program that’s still in use.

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
2.0.0
```

`ec` prints the rest of the line. Interior spaces and quotes survive. The command by itself prints a blank line. Seeing every key twice as you type? Turn off local echo in your terminal.

## The disk

[`df`](#df) · [`ds`](#ds) · [`ns`](#ns)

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

The page numbers are decimal. A gap between `max` and `fre` means your free space is split into pieces. In recovery you’ll see `eep` and `sig` instead. We’ll [read the same file byte by byte](disk.md#inside-storage) in a moment.

### ds

**Dump storage** · `ds [password] [salt]`

Here are the first two rows from the same disk.

```text
~$ ds
........................
0000: 04 02 01 7E | 42 FF FF FF | 44 61 45 67 | FF 67 20 42
0010: FF 61 63 6F | FF 6E FF FF | FF FF FF FF | FF FF FF FF
```

The full output has 64 rows, ending at `03F0` and another line of dots. Each row starts with a hexadecimal byte address and contains four groups of four bytes. You get the metadata, the free space and the reserved page too. You can run `ds` in recovery and save the output without changing a byte.

Now suppose you locked a note with `pw EggBac42` and kept the default salt. Enter `ds EggBac42` to see the first row in plaintext. The board masks the password.

```text
# ds ********
........................
0000: 04 02 01 FF | FF FF FF FF | 7E 61 41 70 | FF 70 6C 65
```

For a custom salt use `ds EggBac42 37`. [Compare raw and readable rows from the same disk](memory.md#three-ways-to-use-ds).

### ns

**New system** · `ns [salt]`

> [!CAUTION]
> This command erases all files, stops all processes and resets the logical write counter. It runs immediately in both shells. Capture anything you want to keep first.

```text
~$ ns
@rdy
~$ ls
@emp
~$ ls /
~
~$ ns 00
@zer
~$ ns 01
@rdy
~$ on
# ok 01
@rdy
```

A bare `ns` chooses 42. A single digit needs a leading zero. `00` is reserved, so that attempt leaves the disk alone. After `ns 01` the new disk works immediately. The next boot needs `ok 01`.

`@rdy` means the fresh disk passed its checks. The prompt is back home, uptime starts over and the only folder is `~`. To restart with your files intact, use [`on`](#on).

## Programs and signals

[`pg`](#pg) · [`go`](#go) · [`zn`](#zn) · [`ps`](#ps) · [`pi`](#pi) · [`ex`](#ex) · [`kl`](#kl) · [`sg`](#sg)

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

The short `pg s` is missing a destination. `go D/s` tried to run plain text. If the assembler shows a row of carets, [look at the line above them](errors.md#when-the-assembler-objects).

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

Here’s [the countdown](programs.md#count-down-from-three) running in one go.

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

Notice the second copy got another turn while we looked at the list. The [scheduler](kernel.md#processes) runs after the report.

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

![The reply #1 5/5 8 0 means PID 1, position 5 of 5, eight completed instructions and exit code 0. An empty reply made the program repeat positions 0 to 2.](../images/process.png)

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

## Power

[`on`](#on) · [`of`](#of)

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

`on` always goes on a line by itself. It starts a fresh session, keeping your files and forgetting any locked session key. `@rdy` means you’re home. At `#`, use [the right command for your disk](memory.md#which-state-am-i-in).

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

If you were using `ul`, the key is gone and the waiting prompt changes to `#`. The board stays powered and the prompt still appears. Scheduling pauses. Empty lines stay quiet and anything other than a bare `on` gets `@onr`. Waking up starts a fresh session. Output pins can keep their previous levels.

## Locks and salts

[Try the whole sequence](memory.md) if this is your first time. The board prints stars for the password. We type `EggBac42` wherever you see eight stars in a successful command.

[`pw`](#pw) · [`ul`](#ul) · [`jb`](#jb) · [`ok`](#ok) · [`sm`](#sm)

### pw

**Password** · `pw <password>`

On a plain disk with `ed a Apple` already saved, try `short3`, `qwertyui`, `lemon@42` and finally `EggBac42` as the password. Only the last one passes all three checks.

```text
~$ pw ******
@len
~$ pw ********
@mix
~$ pw ********
@aln
~$ pw ********
@lck
# df
........................
eep   | 1024
sig   | 06 BD
........................
```

`@lck` means the lock is in place. The password itself isn’t saved. The two bytes shown by `df` are now encrypted too.

> [!IMPORTANT]
> Stop after `@lck`. A second `pw` can leave you with an unreadable disk. Use `ul` to work or `jb` to remove the lock.

### ul

**Use locked** · `ul <password> [salt]`

This disk started with `ns 37`. We wrote a note and ran `pw EggBac42`. Try `ul EggBac42`, then `ul EggBac42 37`.

```text
# ul ********
@key
# ul ******** 37
@lmo
~$ ct a
"""
Egg Bacon
"""
~$ ed a Toast
+a
~$ on
#
```

Only the copy in RAM was readable. The board saved Toast in encrypted form. To see Toast after `on`, repeat `ul EggBac42 37`.

### jb

**Jailbreak** · `jb <password> [salt]`

Start again from the original locked note. Type `jb EggBac42 37`.

```text
# jb ******** 37
@dec
~$ ct a
"""
Egg Bacon
"""
~$ on
# ok 37
@rdy
```

After `@dec`, the disk itself is readable. Its salt is still 37. That’s why `ok 37` works after the restart.

### ok

**Open a plaintext disk** · `ok <salt>`

Here the disk is plain, has salt 37 and holds a single file.

```text
~$ on
# ok 42
@nom
# ok 37
@rdy
~$ ls
a
```

`@nom` means the physical digits didn’t match. For an encrypted disk use `ul` or `jb`.

### sm

**Salt memory** · `sm [salt]`

Start with a plaintext note. Give the disk a new salt, reopen it and return to the default.

```text
~$ sm 8
@slt
~$ sm 89
@set
~$ on
# ok 89
@rdy
~$ sm
@set
~$ on
@rdy
~$ ct a
"""
Apple
"""
```

The filename and contents survived both changes. `sm` always writes the physical header, even in a locked session. Use `jb` first if you used `pw`.
