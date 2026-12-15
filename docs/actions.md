# Terminal commands

These are the commands you can run from a menu or a keyboard shortcut while using the terminal. Each command has a short name in the menu and a longer explanation that can appear as a tooltip.

A few words used below:

- The **cursor** is the place where the next character will be typed.
- A **field** is an area on the screen set aside for typing. Some areas are locked. You can read them, and you cannot change them.
- A **highlight** is text you have selected, usually so you can copy it.
- **Ctrl** means the Control key. On a Mac, the same shortcuts use the Command key.

If the keyboard is locked, the terminal is waiting for the host or showing an error on the status line. Many typing and movement commands wait and run as soon as you are allowed to type again. If the keyboard stays locked, use **Reset keyboard**.

## Connecting

These commands open and close the connection.

| Command | What it does |
| --- | --- |
| Reconnect | Connect again to the same host, using the address you used last time. Available while you are disconnected. You need an address already saved. |
| Disconnect | End the current connection. You can reconnect later with the same address. Available while you are connected. |

## Moving the cursor

| Command | Key | What it does |
| --- | --- | --- |
| Up | Up arrow | Move the cursor up one row. From the top row it continues at the bottom. |
| Down | Down arrow | Move the cursor down one row. From the bottom row it continues at the top. |
| Left | Left arrow | Move the cursor one position to the left. At the start of a line it continues at the end of the line above. |
| Right | Right arrow | Move the cursor one position to the right. At the end of a line it continues at the start of the line below. |
| New line | Right Control | Move the cursor to the beginning of the next line. If that spot is locked, it moves to the next place you can type. |
| Previous word | | Move the cursor to the beginning of the previous word you can type in. |
| Next word | Ctrl+Right | Move the cursor to the beginning of the next word you can type in. |
| End of field | | Move the cursor to the first blank after the last character in this field. If the field is full, the cursor stays on the last character. |
| First field | Home | Move the cursor to the first place on the screen where typing is allowed. |
| Next field | Tab | Move the cursor to the next place on the screen where typing is allowed. |
| Previous field | Shift+Tab | Move the cursor back to the previous place where typing is allowed. |
| Backspace | | Move the cursor one position to the left. The character stays on the screen. |

The arrow keys on the numeric keypad do the same as the main arrow keys. Commands that move between fields are available when the screen has fields.

## Selecting text

Shift and an arrow key grows the highlight as the cursor moves. Alt and an arrow key slides the highlight and leaves the text where it is.

| Command | Key | What it does |
| --- | --- | --- |
| Select all | Ctrl+A | Highlight every character on the screen so you can copy it. |
| Select word | | Highlight the word under the cursor. |
| Select field | Ctrl+F | Highlight the field that contains the cursor. |
| Select up | Shift+Up | Move the cursor up one row and add that position to the highlight. |
| Select down | Shift+Down | Move the cursor down one row and add that position to the highlight. |
| Select left | Shift+Left | Move the cursor one position left and add that position to the highlight. |
| Select right | Shift+Right | Move the cursor one position right and add that position to the highlight. |
| Remove selection | Ctrl+U | Remove the highlight from the text you selected. Available while something is highlighted. |
| Reselect | Ctrl+R | Highlight the same area again after the selection was cleared. |
| Move selection up | Alt+Up | Move the highlighted area up one row. The text on the screen stays where it is. |
| Move selection down | Alt+Down | Move the highlighted area down one row. The text on the screen stays where it is. |
| Move selection left | Alt+Left | Move the highlighted area one position to the left. The text on the screen stays where it is. |
| Move selection right | Alt+Right | Move the highlighted area one position to the right. The text on the screen stays where it is. |

The move-selection commands are available while something is highlighted. They stop at the edge of the screen.

## Typing and erasing

The Backspace key runs **Erase**, which deletes a character. The **Backspace** command, listed above, only moves the cursor.

| Command | Key | What it does |
| --- | --- | --- |
| Erase | Backspace | Move the cursor back one position and delete the character that was there. |
| Delete | Delete | Remove the character under the cursor and shift the rest of the field to the left. |
| Delete word | Ctrl+W | Erase the word to the left of the cursor, including the blank space in front of it. The keyboard must be unlocked. |
| Delete field | | Erase everything in the field and leave the cursor at the start of it. |
| Erase to end of field | End | Clear the rest of this field, starting at the cursor. The cursor stays where it is. |
| Erase to end of line | | Clear the rest of this line, starting at the cursor. The cursor stays where it is. |
| Erase input | | Erase every field you are allowed to change, and move the cursor to the first of them. Text you cannot change is left as it is. |
| Paste from file | | Choose a text file and enter its contents on the screen, starting at the cursor. You can also give it a file name. The keyboard must be unlocked. |
| Paste remainder | Shift+Alt+V | Continue a paste that ran out of room, typing the leftover text at the cursor. The keyboard must be unlocked. |
| Duplicate | Shift+* on the numeric keypad | Mark the remainder of this field as a copy of the same field in the previous record, then move to the next field. |
| Field mark | Shift+Home | Type a field-mark character at the cursor. The host uses it to separate values inside a field. |

If you try to change a locked field, the keyboard locks and the status line shows an error. **Reset keyboard** clears that so you can type again.

## Sending keys to the host

| Command | Key | What it does |
| --- | --- | --- |
| Enter | | Send what you have typed and wait for the host to answer. |
| Clear | Alt+F1 | Erase the whole screen and tell the host that you pressed Clear. |
| Reset keyboard | Escape | Clear a stuck keyboard and remove the current selection so you can type again. |
| Attention | Shift+Escape | Signal the host to stop what it is doing and pay attention to the terminal. |
| Break | | Interrupt the host with a break signal. |
| System request | Shift+Print Screen | Ask the system for attention, for example to switch between the application and the system screen. |
| PA1 | Alt+1 | Tell the host you pressed PA1. What happens next depends on the application. |
| PA2 | Alt+2 | Tell the host you pressed PA2. What happens next depends on the application. |
| PA3 | Alt+3 | Tell the host you pressed PA3. What happens next depends on the application. |

PF1 through PF24 are separate keys. What they do depends on the host program you are using.

## Checking the display

These two commands are available only while you are disconnected. They replace the screen with a sample so you can see how characters and colors look.

| Command | What it does |
| --- | --- |
| Test pattern | Show letters, lines, and colors so you can check that the display looks right. |
| Character set | Fill the screen with the letters, numbers, and symbols of the character set in use. |
