# At the recovery prompt

[Ostrica 2.0](../README.md)  /  [Commands](commands.md)  /  [Examples](examples.md)  /  [Messages](errors.md#messages)

> [!IMPORTANT]
> Seeing `#` doesn’t imply that your files are gone. Start with `df` and keep all 64 rows from `ds` somewhere safe. Avoid `ns` unless you want an empty disk.

[Recovery](#recovery) · [Kernel panics](#kernel-panics)

## Recovery

A disk full of `FF` is easy to recognize. Ostrica initializes it automatically. If there’s anything else on the chip, Ostrica looks for the plaintext signature `04 02`, checks the counter, checks the five packed folder slots and walks the data pages. The last page has to be empty. An 88-byte checklist tracks the 702 possible folder and file pairs during the scan. File names must be unique within each folder. Padding has to make sense. A folder on the empty stack can’t also have files.

If a structural check fails, you get a shorter menu and the disk stays available for inspection. This example starts with an EEPROM full of zeroes.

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
| An older plaintext disk starts with `04 03` | `ok 43`, check your files, then `sm` to use 42 from now on. |
| You set a custom salt on plaintext | `ok 37` if the header is `03 07`. |
| You used `pw` | `ul` with your password and salt to keep it locked. `jb` to make the chip readable. |
| You only want to inspect it | `ds` for a raw dump. Add credentials for a readable dump. |
| You have a damaged disk | Save the dump externally. Check your records and credentials before trying any changes. |
| You’re ready to start over | `ns` makes an empty plaintext disk with salt 42. A custom `ns 37` works too. |

`on` tries a normal boot again. `of` leaves the shell waiting for `on`. A format invalidates the first header byte, clears the disk, sets up home and writes the signature back last.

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
