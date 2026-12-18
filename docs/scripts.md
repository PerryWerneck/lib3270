# Scripts

A script is a plain text file of steps. The terminal runs the steps from the top of the file to the bottom, once. A script connects, waits until the right words are on the screen, and types for you.

The example used here is `testscripts/mvs-admin.script`. It signs on to an MVS system. `testscripts/mvs-user.script` is the same script with a different user and password.

A few words used below:

- The **cursor** is the place where the next character will be typed.
- A **field** is an area on the screen set aside for typing. Some areas are locked. You can read them, and you cannot change them.
- The **host** is the system at the other end of the connection.
- The **status line** is the row under the screen. It shows when the terminal is ready, waiting, or locked.

The names in the first column of each table are what you write in the file. `Wait` and `wait` are the same command. The words you type, and the words you wait for, keep the capitals and spaces you see on the screen.

## How to write a line

Put one command on each line. Empty lines are skipped. Spaces at the start of a line are skipped.

A line that starts with `#` or `;` is a note to yourself. The terminal skips notes. You can also put a note on the same line as a command, after the closing parenthesis:

```
wait(READY) # the application is up
```

Put the opening parenthesis right against the command name, as the sample does. The words inside the parentheses are used exactly as you write them, including spaces. `wait(CURRENT PASSWORD)` looks for one space between the two words.

Leave quote marks out. `input(tso\n)` types `tso` and presses Enter. `input("tso\n")` types the quote marks as well.

A `#` starts a note wherever it appears, so keep `#` out of words you want on the screen. To type a parenthesis, write `\(` or `\)`. A `\` starts a special code, described under [Codes inside input](#codes-inside-input). To type a backslash, write `\\`.

The Tab key in the file is discarded. To move to the next field on the screen, write `\t` inside `input`, or use the command `next-field()`.

## A sign-on, line by line

This is `testscripts/mvs-admin.script` without the license text at the top. `HERC03` and `PASS4U` are the user and password in that sample. In your own file, use your own.

```
fail(LOGON REJECTED)
fail(COMMAND NOT ACCEPTED DURING LOGON)
connect()
input(tso\n)
wait(IKJ56700A)
input(HERC03\n)
wait(CURRENT PASSWORD)
input(PASS4U\n)
wait(Welcome to the TSO system)
input(\n)
wait
input(\n)
```

`fail` names a message that means the sign-on has gone wrong. If either phrase shows up on the screen, the script stops and tells you which phrase it saw. The sample puts these lines first, so a rejection during sign-on ends the script.

`connect()` opens the saved host and turns automatic sign-on off for this connection, so the steps in the file are the sign-on.

`input(tso\n)` types `tso` and presses Enter, which asks the host for TSO.

`wait(IKJ56700A)` pauses until that message is visible. On this host it is the prompt that asks for the user name.

`input(HERC03\n)` types the user name and presses Enter.

`wait(CURRENT PASSWORD)` pauses until the password prompt is visible. `input(PASS4U\n)` types the password and presses Enter.

`wait(Welcome to the TSO system)` pauses until the welcome message is visible.

The last three lines press Enter, wait until the terminal is ready to type, and press Enter again. This host needs that to finish opening the session.

The shape to copy is: name the failure messages, send an answer, then wait for the next prompt before you type anything else.

```
fail(LOGON REJECTED)
connect()
input(tso\n)
wait(USERID)
input(MYUSER\n)
wait(PASSWORD)
input(MYPASS\n)
wait(READY)
```

Copy the words you wait for from the screen, with the same capitals and the same spaces.

## Two ways to start

**The file opens the host.** This is the sample. Run it when you want the file to open the host. `connect()` opens the saved address, or the address you write in the parentheses.

**The host is already open.** Use this when the script starts by itself on the first screen. The file then starts with `fail` and `input`. A `connect()` line in that file closes the connection that just opened, then opens it again.

When the first screen arrives, the terminal can run a script on its own. The file for that is the one named by `LIB3270_AUTOLOGIN_SCRIPT`. Use the second kind of file for it.

Save the script as plain text. The samples end in `.script`. One script runs at a time. Starting another file while that one is still running is refused.

## Commands added for scripts

`fail`, `wait`, and `input` are script commands. `connect` is special in a script, as the table says. Every other name is a terminal command, the same one a person can run from a menu or the keyboard. Those are listed under [Commands from the terminal](#commands-from-the-terminal).

| Command | What it does |
| --- | --- |
| `fail(phrase)` | From this line on, if that phrase is visible, the script stops and names the phrase. You can write several `fail` lines. The check runs before each later step, and again while `wait` is pausing. If a failure phrase and the phrase you are waiting for are both visible, the script stops. |
| `wait(phrase)` | Pause until that phrase is visible anywhere on the screen. The words have to appear together, exactly as written, in text you can read. Hidden text is skipped. If the phrase is already there, the script goes on. If it never appears, the script keeps waiting. |
| `wait` or `wait()` | Pause until the status line is clear and the terminal is ready to type. If it is already ready, the script goes on. |
| `input(text)` | Type `text` at the cursor. The script waits until the keyboard is free before it starts. See the codes below for Enter, Tab, and the PF keys. |
| `connect()` | Open the saved host. The steps in this file do the sign-on. |
| `connect(address)` | Save this address and open it. An ordinary host looks like `tn3270://host:23`. A secure host looks like `tn3270s://host:23`. |

