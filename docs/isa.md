# All 34 instructions

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

`CC F 3` puts three into F. `DD F` takes one away. Add `IF F -1` and you’ve got a loop. [Watch the jump](#where-a-jump-lands) if you’re curious about that minus sign.

> [!NOTE]
> At the shell `pw` locks storage. Inside a program `PW` controls a PWM pin. Case matters in both places.

[Registers and values](#registers-and-values) · [Writing source](#writing-source) · [Control and jumps](#control-and-jumps) · [Where a jump lands](#where-a-jump-lands) · [Arithmetic and logic](#arithmetic-and-logic) · [The terminal](#the-terminal) · [The pins](#the-pins) · [Reading the binary](#reading-the-binary)

## Registers and values

Imagine seven small boxes you can write in and one that always hands you a zero. The order here is also the numbering used inside an executable.

![F, S, T, Q, C, X and H can be written. O is always zero. The first four countdown instructions copy 3 from F to S, add 48 and print S as the character 3.](../images/registers.png)

Every writable register holds 16 bits. Any instruction that writes a register also remembers its **last result**, starting at zero. That’s the value `EQ` and friends check. Output, jumps and pin writes leave it alone.

Arithmetic treats the 16 bits as a signed number from −32768 to 32767. Results wrap around. Add one to 32767 and you get −32768. The last result follows the stored value. Even −32768 divided by −1 is worked out in a wider temporary and wraps to −32768 on the way back. Bitwise operations work on all 16 bits.

| In the tables | What to type | Examples |
| --- | --- | --- |
| `r` | A register. Use a writable one for destinations. | `F`, `S`, `H` |
| `v` | A register, a number from −127 to 127, or one quoted ASCII byte | `O`, `-5`, `0x7F`, `'A'`, `' '` |
| `t` | A jump target, relative or absolute | `-1`, `F`, `[3]`, `[S]` |

A literal number inside an instruction is called an *immediate*. Decimal `10`, octal `012` and hexadecimal `0xA` all mean ten. The leading zero selects octal, so `08` gets `@opr`. Ordinary numbers can take a sign. Character literals take exactly one byte with no backslash escapes. Use `10` for a line feed.

`O` is the letter O. `CC F O` clears F. `CC O F` gets `@opr`. That’s one letter worth checking twice.

## Writing source

Use uppercase names and one instruction per line. Separate the pieces with spaces or tabs. Commas stick to the word beside them. There are no labels, expressions or macros to expand.

- Blank lines and lines beginning with `;` or `#` produce no instruction. Leading whitespace is fine.
- Outside a character literal, `;` or `|` starts a trailing comment. `OO ';'` prints a semicolon.
- A listing prefix like `#07 |` or `07 |` is accepted. Its number never assigns a jump address.
- Carriage returns are ignored. A line can have 95 bytes and a single word can have 15. Listing numbers and comments take up room in the file.
- The whole source can be 758 bytes. A program can have up to 252 instructions if there’s space for the result.

## Control and jumps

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

## Where a jump lands

Count the emitted instructions from zero. The current position is the program counter, or PC. For a relative jump, add the distance to the position of the jump itself.

```text
CC F 3
DD F
IF F -1
GG
```

![Four instructions on the left and the exact eight-instruction execution trace on the right. IF F -1 at position 2 returns to position 1 twice, then falls through to GG.](../images/jump.png)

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

## Arithmetic and logic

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

## The terminal

| Base | Write | What happens |
| ---: | --- | --- |
| 25 | `II r` | Wait for a byte and put it in r. |
| 26 | `OO v` | Print the low byte of v. |
| 29 | `RX r` | Receive a byte, just like `II`. |
| 30 | `TX v` | Send a byte, just like `OO`. |

All four use the [same terminal](runs.md#one-byte-at-a-time). `II` and `RX` update the last result. `OO` and `TX` leave it alone. Consecutive output bytes from a process share one prefix until a line feed, input request, end of a turn, exit or panic closes the line.

## The pins

| Base | Write | What happens |
| ---: | --- | --- |
| 27 | `HI v` | Make pin v an output and set it high. |
| 28 | `LO v` | Make pin v an output and set it low. |
| 31 | `DI r v` | Make digital pin v an input and read 0 or 1 into r. |
| 32 | `AI r v` | Read analog channel or pin v into r. |
| 33 | `PW r v` | Use the pin number in r and set its PWM duty to v. |

`DI` and `AI` write a register. `PW` reads both operands. Check the [pin table](pins.md) if you get `-8`. Digital pins 0 and 1 belong to serial. Analog channel 0 is A0. A valid PWM pin with an out-of-range duty gives `-11`.

## Reading the binary

Three bytes buy one instruction. The first is the encoded opcode. The next two hold the operands in order. A one-operand instruction uses the first of those two bytes. Unused positions must be zero.

| What the last operand means | Add to the base | Store for the value |
| --- | ---: | --- |
| Register, relative register jump, or no immediate | 0 | Register index where needed |
| Ordinary number or relative numeric jump | 100 | Number plus 127 |
| Absolute jump through a register | 150 | Register index |
| Absolute jump to a number | 200 | The number itself |

For `OO 'n'`, start with 26 and add 100. That gives 126, or `7E` in hex. The letter n is 110. Add 127 and you get 237, or `ED`. Finish with one unused zero. There’s the first instruction from [the question program](runs.md#a-program-with-a-question).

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

![Five source lines with each opcode and its two operands. OO n becomes 7E ED 00 and ZQ F [0] becomes CC 00 00.](../images/triples.png)

There’s no executable header, source map or terminator. The file length gives you the instruction count. `FF` is reserved on disk. A process can still read byte 255, store it in a register and print it.

The decoder checks each instruction as it runs. A good first instruction tells you nothing about the next one. Use binaries you understand, especially when real pins are involved.
