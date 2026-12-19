# Work with a locked disk

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Yesterday you saved `Eggs` in file `a`. Today you’d like to change it to `Toast` and keep the new list encrypted on the board. That’s what **Use Locked** is for.

If you already locked a disk with `pw`, go straight to [Use it every day](#use-it-every-day). Picked your own two-digit number as well? [Put it after the password](#use-both-together).

[Lock the disk](#locked-memory-operations) · [Change the salt](#salt-memory-operations) · [Use both](#use-both-together) · [Look inside](#three-ways-to-use-ds) · [Change a locked disk’s salt](#give-a-locked-disk-a-new-salt) · [Find your way in](#which-state-am-i-in)

## Locked Memory Operations

Start on an ordinary, readable disk with its usual number, 42. We’ll call that a **plain disk**. Pick a spare letter and make a note.

```text
~$ ed a Eggs
+a
```

Choose **exactly eight characters**. Use only `A–Z`, `a–z` and `0–9`, with at least one letter and one digit. Uppercase and lowercase both work, and they count as different letters. We’ll use `EggBac42` for the examples. Choose your own password and keep it somewhere safe.

> [!IMPORTANT]
> Run `pw` **once**, on a plain disk. It takes exactly one password. Running it again encrypts the encrypted bytes and can make your files unrecoverable. Keep a backup and leave the power on until you get a reply.

### Lock it once

Type `pw EggBac42`. Here’s what you’ll see.

```text
~$ pw ********
@lck
#
```

`@lck` means the disk is locked. Ostrica encrypted the lot, right down to the first two digits and all the empty space. It forgot the password and put you in safe mode. The `#` is expected.

![Three rows of physical storage before and after pw EggBac42. The salt, file name, text and empty space are all encrypted.](../images/locked.png)

### Use it every day

Type `ul EggBac42`. Ostrica tries the password on a small piece in RAM and checks for 42. If everything checks out, you’re home.

```text
# ul ********
@lmo
~$ ct a
"""
Eggs
"""
~$ ed a Toast
+a
```

`@lmo` means **Locked Memory Operations (LMO)** are active. Ostrica keeps a key in RAM for this session. Reading a file opens just the piece you need there. Saving a change encrypts that piece before it goes back to storage. Even the programs you [assemble and run](runs.md#assemble-and-run-while-locked) use the same path.

Look at the same three rows twice. The top is what’s on the board. The bottom is what Ostrica can show you with the password. Look for the five green cells at the end of the first row. `54 6F` spells **To** and `61 73 74` spells **ast**. The grey `FF` in between marks the next page.

![After ul EggBac42 and ed a Toast, ds shows the encrypted chip. The same addresses in ds EggBac42 show 04 02, file a and the five letters of Toast in RAM.](../images/working.png)

> [!TIP]
> Finished for today? Send `on` to restart and forget the key. Unplugging the board does the same for the key. Next time, use `ul` again. As long as that session is open, anyone at the terminal can read your files.

### Leave it plain

Want to remove the lock altogether? Send `jb EggBac42` and wait for `@dec`. You can do this at `#` or during a locked session. Either way, **Jailbreak** asks for the password again and checks the digits before it writes.

```text
# jb ********
@dec
~$ on
@rdy
~$ ct a
"""
Toast
"""
```

Now the note is readable on the board. You won’t need the password tomorrow. If you only wanted to read the note today, `ul` was enough.

## Salt Memory Operations

For this example, start fresh with `ed a Eggs` on a plain disk. Run `ds` and look in the top left corner. See `04 02`? There’s your **42**, one digit in each of the first two cells. Ostrica calls that pair the **salt**.

### Keep the files

Type `sm 37` on a plain disk. **Salt Memory** replaces those two cells. Everything else stays put.

```text
~$ sm 37
@set
```

![The first three rows of ds before and after sm 37. Only the first two cells change, from 04 02 to 03 07. The file stays in place.](../images/salt.png)

Go on working. The difference shows up when you restart. Ostrica always looks for 42 first. This time it finds 37 and waits for you at `#`.

```text
~$ on
# ok 37
@rdy
~$ ct a
"""
Eggs
"""
```

`on` takes **no arguments**. Once you see `#`, type `ok 37` as a separate command. It checks the number on a plain disk. It changes nothing. To go back to the usual 42, run `sm` on its own.

> [!NOTE]
> Salt Memory Operations (SMO) give you a choice about how the board starts. A custom number alone leaves every file readable. Anyone can see the number with `df` or `ds`.

### Start with an empty disk

`ns 37` gives a **new** disk the same two digits. `ns` by itself starts fresh with 42. Either way you can work immediately.

> [!IMPORTANT]
> `ns` erases every file, including locked files. There’s no confirmation. If you want to keep the files and just change the number, use `sm` on a plain disk.

Pick two digits from `01` through `99`. Seven is `07`. A single `7` gets `@slt` and `00` gets `@zer`.

## Use both together

Keep the plain disk we marked 37. Lock it with `pw EggBac42`. That’s the whole command. The number is already on the disk.

Now try `ul EggBac42`, then `ul EggBac42 37`. Same password both times.

```text
~$ pw ********
@lck
# ul ********
@key
# ul ******** 37
@lmo
~$ ct a
"""
Eggs
"""
```

Why did the first one fail? Leave the number out and Ostrica tries **42**. It needs **37** to open this disk. A wrong password and a wrong number both give `@key`. That failed check leaves the disk alone.

From now on, use `ul EggBac42 37` to work and `jb EggBac42 37` to remove the lock. After `jb` the number is still 37, so the next restart needs `ok 37`.

## Three ways to use ds

Maybe you only want a look. **Dump Storage** sends all 64 rows to the terminal. It leaves the disk and your session alone.

| Type this | What you see |
| --- | --- |
| `ds` | The bytes on the chip, even while you’re working under `ul`. |
| `ds EggBac42` | A readable copy in the terminal if you locked the disk with that password and 42. |
| `ds EggBac42 37` | The same check and readable view for a disk locked with 37. |

The password forms check the two digits before printing. You can inspect a disk this way even when a damaged file keeps the shell from opening it. Keep the output private. The [guide to reading a dump](disk.md) shows where the files begin.

## Give a locked disk a new salt

Suppose you picked 37 and now want 89. Start with `jb`, even if `ul` already lets you read everything. Wait for each reply before typing the next line.

| Type | Wait for | What just happened |
| --- | --- | --- |
| `jb EggBac42 37` | `@dec` | The whole disk is plain. |
| `sm 89` | `@set` | The first two cells now hold 8 and 9. |
| `pw EggBac42` | `@lck` | Everything is locked again. |
| `ul EggBac42 89` | `@lmo` | You’re back at work. |

Changing just the password? Use `jb` with the old password and salt, skip `sm` and run `pw` with the new password.

> [!IMPORTANT]
> `sm` writes directly to the first two cells. On a locked disk, even during `ul`, that can ruin the first block and leave you unable to get back in. If any step fails, stop and save a raw `ds` before trying another write.

## Which state am I in?

| Where you are | What to do |
| --- | --- |
| You saw `@off` | Send `on` by itself. That’s the only command accepted while off. |
| You see `#` on a plain disk marked 37 | Check it with `ok 37`. |
| You see `#` after locking a default disk | Type `ul EggBac42` with your own password. |
| You see `#` after locking a disk marked 37 | Type `ul EggBac42 37` with your own password. |
| You just saw `@lmo` | Read and edit normally. Use `on` to end the session or `jb` with the credentials to remove the lock. |
| You see `@vol` or you’re unsure | Keep a raw dump. Follow the [safe mode guide](recovery.md) before you change anything. |

## What the lock protects

A locked disk keeps the contents of an unplugged board out of a casual dump. An eight-character password can still be guessed. The two digits give you only 99 choices. Keep an independent copy of anything you care about.

Someone holding the board can erase it with `ns`, replace its software or change stored bytes. The lock can’t prevent that or prove nobody changed a file. The terminal and the serial connection also see the password you type, even though Ostrica prints stars. Turn off local echo and keep terminal logs private.

Locked saves can write more cells than plain saves. A power cut during a rewrite can damage files. Wait for each reply before unplugging the board.

[See a complete session](sessions.md#change-the-salt-and-lock-it-again) · [Look up a reply](errors.md#passwords-and-salts) · [Read about writes](disk.md#the-write-counter) · [Technical references](references.md#disk-format)
