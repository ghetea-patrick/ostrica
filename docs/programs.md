# Programs to copy

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Start with `ed s`. Pick a program, type it in and save with `^q`. Then `pg s b` makes a runnable copy in `b` and `go b` starts it. Use spare letters for both files.

Ready for another? Open `ed s` again and clear the old lines with `^u`.

> [!TIP]
> Copy just the lines inside each block. [See the same programs in a terminal](runs.md) for what to type at the prompts.

[Say hello](#say-hello) · [A question with an easy answer](#a-question-with-an-easy-answer) · [Echo one byte](#echo-one-byte) · [Count down from three](#count-down-from-three) · [Wait for me at the LED](#wait-for-me-at-the-led) · [Get to 200](#get-to-200) · [Is A0 above zero?](#is-a0-above-zero) · [A loop for the scheduler](#a-loop-for-the-scheduler)

## Say hello

```text
OO 'H'
OO 'i'
OO 10
GG
```

`OO` sends one byte. Ten is a line feed, and `GG` lets the shell know everything worked.

## A question with an easy answer

```text
OO 'n'
II F
ZQ F [0]
OO 'y'
GG
```

Send an empty line and it prints another `n`. Send any nonzero byte and it prints `y` and stops. That includes the letter `n`. [Follow the five instructions](runs.md#a-program-with-a-question) to see why.

## Echo one byte

```text
II F
OO F
GG
```

Whatever reaches F comes straight back. Try a letter, then run it again and send `\xFF`. You can also use `RX F` and `TX F` for the first two lines.

## Count down from three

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

## Wait for me at the LED

```text
HI 13
II F
LO 13
GG
```

On an Uno, [pin 13](pins.md) drives the onboard LED. `HI` turns it on. The read gives you time to see it. Send `x` to let the program reach `LO`.

If you send `^c` at the read, the program exits with `-9` before it reaches `LO`. To switch the LED back off, run these two lines as a program.

```text
LO 13
GG
```

## Get to 200

Try `PW F 200` and the assembler will object. A literal like `200` is too big for this instruction. We can make it in a register.

```text
CC F 9
CC S 127
AD S 73
PW F S
GG
```

This sets PWM duty 200 on pin 9. There’s no `OO` here, so you get a PID and a zero exit receipt. The pin keeps its setting. `PW F 0` with F set to 9 takes it back to zero.

## Is A0 above zero?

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

## A loop for the scheduler

```text
JU 0
```

The jump stays exactly where it is. Use `go b` for a 16-tick turn, `pi 1` to look in on the first process and `kl 1` to stop it. Substitute the PID you actually got.

> [!IMPORTANT]
> Keep this loop away from `zn`. It never asks for input, so it can’t hear `^c`. [See what happens when two copies run](runs.md#two-copies-of-one-loop).
