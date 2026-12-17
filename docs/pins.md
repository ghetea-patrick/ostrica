# Which pin is which?

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Look for the little light marked **L** on the Uno. Run these four lines as [a program](programs.md#wait-for-me-at-the-led) and it’ll stay on until you send a letter.

```text
HI 13
II F
LO 13
GG
```

The board calls that pin D13. In a program it’s just `13`. The numbers in the middle of each pin below are the ones you type.

![Uno pin headers. D0 and D1 carry serial. Use numbers 2 through 19 for digital I/O. PWM pins are 3, 5, 6, 9, 10 and 11. Analog inputs use 0 through 5 or 14 through 19.](../images/pins.png)

| Board label | Number in a program | What it’s for |
| --- | --- | --- |
| D0, D1 | 0, 1 | Reserved for UART RX and TX. A digital instruction here exits with `-8`. |
| D2 through D13 | 2 through 13 | `HI 13` lights the built-in LED. `LO 13` turns it off. |
| `~D3`, `~D5`, `~D6`, `~D9`, `~D10`, `~D11` | 3, 5, 6, 9, 10, 11 | Set a register to the pin number, then use `PW`. |
| A0, A1, A2, A3, A4, A5 | 14, 15, 16, 17, 18, 19 | All six work as digital pins too. For `AI` you can also use channels 0, 1, 2, 3, 4, 5. |

## Two names for the same pin

Put a sensor on A0 and ask for an analog reading. Either of these instructions does it.

```text
AI F 0
```

```text
AI F 14
```

Both put a number from 0 to 1023 in F. Want a simple high or low from that same pin? Use `DI F 14`. Here the number matters. Digital pin 0 belongs to the terminal.

> [!NOTE]
> SDA and SCL repeat A4 and A5. The power and reference pins have no program numbers. A digital instruction on 0 or 1 stops the program with `-8`.

## What’s the wave for?

A `~` marks a pin that can pulse on and off rapidly. That’s PWM. You can use it to dim an LED. The first line below picks pin 9. The next sets the duty to 64, about a quarter of the full range.

```text
CC F 9
PW F 64
GG
```

Duty runs from 0 to 255. To get past the single-instruction limit of 127, [build a bigger value in a register](programs.md#get-to-200).

> [!IMPORTANT]
> Programs share the real pins. Stopping a program can leave an output on. Reading a pin switches it to input, and an unconnected input can give changing readings.

[Watch the LED program run](runs.md#turn-off-the-light) · [Pin instructions](isa.md#the-pins) · [Board references](references.md#the-board)
