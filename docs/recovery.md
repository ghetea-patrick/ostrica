# Safe mode and kernel panics

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Seeing a lone `#` where you expected `~$`? If you locked the board yesterday, that’s exactly where you want to be. [Use `ul` to get back to work](memory.md#locked-memory-operations).

> [!IMPORTANT]
> If you’re unsure what’s on the board, start with `df` and save all 64 rows from `ds`. Only use `ns` if you want an empty disk.

[Recovery](#recovery) · [Kernel panics](#kernel-panics)

## Recovery

Ostrica sets up a completely blank disk, one filled with `FF`, on its own. Otherwise it looks for `04 02` and checks the files. A different number, a lock or a damaged file can all bring you here.

Try `hl` for the shorter list of commands, then `df` to see the first two cells. Here’s a disk full of zeroes.

```text
𝒽ℯ𝓁𝓁ℴ
# hl
........................
#01 | hl
#02 | vr
#03 | df
#04 | ds
#05 | ns
#06 | on
#07 | of
#08 | pw
#09 | ul
#10 | jb
#11 | ok
#12 | sm
........................
# df
........................
eep   | 1024
sig   | 00 00
........................
# ls
@saf
# on
#
```

`eep` is the disk size in bytes. `sig` shows the two actual bytes at the beginning. Even `04 02` can lead here if something farther along is wrong. `hl` and `vr` still work. `ls` needs a mounted disk and gets `@saf`.

| What you know about the disk | What to try |
| --- | --- |
| You set a custom salt on plaintext | `ok 37` if the header is `03 07`. |
| You used `pw` | `ul` with your password and salt to keep it locked. `jb` to make the chip readable. |
| You only want to inspect it | `ds` for a raw dump. Add credentials for a readable dump. |
| You have a damaged disk | Save the dump externally. Check your records and credentials before trying any changes. |
| You’re ready to start over | `ns` makes an empty plaintext disk with salt 42. A custom `ns 37` works too. |

> [!TIP]
> `on` takes no arguments. If you just typed `of`, the only way back from the terminal is `on`. Wait for the next prompt before sending `ok`, `ul` or `jb`.

Why might a plain disk with `04 02` still land here? Ostrica checks the write count, the five empty-folder slots, every file page and the reserved last page. It looks for duplicate names, broken padding and folders listed as empty that have files in them. A failed check leaves you in safe mode.

The dump is a record you can inspect or keep. There’s no shell command to import it or automatically reconstruct a damaged file.

## Kernel panics

A bad program can end and give you back `$`. A disk that won’t mount leaves you at `#`. A kernel panic closes any open output line, discards the active driver key, prints a code and **24 exclamation marks**, flushes serial and halts. There’s no prompt after the marks.

### The tick guard

```text
@tke
!!!!!!!!!!!!!!!!!!!!!!!!
```

Two counts share this stop. The **global count** advances once per scheduling pass, even when there’s no runnable process. A **process count** advances on each completed instruction. An endless Zen loop can build up the second count in a single pass. Both guard against overflow before the next increment would reach `0xFFFFF000`.

### The write guard

```text
@ege
!!!!!!!!!!!!!!!!!!!!!!!!
```

A running count of 80,000 changes gives `@ewr` while there’s still time to back up. At 100,000, or before a grouped update that would exceed it, the kernel stops. A stored reservation of `C8` also causes a stop as the disk opens, including under `ul`. A value higher than `C8` is invalid metadata and fails the mount.

> [!IMPORTANT]
> Resetting the Uno clears the tick counters. The [write reservation](disk.md#the-write-counter) survives reset. If opening the disk keeps halting the board, preserve the chip contents externally. A locked disk at `#` can still be dumped before you try to mount it.

### The clock guard

```text
@mse
!!!!!!!!!!!!!!!!!!!!!!!!
```

This one protects the Arduino millisecond count and the session uptime. A backwards reading, a raw count at or above `0xFFFFF000` or a session update that would reach that guard stops the kernel. That’s about 49.7 days of continuous board uptime. `on` resets the session clock only.

A halted kernel can’t read `on`, `ns` or any other command. A hardware reset restarts the board clock. If you see `@vol`, `@key` or a negative exit code with a prompt instead, [look up the message](errors.md) before resetting.
