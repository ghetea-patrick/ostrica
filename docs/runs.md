# When a program has the terminal

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Who said `Hi`? Look to the left of the arrow. A number there belongs to the program that printed it.

> [!NOTE]
> Each example starts with a fresh process table. For just the lines to put in the editor, see [Programs to copy](programs.md).

[Your first program](#your-first-program) · [A program with a question](#a-program-with-a-question) · [One byte at a time](#one-byte-at-a-time) · [The countdown, twice](#the-countdown-twice) · [Turn off the light](#turn-off-the-light) · [Two copies of one loop](#two-copies-of-one-loop) · [Assemble and run while locked](#assemble-and-run-while-locked)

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

## A program with a question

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

The `+s` is the save. The `+b` means assembly succeeded. The 15 bytes between the quotes are your five instructions, three bytes apiece. The bars in the dump group **four** bytes at a time. Follow the [bytecode example](isa.md#reading-the-binary) if you’d like to split them up yourself.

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

## One byte at a time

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

## The countdown, twice

We’ve saved [the countdown](programs.md#count-down-from-three) as `s` and assembled it into `b`. Try `go` first and then `zn`.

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

## Turn off the light

```text
𝒽ℯ𝓁𝓁ℴ
~$ ed s
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | HI 13
#01 | II F
#02 | LO 13
#03 | GG
#04 | ^q
+s
........................
~$ pg s b
+b
~$ go b
#1
#1 <- x
1 => 0
~$ pi 1
#1 4/4 4 0
~$
```

At `#1 <-` the onboard light is still on. Type `x` to let the program finish. `^c` would end the process before it turned the light off.

## Two copies of one loop

The blank shell line after the second launch is a turn too. Watch how many ticks each process gets.

```text
~$ ed s JU 0
+s
~$ pg s b
+b
~$ go b
#1
~$ go b
#2
~$
~$ sg 19 1
~$ sg 18 1
~$ ps
........................
#1 | R | *0 | 48
#2 | R | *0 | 32
........................
~$ kl 1
1 => -9
~$ ex 2
2 => -15
~$ ps
........................
#1 | D | *0 | 48
#2 | D | *0 | 64
........................
```

Why did the second copy get to 64? Printing `ps` and killing process 1 each gave it another turn. [Watch the scheduler](kernel.md).

## Assemble and run while locked

Start with the disk we locked using `pw EggBac42` after `ns 37`. Both masked commands are `ul EggBac42 37`.

```text
𝒽ℯ𝓁𝓁ℴ
# ul ******** 37
@lmo
~$ ed s
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | OO 'Y'
#01 | GG
#02 | ^q
+s
........................
~$ pg s b
+b
~$ go b
#1
#1 -> Y
1 => 0
~$ on
# ul ******** 37
@lmo
~$ go b
#1
#1 -> Y
1 => 0
~$
```

The second launch used the file we made during the first locked session. The restart threw away the old process table, so our new PID is 1 again.

> [!TIP]
> If one of your numbers comes out negative, look up [the exit code](errors.md#what-did-it-return). You can inspect a finished process with `pi` until another launch takes its place.
