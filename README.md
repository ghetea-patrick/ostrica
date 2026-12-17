# Ostrica

**A little operating system for the Arduino Uno R3** · v2.0.0

Save a note on your Uno, unplug it and come back tomorrow. Your note is still there. So are the editor, the assembler and the shell. If you feel like making the board ask you a question instead, you can write the program right there in the terminal.

New in **2.0** is a rather nice trick. You can read your note, change it and run programs while the entire disk stays encrypted. Even the two bytes at the front.

[Get started](#get-started) · [Locked Memory Operations](#locked-memory-operations) · [Salt Memory Operations](#salt-memory-operations) · [Uno pin map](#what-fits-on-the-board) · [Inside the sketch](docs/inside.md)

> [!IMPORTANT]
> **Coming from 1.1.0?** At a lone `#`, try `df`. If `sig` says `04 03` on your old plaintext disk, type `ok 43` to open it. Check your files, then use `sm` to switch to the new default, `04 02`. **`ns` erases the entire disk.** Keep a copy of the raw `ds` output before you change anything.

## Find your way around

| You want to… | Go straight to… |
| --- | --- |
| Look something up | [All 34 commands](docs/commands.md) · [An example for each one](docs/examples.md) |
| Try a whole session | [At the shell](docs/sessions.md) · [At a program prompt](docs/runs.md) |
| Write a program | [Programs to copy](docs/programs.md) · [All 34 instructions](docs/isa.md) |
| Work on files | [Paths and the editor](docs/files.md) · [Follow a file through EEPROM](docs/disk.md) |
| Lock the disk or change its salt | [LMO and SMO walkthrough](docs/memory.md) · [Three ways to dump storage](docs/memory.md#three-ways-to-use-ds) |
| See how the Uno shares its time | [Scheduling, signals and process slots](docs/kernel.md) |
| Figure out what happened | [Program errors and messages](docs/errors.md) · [Recovery and kernel panics](docs/recovery.md) |
| Add a command or driver | [Source map, limits and diagrams on GitHub](docs/inside.md) |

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
2.0.0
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

On a completely erased chip Ostrica creates a blank disk for you. Otherwise it looks for `42` and checks the filesystem. If you get `#`, your files may be perfectly fine. See [Recovery](docs/recovery.md) before you change anything.

> [!TIP]
> Type `hl` to see what’s available at your prompt. You can try `ed s GG`, `pg s b` and `go b` on three separate lines if `s` and `b` are spare. You’ve just written, assembled and run a program whose one job is to finish.

## Locked Memory Operations

Let’s say you want to take the board home with the files locked. On a working plaintext disk, `pw EggBac42` locks all 1,024 bytes. Wait for `@lck`. You’ll be at `#`.

Next time, `ul EggBac42` gives you the ordinary shell again. Try `ct a`. The driver opens a small piece in RAM, just enough to read your note. Edit it and the new contents travel back to EEPROM encrypted. A bare `ds` still shows the physical bytes.

![The driver reads an encrypted 16-byte EEPROM block and decrypts it in RAM. On a change, it encrypts the updated block in RAM before any write to EEPROM.](images/locked.png)

Use `on` to end that session, or `jb EggBac42` to return the disk itself to plaintext. The sample password is public. Pick eight letters and digits of your own, with at least one of each.

> [!IMPORTANT]
> Use `pw` once on plaintext. A second pass can cost you the disk. Use `jb` before changing a locked disk’s salt. Keep power connected through a conversion and keep a separate backup. [Read the limits](docs/memory.md#what-the-lock-protects) before trusting it with anything private.

## Salt Memory Operations

Want your disk to answer to `37`? On plaintext, `sm 37` changes just the two digits. After the next restart, type `ok 37`. If you locked that disk, use `ul EggBac42 37` instead. `sm` by itself restores `42` on plaintext.

[Walk through a salt change](docs/memory.md#give-a-locked-disk-a-new-salt) or [see the whole conversation](docs/sessions.md#change-the-salt-and-lock-it-again).

## What fits on the board?

| Memory | Room on the Uno | What goes there | Previous build estimate |
| --- | ---: | --- | ---: |
| Flash | 32 KiB, 32,256 bytes for a typical sketch | Ostrica and the Arduino runtime | **67%** |
| SRAM | 2,048 bytes | Global variables, including the shared work area and process table, plus space for the stack | **63%** globals |
| EEPROM | 1,024 bytes | Your files and the few bytes that tell Ostrica how to find them | Depends on your files |

The two estimates come from the earlier build. This is the one place to update them from the Arduino compiler report. Local variables and calls still need room in the SRAM left over after globals.

The [Uno R3](https://docs.arduino.cc/hardware/uno-rev3/) runs an ATmega328P at 16 MHz, with 5 V logic, 14 digital header pins and six 10-bit analog inputs. Six of those digital pins support PWM. This is the board Ostrica targets.

![Uno R3 headers. D0 and D1 carry serial. Use 2 through 19 for digital I/O. PWM is on 3, 5, 6, 9, 10 and 11. Analog channels 0 through 5 also take 14 through 19.](images/pins.png)

The Arduino core still starts the chip and handles interrupts. Your Ostrica programs run in a virtual machine (VM). You can change those programs right at the prompt.

| Board label | Number in a program | What it’s for |
| --- | --- | --- |
| D0, D1 | 0, 1 | Reserved for UART RX and TX. A digital instruction here exits with `-8`. |
| D2 through D13 | 2 through 13 | `HI 13` lights the built-in LED. `LO 13` turns it off. |
| `~D3`, `~D5`, `~D6`, `~D9`, `~D10`, `~D11` | 3, 5, 6, 9, 10, 11 | Set a register to the pin number, then use `PW`. |
| A0, A1, A2, A3, A4, A5 | 14, 15, 16, 17, 18, 19 | All six work as digital pins too. For `AI` you can also use channels 0, 1, 2, 3, 4, 5. |

> [!NOTE]
> Choose duty from 0 to 255. Analog readings range from 0 to 1023. Use numbers in your program. `AI F 0` reads A0. `DI F 14` reads that same pin as a digital input. SDA and SCL repeat A4 and A5. The power and reference headers have no program numbers. See the [Arduino pinout](https://docs.arduino.cc/static/c57a658e0f7afad334f6f73e82dfd83d/A000066-full-pinout.pdf).

**One more thing to try.** [Light up the LED](docs/programs.md#wait-for-me-at-the-led) and let the Uno wait for your reply.
