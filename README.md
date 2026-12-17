# Ostrica

**A letter for a file. Two for a command. A whole computer on your desk.**

Ostrica is a little operating system for the Arduino Uno R3. Plug it in, write a note and unplug it. When you come back tomorrow, your note will be right where you left it.

You can write a program the same way. Give it another letter, run it and see what it has to say.

[Get started](#get-started) · [What about the toast?](#what-about-the-toast) · [Come back tomorrow](#come-back-tomorrow) · [A little program](#a-little-program) · [Keep it to yourself](#keep-it-to-yourself) · [Read on](#read-on)

## Get started

Keep the [ostrica folder](ostrica/) together and upload [ostrica.ino](ostrica/ostrica.ino). Open a serial terminal at **115200 baud** and send one line at a time.

```text
𝒽ℯ𝓁𝓁ℴ
~$
```

The little wave means you’re home. Type `ls` to see what’s there. We’ll use `a` for a breakfast order and save `s` and `b` for later. If one of those letters is taken, pick another lowercase letter.

> [!NOTE]
> Just a `#`? You’re in [safe mode](docs/recovery.md). Your files may be fine. A locked disk starts here too.

## What about the toast?

Type `ed a`. The editor numbers the lines for you, starting at zero. Give it two things to remember.

```text
~$ ed a
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | Eggs
#01 | Toast
```

Just eggs, please. Type `^z` to take the last line off the order.

```text
#02 | ^z
-
```

On second thought, toast too. Bring it back with `^y` and save with `^q`.

```text
#01 | ^y
#01 | Toast
#02 | ^q
+a
........................
```

`+a` means it’s saved. That second `Toast` is the editor showing you the line it put back.

> [!TIP]
> Type the two characters `^` and `y`, then press Enter. The same goes for the other shortcuts.

## Come back tomorrow

Or give Ostrica a fresh start right now with `on`. Let’s read the order.

```text
~$ on
@rdy
~$ ct b
@fnf
```

File not found. Did the restart eat breakfast?

```text
~$ ct a
"""
Eggs
Toast
"""
```

There it is. We saved it under `a`. That leaves `b` free for something else.

## A little program

Open a spare file with `ed s`. This time, give the editor these four lines and save with `^q`.

```text
OO 'H'
OO 'i'
OO 10
GG
```

`pg s b` turns the text in `s` into a program called `b`. Run it with `go b`.

```text
~$ pg s b
+b
~$ go b
#1
#1 -> Hi
1 => 0
```

Program number one said hi and finished happily. The original is still in `s`. To change the greeting, open `ed s`, clear it with `^u` and write your own. Save, run `pg s b` again, then `go b`.

## Keep it to yourself

Suppose you’re taking the board home. You can lock the whole disk with `pw`. Next time, `ul` lets you work while the disk stays locked. You’ll still type `ct a` to read your order.

You can also give the disk its own two-digit number, called a *salt*. Pick `37` and you’ll need it after a restart. The number alone leaves the files readable.

> [!IMPORTANT]
> Run `pw` only once on a plain disk. A second lock can cost you your files. [See how to use the lock and the salt together](docs/memory.md) before trying it.

## Read on

**At the prompt** · [Commands](docs/commands.md) · [An example for each one](docs/examples.md) · [Whole sessions](docs/sessions.md) · [Files and the editor](docs/files.md)

**Write a program** · [Programs to try](docs/programs.md) · [Watch them run](docs/runs.md) · [Instructions](docs/isa.md) · [Which pin is which?](docs/pins.md)

**Find your way back** · [Messages and program errors](docs/errors.md) · [Safe mode and kernel panics](docs/recovery.md)

Ostrica is designed for **32 KB of program memory, 2 KB of RAM and 1 KB of storage**. Curious how it all fits? [Follow a file](docs/disk.md), [watch two programs take turns](docs/kernel.md) or [look inside the sketch](docs/inside.md). The [technical references](docs/references.md) are there when you need them.
