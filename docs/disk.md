# Follow a file through storage

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Where does a nine-byte note go? A little of it sits beside its filename. The rest starts on the next page. Let’s find every letter.

[Read a dump](#inside-storage) · [Find the note](#find-egg-bacon-in-the-dump) · [Count pages](#how-many-pages-will-i-need) · [Free space](#plenty-free-still-wont-fit) · [Writes](#the-write-counter)

> [!NOTE]
> These examples use a plain disk. On a locked disk, supply the password and salt to [`ds`](memory.md#three-ways-to-use-ds). A bare `ds` always shows the physical bytes.

## Inside storage

Each bar in `ds` separates four-byte pages. A row holds four pages. The address on the left counts bytes in hexadecimal. `df` counts pages in decimal.

![The first two rows and last two rows of ds. Cells 0000 to 0007 hold the header. File pages begin at 0008 and end at 03FB. The last four cells are reserved.](../images/layout.png)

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

Now ask for `ds`. Read across the first eight cells.

![The dump starts with 04 02 for salt 42, 01 for a 500-write reservation, 7E 42 for empty home and B, then three FF slots. The next eight cells belong to D/a.](../images/header.png)

We have a valid signature and a reservation up to 500 writes. Home and B are empty. D has left the list of empty folders. Its name is about to turn up in a file header.

`df` gave us `(D/a) | 2`. Start at page 2, which is `2 × 4 = 8` bytes from the beginning. That lands us halfway across the first dump row.

![Two dump rows, then pages 2 through 5. The first page names D/a, and each following page starts with FF. Three more bytes fit per continuation.](../images/pages.png)

- The first two bytes, `44 61`, spell D and a. The next two, `45 67`, give us **Eg**.
- A leading `FF` followed by a used byte continues the same file. Drop that marker and read `67 20 42` as **g**, space, **B**.
- `61 63 6F` gives us **aco**. The next page adds **n** and two padding bytes.
- The following page is entirely `FF`. It’s free.

Put the nine payload bytes together and you have **Egg Bacon**. There’s no extra line feed because we used inline `ed`. A saved editor line would add `0A` after the n.

### Now take it out

Remove the file with `rm D/a`. Compare the first three rows before and after.

![The first three dump rows before and after rm D/a. The four file pages become FF. The header, B and home are unchanged.](../images/removed.png)

All four pages are free again. D had one file and now has none, so D itself is gone. B and home are still in their two slots. The reservation byte is still `01`. We haven’t used up that group of writes.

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

![Pages 2 through 13 highlighted in four dump rows. Filled pages 2, 3, 7, 8, 12 and 13 divide the six free pages. The new note needs four in a row.](../images/gaps.png)

On this disk, the six green pages are all the free space left. `fre` is 6, `max` is 3. Our nine-byte note needs four pages together, so we get `@frg`. A new file that needs seven pages would get `@sfu`. Moving a file to a different folder changes its name bytes and leaves it on the same pages.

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
