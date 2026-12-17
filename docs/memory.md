# Working with a locked disk

[Ostrica 2.0](../README.md)  /  [Commands](commands.md)  /  [Examples](examples.md)  /  [Messages](errors.md#messages)

If all you want is to keep working on yesterday’s files, you probably want `ul`. The `u` is for *use*. The bytes can stay locked on the chip the entire time.

> [!IMPORTANT]
> `pw` expects plaintext. `sm` writes plaintext directly. `ns` formats whatever is there. None asks for confirmation or tries to detect a previous lock. Keep a backup, keep power connected and wait for the receipt before sending another command.

[Locked Memory Operations](#locked-memory-operations) · [Salt Memory Operations](#salt-memory-operations) · [Three ways to use ds](#three-ways-to-use-ds) · [Give a locked disk a new salt](#give-a-locked-disk-a-new-salt) · [Which state am I in?](#which-state-am-i-in) · [What the lock protects](#what-the-lock-protects) · [Under the hood](#under-the-hood)

## Locked Memory Operations

Start on a **plaintext** disk. Choose exactly eight ASCII characters with at least one letter and at least one digit. Uppercase and lowercase both work. Changing the case changes the password. We’ll use `EggBac42` here. Please choose your own.

| Type this | Receipt | Where you end up |
| --- | --- | --- |
| `pw EggBac42` | `@lck` | At `#`. Every byte, including the two digits and the unused space, is encrypted. The password itself is never saved. |
| `ul EggBac42` | `@lmo` | At `~$` on a default disk. The driver holds a derived key and one small working block in RAM. |
| `jb EggBac42` | `@dec` | At `~$` with a plaintext disk. The next ordinary boot works again for salt 42. |

`ul` and `jb` are two choices after `pw`. You can also use `jb` from inside an active `ul` session. You’ll have to supply the credentials again. A repeated valid `ul` keeps an already active locked session.

![The driver reads an encrypted 16-byte EEPROM block and decrypts it in RAM. On a change, it encrypts the updated block in RAM before any write to EEPROM.](../images/locked.png)

Open `ct a` under `ul` and the filesystem asks for the same bytes it always does. For each new group of 16 bytes the driver reads ciphertext, decrypts in SRAM and answers from that block. To save, it changes the working copy, encrypts the block and writes only the physical bytes that differ. There’s no later plaintext flush to worry about.

File names, folder slots, page scans, free space, write reservations, assembly and running programs all use that same route. A process can fetch the next instruction without ever putting a readable executable back on the chip.

> [!TIP]
> Finished for today? Use `on` to drop the session key and restart. `of` drops it too and waits for `on`. A reset or loss of power also ends the session. Leaving the board at a live `~$` lets anyone using the terminal read the files.

## Salt Memory Operations

The first two bytes of a plaintext disk are small numbers. `42` means `04 02` in a dump. `01` is `00 01`. These are digit values, so you won’t find the character codes for “4” and “2” there.

| Command | What it assumes | What changes |
| --- | --- | --- |
| `ns [salt]` | You want a new disk | Erases old contents, makes home, resets the logical count and sets the salt. |
| `sm [salt]` | The disk is physically plain | Replaces only the two digits. Omitting the salt restores 42. |
| `ok <salt>` | The disk is physically plain | Checks the digits and opens a sound filesystem. No bytes change. |

Write **two decimal digits, 01 through 99**. `ns` and `sm` both default to 42. `00` gets its own `@zer`. `7` needs to be `07`. `ok` always needs a number.

A successful `ns 37` or `sm 37` lets you work immediately. The next boot still checks for 42. You get `#` on a 37 disk and decide how to open it.

![At boot a plain 42 can mount automatically. A plain 37 needs ok 37. A locked 37 needs ul or jb with the password and 37. Each route checks the disk.](../images/salt.png)

`pw` takes its digits from the physical header before encrypting. For `ul`, `jb` or a readable `ds`, supply the salt after the password if it’s different from 42. Ostrica uses the expected digits in key derivation and checks both decrypted header bytes in RAM. A wrong password or salt usually gives the same `@key` and leaves the disk alone.

> [!NOTE]
> `ok 37` is enough for a plain disk because anyone can see `03 07` with `df` or `ds`. A custom salt by itself gives you a different boot path and **no secrecy**.

## Three ways to use ds

| Type this | What you get |
| --- | --- |
| `ds` | Physical bytes, including inside an active locked session. |
| `ds EggBac42` | Decrypt to the terminal with default salt 42. |
| `ds EggBac42 37` | Decrypt to the terminal with salt 37. |

Here’s the same disk twice. We started with `ns 37`, wrote `ed a Egg Bacon` and locked it with `pw EggBac42`. We’ve kept the first two rows of each dump. Look for `03 07` at the front and `45 67` for the first two letters of Egg.

```text
# ds
........................
0000: 10 83 80 97 | 0E AE B0 D1 | FB 82 AB 94 | 1C B5 0C 74
0010: 13 1A 9D 4E | DC E2 F9 D7 | A8 D5 D3 1F | 43 89 AA CB
```

```text
# ds ******** 37
........................
0000: 03 07 01 FF | FF FF FF FF | 7E 61 45 67 | FF 67 20 42
0010: FF 61 63 6F | FF 6E FF FF | FF FF FF FF | FF FF FF FF
```

A full dump includes all 64 rows. No form of `ds` mounts the disk, changes the live key or writes anything. The readable forms check the two digits before printing. That lets you inspect even a disk with damaged file pages. Keep the resulting plaintext and your terminal log somewhere private.

## Give a locked disk a new salt

Start with a disk you locked using `EggBac42` and salt 37. Send one line, wait for the receipt, then send the next one.

| Step | Type | Wait for |
| ---: | --- | --- |
| 1 | `jb EggBac42 37` | `@dec`. The whole disk is plain again. |
| 2 | `sm 89` | `@set`. The digits are now 8 and 9. |
| 3 | `pw EggBac42` | `@lck`. The new digits are encrypted too. |
| 4 | `ul EggBac42 89` | `@lmo`. You can use the disk. |

Changing the password works the same way. Use `jb` with the old password and salt, then `pw` with the new password. Skip `sm` to keep the salt.

> [!IMPORTANT]
> `ul` gives you a plaintext **view**. The disk is still encrypted. Typing `sm` at that point overwrites part of the encrypted first block and can ruin the header and nearby file bytes. A second `pw` can leave you with no usable way back. If a step fails, stop and capture `ds` before trying anything that writes.

## Which state am I in?

| Starting point | Operation | What happens |
| --- | --- | --- |
| Entire chip erased to `FF` | Boot | Creates a default disk automatically. |
| Valid plaintext, salt 42 | Boot | Normal shell. |
| Valid plaintext, custom salt | Boot, then matching `ok` | Recovery first, then the ordinary shell. |
| Locked, no session | Boot, then matching `ul` | Recovery first, then a locked session. |
| Locked, with or without a session | Matching `jb` | Physical plaintext, fresh normal session. |
| Locked session | `on`, reset or power cycle | The key is gone. Boot checks 42 again. |
| Either shell | `ds` with or without credentials | The current mode stays put. |
| Either shell | Bad password syntax or mismatched key | No conversion. Existing access stays as it was. |
| Either shell | Successful `ns` | Fresh plaintext disk and session. The old files are gone. |
| Damaged filesystem | Header matches but mount fails | `@vol` and recovery. A completed `jb` can already have made the bytes plain. |

Successful conversions reset the running programs and current folder. A plain `sm` on an already mounted disk keeps your place. `ok` checks the raw header and refuses an active locked view. On a valid plain disk in recovery, `sm` attempts to open the result after the overwrite. A failed mount doesn’t undo those two writes.

See [a full session](sessions.md#change-the-salt-and-lock-it-again) for the actual prompts, or [the error list](errors.md#passwords-and-salts) for the short codes.

## What the lock protects

Think about a board you unplug and leave on a workbench. Someone who reads the chip now gets encrypted blocks. Someone who can reflash the board, inspect live RAM, listen to serial or use a session you left open has other options. Anyone with the terminal can run `ns` and reuse the board. It won’t recover the old files for them.

- **The password is short.** Someone with a dump can try guesses offline. The two digits give only 99 choices. Use a fresh random password and keep a separate record of your salt.
- **The check is small.** Matching two digits alone can accept a wrong key by chance, about once in 65,536 random trials for a particular expected pair. `ul` and `jb` also check the four reserved bytes before proceeding. A mount checks the page structure. These checks cannot prove authenticity.
- **Changes can be visible.** Identical data at the same position under the same key encrypts the same way. Comparing dumps can reveal which blocks changed. There’s no protection against tampering or restoring an older image.
- **Serial carries plaintext.** The board masks the password in its own echo. Turn off local echo too. The computer and serial link still see your input.
- **Writes take time.** Power loss can interrupt a conversion or a block write. There’s no second copy or journal on the chip. `wc` counts logical changes, so [physical wear](disk.md#the-write-counter) can be higher.

This is for modest confidentiality on a tiny board. Keep high-value secrets somewhere else.

## Under the hood

The disk holds 64 independent 16-byte data units. [XTS-AES](https://csrc.nist.gov/pubs/sp/800/38/e/final) uses two AES-128 keys. The first handles data and the second turns the little-endian unit number into a different tweak for every position. Each unit is exactly one block. Knowing the usual first two digits gives no direct way to read off the key.

For an interoperable implementation, use [PBKDF2](https://www.rfc-editor.org/rfc/rfc8018#section-5.2) with [AES-CMAC-PRF-128](https://www.rfc-editor.org/rfc/rfc4615), 1,024 iterations and 32 output bytes. The password is the eight ASCII bytes, case intact. The derivation salt is the ten ASCII bytes `Ostrica2.0` followed by the two numeric digit bytes. Split the result in order into the data key and the tweak key. These are fixed disk-format parameters. Changing one requires converting existing volumes first.

[AES](https://csrc.nist.gov/pubs/fips/197/final) and [CMAC](https://www.rfc-editor.org/rfc/rfc4493) are implemented in the sketch. The two round-key schedules are computed as needed. [Follow the source](inside.md) from `memory.cpp` down to `driver.cpp`.
