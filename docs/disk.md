# How a file fits in 1 KiB

[Ostrica 2.0](../README.md)  /  [Commands](commands.md)  /  [Examples](examples.md)  /  [Messages](errors.md#messages)

> [!NOTE]
> The rows below show what a readable disk looks like. With a locked disk, supply the password and salt to `ds`. A bare `ds` always shows physical bytes.

[Inside EEPROM](#inside-eeprom)

## Inside EEPROM

Let’s read a disk with our own eyes. All you need are the outputs of `df` and `ds`. Each bar in `ds` separates four-byte pages. A row holds four pages. The address on the left counts bytes in hexadecimal. `df` counts pages in decimal.

![Eight bytes of metadata, 1,012 file bytes and a four-byte reserved page fill the chip.](../images/layout.png)

| Address in hex | What you’re looking at |
| --- | --- |
| `0000`–`0001` | The magic number, by default, `04 02` |
| `0002` | The write reservation in units of 500 |
| `0003`–`0007` | The five empty-folder slots |
| `0008`–`03FB` | Data pages for file headers and contents |
| `03FC`–`03FF` | Reserved page. All four bytes must stay `FF`. |

A freshly initialized disk begins like this.

```text
~$ ds
........................
0000: 04 02 00 7E | FF FF FF FF | FF FF FF FF | FF FF FF FF
```

Read across the first eight bytes. `04 02` identifies the format. `00` means no writes have been reserved. `7E` is the character `~`, sitting in the first empty-folder slot. The next four slots are `FF`, ready for names.

### Find Egg Bacon in the dump

Here’s the disk we made for [`df`](examples.md#df). These are the only three commands that changed it.

```text
mk D
mk B
ed D/a "Egg Bacon"
```

```text
~$ ds
........................
0000: 04 02 01 7E | 42 FF FF FF | 44 61 45 67 | FF 67 20 42
0010: FF 61 63 6F | FF 6E FF FF | FF FF FF FF | FF FF FF FF
```

Start at address `0000` and read the first two groups.

![Addresses 00 and 01 hold 04 and 02. 02 holds a reservation of 01. The five folder slots hold home, B and three unused bytes.](../images/header.png)

We have a valid signature and a reservation up to 500 writes. Home and B are empty. D has left the stack. Its name is about to turn up in a file header.

`df` gave us `(D/a) | 2`. Start at page 2, which is `2 × 4 = 8` bytes from the beginning. That lands us halfway across the first dump row.

![Pages 2 to 5 contain the D/a file header, nine bytes spelling Egg Bacon and two padding bytes.](../images/pages.png)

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
0000: 04 02 01 7E | 42 FF FF FF | FF FF FF FF | FF FF FF FF
0010: FF FF FF FF | FF FF FF FF | FF FF FF FF | FF FF FF FF
```

The same four pages are free again. D had one file and now has none, so D itself is gone. B and home are still in their two slots. The reservation byte is still `01`. We haven’t used up that group of writes.

### A second disk from the Uno

Here’s a larger example from an earlier board session. Its `04 03` signature is the old default. Open that plaintext disk with `ok 43` in v2. The source `A/a` occupies 14 pages. There are two copies of the executable, eight pages each. These selected rows come from the captured EEPROM image.

![In this legacy capture A/a starts on page 2, home b on 16, A/b on 24 and free space on 32. The last page stays reserved.](../images/legacy.png)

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

![Two separate free runs of three pages cannot fit a four-page file.](../images/gaps.png)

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

> [!IMPORTANT]
> Count logical byte changes with `wc`. The driver excludes format, raw salt replacement and whole-disk conversions. A locked edit can change up to 16 physical cells per block write, and a single file operation may update a block several times. Every physical write still wears the chip. Reopening a disk with `ul` or `jb` reloads the reservation, just like a restart.