`connect()` needs an address. Use the one already saved for the session, or write one in the parentheses. If a connection is already open, `connect()` closes it and opens this one.

While `wait` is pausing, a lost connection stops the script and shows a message.

## Codes inside input

Inside `input`, a backslash starts a code:

| You write | What the terminal does |
| --- | --- |
| `\n` | Press Enter. The screen is sent to the host. |
| `\t` | Move the cursor to the next place you can type. Same as Tab. `\T` does the same. |
| `\r` | Move the cursor to the beginning of the next line. |
| `\b` | Move the cursor one position to the left. The character stays on the screen. |
| `\f` | Press Clear. The whole screen is erased and the host is told you pressed Clear. |
| `\a` | Ring the bell. |
| `\\` | Type a backslash. |
| `\(` and `\)` | Type a parenthesis. |
| `\pf1` … `\pf24` | Press that PF key. `\pf3` is PF3. `\pf12` is PF12. The number is one or two digits. |

Press a PF key from inside `input`. `input(\pf3)` presses PF3.

Enter, Clear, and a PF key send the screen. If more text follows in the same `input`, the script waits until typing is allowed again, then types the rest. A `fail` phrase on the screen stops the script before that rest is typed.

```
input(MYUSER\n)
```

types the name and presses Enter. To press Enter by itself, write `input(\n)` or `enter()`. The sample uses `\n` after the words it types, because that sends the screen.

PA1, PA2, and PA3 are commands. Write them as their own steps: `PA1()`, `PA2()`, `PA3()`.

## Commands from the terminal

Any command in [Terminal commands](actions.md) can be a step. Write the name, with empty parentheses when you have nothing to add:

```
enter()
next-field()
PA1()
```

Most of those commands ignore words in the parentheses. `paste-from-file(notes.txt)` uses them: it types the contents of that file at the cursor. It waits until the keyboard is free.

These are the ones a script uses most. The page linked above has the full list, including selection and the test screens.

| Command | What it does |
| --- | --- |
| `enter` | Send the screen to the host. |
| `clear` | Erase the whole screen and tell the host that you pressed Clear. |
| `kybdreset` | Clear a stuck keyboard so you can type again. |
| `PA1`, `PA2`, `PA3` | Tell the host you pressed that PA key. What happens next depends on the application. |
| `attn` | Signal the host to stop what it is doing and pay attention to the terminal. |
| `sysreq` | Ask the system for attention, for example to switch between the application and the system screen. |
| `first-field` | Move the cursor to the first place on the screen where typing is allowed. |
| `next-field` | Move the cursor to the next place where typing is allowed. |
| `previous-field` | Move the cursor back to the previous place where typing is allowed. |
| `newline` | Move the cursor to the beginning of the next line. If that spot is locked, it moves to the next place you can type. |
| `erase` | Move the cursor back one position and delete the character that was there. |
| `erase-eof` | Clear the rest of this field, starting at the cursor. |
| `erase-input` | Erase every field you are allowed to change, and move the cursor to the first of them. |
| `up`, `down`, `left`, `right` | Move the cursor one row or one position. |
| `disconnect` | End the current connection. You can reconnect later with the same address. |
| `paste-from-file(file)` | Type the contents of that text file, starting at the cursor. |

If a command needs a connection and there is none, the script opens the saved host and then runs the command. A command that the terminal only offers while you are disconnected causes the script to disconnect, then run the command. A command that moves between fields waits until the screen has fields. `paste-from-file` waits until the keyboard is free.

After a step that sends the screen, the next line runs as soon as that step has been accepted. Write `wait(phrase)` to stay until the reply you expect is visible. That is what the sample does after every Enter.

## When a script stops

The script stops on that line and shows a message. The lines below it are skipped. This happens when:

- A `fail` phrase is visible. The message quotes the phrase.
- The connection drops while `wait` is pausing. The message says the connection was lost.
- The name on the line is unknown. The message names it.
- A command fails. The message names the command.
- `input` cannot type where the cursor is. Move with `first-field` or `next-field` before the `input` line, or clear a stuck keyboard with `kybdreset()`.

A script walks down the file once. To sign on, list the prompts and the answers in order.
