# Whole shell sessions

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Here’s what it looks like to sit down with Ostrica. Each example starts independently. Type only what follows the prompt. When the board prints `********`, the password we entered was `EggBac42`.

> [!IMPORTANT]
> Use spare files. The last session starts by formatting a spare disk. You can read along without running `ns`.

[Read the terminal](#read-the-terminal) · [Leave a note for later](#leave-a-note-for-later) · [Soft off](#put-it-down-for-a-minute) · [Take the board home locked](#take-the-board-home-locked) · [Change the salt and lock it again](#change-the-salt-and-lock-it-again)

## Read the terminal

The quickest way to tell who’s listening is to look at the left edge.

![Four real prompts and replies. The shell opens an editor, the editor takes a line, a running program asks for a byte and the safe shell lists its commands.](../images/prompts.png)

`D$` means you’re in folder `D`. `/$` puts you at the folder list. `~$` is home. When you type `cd D` and all you get back is `D$`, that’s the answer.

| You see | How to read it |
| --- | --- |
| `#01 \| hl` | First entry in the help list. Help counts from one. |
| `#00 \| OO F` | First line of a file. The editor counts from zero. |
| `#1` | The board just started process 1. |
| `#1 -> A` | Process 1 printed the letter A. |
| `#1 <- A` | You sent process 1 the letter A. |
| `1 => 0` | Process 1 finished successfully. |
| `@mis` | A command needs another argument. [Look up a message](errors.md#messages). |
| `+a` · `=a` · `>a` · `-a` | Saved or created, copied, moved, removed. The letter is the name you ended up with or removed. |
| `"""` | The start or end of a file display. The quotes stay out of the file. |
| `........................` | The 24 dots around a report, list or editor session. |

A shell or editor line holds **95 bytes**. Spaces and tabs separate arguments. The shell trims the outer whitespace. Backspace and Delete each take back one byte. Accented letters can take more than one. A line with a bad control byte or too many bytes gets rejected as a whole. Pressing Enter after a long paste won’t accidentally run just the part that fit.

Send one line at a time. There’s no command chaining, redirection or pipe between commands. A bar in a listing belongs to the display. A bar in [assembly](isa.md#writing-source) has a job of its own.

### How to get out

| Where you are | What to send | What happens |
| --- | --- | --- |
| Numbered editor line | `^q` | Save and return to the shell after a successful write. |
| Numbered editor line | `^c` | Leave immediately, keeping the last save. |
| A process asking for a byte | `^c` | Kill that process. Its exit code is `-9`. |
| Shell, process 1 still running | `kl 1` | Kill process 1 at the next scheduling pass. |

Type the caret and the lowercase letter, then press Enter. A terminal that sends the actual **Ctrl+C** byte works too. In the editor, use the shortcut at an empty prompt. At a process input prompt it works even halfway through a bad line. Some terminals keep Ctrl+C for themselves. The typed form works there.

`^c` works while Ostrica is reading input. A program running flat out in [Zen mode](examples.md#zn) may never ask. Try `go` first if there’s a loop involved.

## Leave a note for later

Keep a copy of breakfast at home, rename the one in D, then restart. See if you can spot the command that makes D disappear.

```text
𝒽ℯ𝓁𝓁ℴ
~$ mk D
+D
~$ ed D/a Egg Bacon
+a
~$ cp D/a ~/b
=b
~$ cd D
D$ ls
a
D$ ct ../b
"""
Egg Bacon
"""
D$ mv a c
>c
D$ le c
"""
Egg Bacon
"""
D$ on
@rdy
~$ ls /
~ D
~$ ls D
c
~$ rm D/c
-c
~$ ls /
~
~$ ct b
"""
Egg Bacon
"""
~$
```

The last file left D when we ran `rm D/c`. The copy at home still has its own pages. [Here’s how folder names work](files.md).

## Put it down for a minute

Start with a disk locked with `pw EggBac42`. Open it with `ul EggBac42`, then type `of`. The board keeps its power and forgets the key.

```text
# ul ********
@lmo
~$ of
@off
# ls
@onr
# on
# ul ********
@lmo
~$
```

The first `#` after `@off` is still waiting for `on`. Once you’ve sent `on`, the next `#` belongs to safe mode. Now you can type `ul EggBac42` again.

## Take the board home locked

Start with a working plaintext disk and the usual 42. A password in these sessions is always eight characters, even though you’ll only see stars.

```text
𝒽ℯ𝓁𝓁ℴ
~$ ed a Egg Bacon
+a
~$ pw ********
@lck
# ul ********
@lmo
~$ cp a b
=b
~$ on
# jb ********
@dec
~$ on
@rdy
~$ ls
a b
~$
```

`ul` let us make a second copy while the chip stayed locked. The first `on` forgot the key. After `jb`, the next `on` opened both notes without asking.

## Change the salt and lock it again

This time we’ll make a fresh disk with `ns 37`, change our order to Toast under `ul`, then switch to 89. Watch the prompts after each `on`.

```text
𝒽ℯ𝓁𝓁ℴ
~$ ns 37
@rdy
~$ ed a Egg Bacon
+a
~$ on
# ok 37
@rdy
~$ pw ********
@lck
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
# jb ******** 37
@dec
~$ sm 89
@set
~$ pw ********
@lck
# ul ******** 89
@lmo
~$ ct a
"""
Toast
"""
~$ on
#
```

The first `ul` tried the default 42. The next one got 37, so it could open the note. For our last `#`, the way back in is `ul EggBac42 89`.

> [!TIP]
> Want to check the disk without opening a session? `ds EggBac42 89` prints the whole readable dump and leaves you at `#`. [Compare raw and readable views](memory.md#three-ways-to-use-ds).

[Now try a session with a program](runs.md)
