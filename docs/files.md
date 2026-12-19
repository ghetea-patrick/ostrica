# Files, folders and the editor

[Ostrica](../README.md) · [Commands](commands.md) · [Examples](examples.md) · [Messages](errors.md#messages)

Two files called `a` can hold two different breakfasts. Put one at home and the other in D. The prompt tells you which one you’ll get.

> [!TIP]
> Use `ls /` to see folders and `ls ~` to see your notes at home. Those are two different lists.

[Files and folders](#files-and-folders) · [The editor](#the-editor)

## Files and folders

Pick an uppercase letter for a folder and a lowercase letter for a file. That’s the whole naming scheme. You can have `A/a`, `B/a` and `~/a` at the same time. Home is `~`. The folder list lives at `/`.

### Two breakfasts, one letter

```text
~$ ed /a "Egg Bacon"
+a
~$ mk D
+D
~$ cd D
D$ ed ./a "Apple Banana Orange"
+a
D$ ct a
"""
Apple Banana Orange
"""
D$ ct ../a
"""
Egg Bacon
"""
D$ ct /a
"""
Egg Bacon
"""
D$ ls .
a
D$ ls ..
~ D
D$ cd ..
/$ wd
/
/$ ls ~
a
/$ cd
~$
```

The prompt tells you which `a` you’ll get. In `D`, `./a` is fruit. Walk up to the folder list and ask for `a` and you’ll get Egg Bacon.

**When a file path points at the root, Ostrica looks in home.** That gives `/a` and `../a` a place to live while keeping the same disk format. There’s only one copy of `~/a`. `ls /` still lists folders. Use `ls ~` to see the files those shortcuts reach.

| From `D$` | From `~$` | From `/$` | The file you get |
| --- | --- | --- | --- |
| `a`, `./a`, `D/a`, `/D/a` | `D/a`, `/D/a` | `D/a`, `/D/a` | `D/a` |
| `~/a`, `/a`, `../a` | `a`, `./a`, `~/a`, `/a`, `../a` | `a`, `./a`, `~/a`, `/a`, `../a` | `~/a` |

These spellings work everywhere a file goes, including both sides of `pg`, `mv` and `cp`. The same shortcuts work for a program passed to `go` or `zn`.

| Folder argument | Where it goes | Example |
| --- | --- | --- |
| `.` | The folder you’re in | `ls .` |
| `..` | The root index, even from root itself | `cd ..` |
| `/` | The root index | `ls /` |
| `~` | Home, from anywhere | `cd ~` |
| `D` or `/D` | Folder D | `ls /D` |

When a file’s destination is a folder, `cp` and `mv` keep the filename. In `D`, `cp a ..` and `cp a /` both target `~/a`. Use `cp a ../b` to give the copy a new name. The special folders already exist, so `mk /` gives `@dex`. Attempts to remove or rename root or home give `@dpr`.

### Where did the file go?

```text
~$ mk D
+D
~$ ct D/a
@fnf
~$ ct /~/a
@ivp
~$ ct E/a
@dnf
~$ ct D/a/b
@ivp
~$ ed D/a Apple
+a
~$ rm D/a
-a
~$ ct D/a
@dnf
```

There’s only one level of folders. `/~/a`, `D/a/b`, `../../a` and backslashes get `@ivp`. The first `ct D/a` gives `@fnf` because D exists and the file doesn’t. The last gives `@dnf` because D went away with its last file.

### The five empty folders

A file carries its folder letter with it. An empty folder has no file to carry that letter, so Ostrica keeps a little stack of names in the first few bytes of storage. There are **five slots**. Freshly formatted home takes one.

```text
~$ mk A
+A
~$ mk B
+B
~$ mk C
+C
~$ mk D
+D
~$ mk E
@gfu
~$ tc a
+a
~$ mk E
+E
~$ ls /
~ A B C D E
~$ tc C/c
+c
~$ rm C/c
-c
~$ ls /
~ A B D E
```

![Each line shows the first sixteen storage bytes after a command. Bytes 03 through 07 hold the names of up to five empty folders. Adding C/c frees its folder slot.](../images/folders.png)

A stored letter takes one slot. `FF` means a spare slot.

`mk E` ran out of empty-folder slots. There were still 253 file pages free. The first `tc a` gives home a file and frees its slot. That’s all it took for `mk E` to work.

Watch C. Saving `C/c` takes C off the stack and closes the gap. Removing its last file leaves no record of C anywhere. If you were in C, the next prompt would be `/$`. Moving its last file out has the same effect. Home always exists, even after its slot has been reused.

## The editor

`ed a Egg Bacon` writes the whole file in one go. `ed a` opens it for a longer conversation. The editor shows what’s there and waits at the next line number. A new file comes into existence on its first save.

```text
~$ ed a
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | Egg Bacon
#01 | Fruit
#02 | ^z
-
#01 | ^y
#01 | Fruit
#02 | ^s
+a
#02 | Toast
#03 | ^c
........................
~$ ct a
"""
Egg Bacon
Fruit
"""
```

We saved breakfast, added toast and changed our minds. `^c` left both saved lines alone. A lone `-` is the editor acknowledging a line you took back.

| Type and press Enter | Shortcut | What you get |
| --- | --- | --- |
| `^o` | Ctrl+O | Show the visible lines with their numbers, or `@emp` for an empty view. |
| `^z` | Ctrl+Z | Take back the last visible line. |
| `^y` | Ctrl+Y | Restore the next line and print it with its number. |
| `^u` | Ctrl+U | Clear the visible text. You can still redo it. |
| `^s` | Ctrl+S | Write the visible text and stay here. |
| `^q` | Ctrl+Q | Save, then leave on success. |
| `^c` | Ctrl+C | Leave without another save. |

Raw shortcuts act immediately at a clean prompt. If your terminal uses Ctrl+S and Ctrl+Q for flow control, type the caret forms. A control needs a line of its own. To save a literal two-character control as the entire file, use `ed a "^q"` at the shell.

### How much can you undo?

![The editor starts with Egg Bacon and Fruit. Undo moves Fruit to redo. Redo restores it. Clear lets you restore both lines until you type a new line.](../images/history.png)

Undo slides the boundary back one line. Redo slides it forward. All the bytes fit in the same 758-byte work area.

Open the saved file again and try the bottom half of the diagram.

```text
~$ ed a
........................
[^o][^z][^y][^u][^s][^q][^c]
#00 | Egg Bacon
#01 | Fruit
#02 | ^u
-
#00 | ^y
#00 | Egg Bacon
#01 | Toast
#02 | ^y
@emp
#02 | ^o
#00 | Egg Bacon
#01 | Toast
#02 | ^q
+a
........................
```

The new line replaces the old redo history, which is why the second `^y` gets `@emp`. A save keeps history available until you leave the editor. To change a line in the middle, undo back to it, then enter the rest again.

Every interactive line ends in a line feed, even a blank one. Inline `ed` leaves that final byte off. If you append to an inline note, Ostrica adds the missing separator. Undoing that append takes the separator back out too.

> [!NOTE]
> A failed save caused by space or fragmentation leaves you in the editor. Undo a line and try again, or leave with `^c`. A storage failure that takes the filesystem offline ends the session and opens the recovery shell.
