# How Ostrica shares the Uno

[Ostrica 2.0](../README.md)  /  [Commands](commands.md)  /  [Examples](examples.md)  /  [Messages](errors.md#messages)

> [!TIP]
> Try [the two-loop session](runs.md#two-copies-of-one-loop) with this page open. Check the first `ps` line against the green cells.

[Processes](#processes) · [Whose turn is it?](#whose-turn-is-it) · [How signals arrive](#how-signals-arrive) · [Why can’t I change this file?](#why-cant-i-change-this-file)

## Processes

There are eight slots. A process gets its own registers, last result, position, tick count, PID, pending signal and exit code. The program itself stays in EEPROM. Two processes running the same file can be at completely different points in it.

PIDs go from 1 to 65535, then wrap around, skipping numbers still in the table. A new launch takes the first unused or dead slot it finds. If you want the details of a finished process, ask `pi` before starting another one.

## Whose turn is it?

An ordinary turn, also called a quantum, is up to **16 completed instructions**. Additions are quick. Waiting for you to type a byte could take all afternoon. They each count as one when they finish.

![Two go launches run 16 instructions each. Enter gives the first process another turn. Stop lets the second run. Continue lets the first resume.](../images/scheduler.png)

For each scheduling pass, Ostrica delivers pending signals, then looks for a runnable slot after the last one used. The search wraps around. A successful `go` or `zn` gives the new process its turn immediately and uses up that pass.

| What just happened | Will another ordinary turn run? |
| --- | --- |
| A shell command, a blank line or a command with bad arguments | Yes, if there’s a runnable process. |
| A launch failed | Yes, under the same rule. |
| A successful launch | The launched process already got this turn. |
| An invalid serial byte or a line that overflowed | No. The shell rejected the line before dispatch. |
| You’re typing at the shell or using the editor | The scheduler waits. Leaving the editor finishes the shell command. |
| A process asked for a byte | Only that process gets the terminal until the read finishes or you kill it. |
| Soft off or recovery | No turns run. Entering recovery discards the old process table. |
| `on`, `ns`, `pw` or a successful `jb` | The old process table is discarded. |

This is cooperative scheduling. There’s no background thread advancing a loop while you’re away. If the prompt comes back and you want to give a program more time, press Enter.

## How signals arrive

`sg 19 1` asks for process 1 to stop. The kernel leaves the request in its slot. At the start of the next scheduling pass it handles signals **before** choosing the next process. That pass usually happens at the end of the command you just sent.

| Number | Name | What it does |
| ---: | --- | --- |
| 9 | KILL | Ends the process with `-9`, just like `kl` |
| 15 | TERM | Ends it with `-15`, just like `ex` |
| 18 | CONT | Lets a stopped process run again |
| 19 | STOP | Pauses a runnable process and keeps its registers |

Each slot holds one pending signal. KILL stays put. Only KILL can replace TERM. Otherwise the most recent request wins. Pausing an already stopped process or continuing a runnable one is harmless. You can only issue shell signals when the shell has the terminal.

If a program is waiting for input, `^c` at its prompt ends that process with `-9`. You get the shell back right away. A pin that was high stays high.

> [!NOTE]
> `ps` and `pi` print a snapshot before the next turn. `R` means runnable, `T` stopped and `D` dead. The position is the next instruction. A PID on its own means a successful launch.

![The line #1 5/5 8 0 means PID 1, position 5 of 5, eight completed instructions and exit code zero.](../images/process.png)

## Why can’t I change this file?

```text
~$ go b
#1
~$ sg 19 1
~$ rm b
@fbu
~$ cp b c
=c
~$ kl 1
1 => -9
~$ rm b
-b
```

Our loop is paused, but it still needs `b` to be there when it wakes up. `rm`, `mv`, an editor save, a new assembly into that name and a rename of the containing folder all respect that lock. You can read the executable or make a copy. Once the last process using `b` has ended, the lock goes away.

[Find a process exit code](errors.md#what-did-it-return) · [See the kernel’s own stop conditions](recovery.md#kernel-panics)
