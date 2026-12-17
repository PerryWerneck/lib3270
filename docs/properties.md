# Session properties

These are the facts and settings you can look up for a terminal session. Some of them can also be changed. The first column of each table is the name you use.

For a yes or no property, 1 means yes and 0 means no. `can_paste_next` is listed with those, and it is a count of characters still waiting to be pasted.

Where a setting can be changed only while you are disconnected, the description says so. Where a value can only be looked up, the description says that too.

## Yes or no

| Name | In short | What it means |
| --- | --- | --- |
| `ready` | Terminal is ready | Yes when the status line is clear and you can type. No while the terminal is waiting, locked, or showing an error. |
| `connected` | Connected to the host | Yes after the host has accepted the connection. No while you are disconnected or still opening the connection. |
| `secure` | Connection is secure | Yes when the connection is protected and the host certificate checks out. No for an ordinary connection, or while security is still being checked. |
| `tso` | Host is TSO | Yes when this session is marked for TSO. The usual mainframe setting is also marked for TSO. You can change it only while disconnected. |
| `as400` | Host is AS/400 | Yes when this session is set up for an IBM AS/400. On that host, a PF key also sends PA1. You can change it only while disconnected. |
| `pconnected` | Connection is opening or open | Yes from the moment a connection starts until it ends. This includes the time spent opening the connection and the time you are online. |
| `half_connected` | Still opening the connection | Yes only while the terminal is opening the connection or waiting for the host to accept it. |
| `neither` | Connected, screen mode not chosen | Yes when the host has answered but the session has not yet chosen a 3270 screen or a plain text screen. |
| `ansi` | Plain text terminal | Yes when the session is a simple text terminal instead of a 3270 screen. |
| `tn3270` | 3270 screen session | Yes when you are in a 3270 screen, including the system screen and the application screen. |
| `sscp` | On the system screen | Yes when you are on the system screen, before the application screen is shown. |
| `tn3270e` | On the application screen | Yes when the session is on the full application screen of a TN3270E connection. |
| `e` | Using TN3270E | Yes when the host is using the newer TN3270E connection, even if the application screen is not up yet. |
| `has_selection` | Text is highlighted | Yes when part of the screen is highlighted so you can copy it. |
| `can_paste_next` | Text left to paste | Zero when the last paste finished. Any other number is how many characters are still waiting to be pasted. |
| `starting` | Waiting for the first screen | Yes after you connect, until the host sends the first screen. |
| `formatted` | Screen has fields | Yes when the screen is divided into fields. Some of those fields can be typed in, and some are locked. |
| `oerrlock` | Lock the keyboard on a typing mistake | When this is on, typing in a locked field or making a similar mistake locks the keyboard and shows a message on the status line. When it is off, the terminal only rings the bell. |
| `numericlock` | Numbers-only fields accept numbers | When this is on, a field marked for numbers accepts digits, a minus sign, and a decimal point. Any other character is treated as a typing mistake. |
| `crl_download` | Download the list of cancelled certificates | Yes asks the program to download the list of cancelled security certificates before trusting a secure connection. Change this only while disconnected. |

## Numbers

### The screen

| Name | In short | What it means |
| --- | --- | --- |
| `color_type` | How many colors the screen uses | 16 or 0 means a color screen with 16 colors. 8 means eight colors. 2 means black and white. The usual value is 16. Change this only while disconnected. |
| `model_number` | Screen size model | Chooses the screen size. 2 is 24 rows by 80 columns, 3 is 32 by 80, 4 is 43 by 80, and 5 is 27 by 132. The usual value is 2. Change this only while disconnected. |
| `width` | Columns on the screen | How many characters fit on one row of the screen you are looking at. |
| `height` | Rows on the screen | How many rows are on the screen you are looking at. |
| `max_width` | Widest screen, in columns | The largest number of columns this screen is set up to use. |
| `max_height` | Tallest screen, in rows | The largest number of rows this screen is set up to use. |
| `length` | Character positions on the screen | How many character positions the current screen has. This is the number of rows multiplied by the number of columns. |
| `cursor_address` | Cursor position on the screen | The cursor counted from the first character on the screen. The first position is 0. You can move the cursor by changing this while you are connected. Moving it clears the highlight unless you have chosen to keep the selection. |

### The connection

| Name | In short | What it means |
| --- | --- | --- |
| `cstate` | Where the connection is | A number for the connection. 0 is disconnected. 1 and 2 mean it is still opening. 3 means connected, with no screen mode yet. 4 is a plain text screen. 5 is an older 3270 screen. From 6 on, the host is using TN3270E: 6 is not finished agreeing, 7 is plain text, 8 is the system screen, and 9 is the application screen. |
| `host_type` | Kind of host, as a number | 6 is an IBM mainframe, which is the usual setting. 2 is TSO, 1 is an IBM AS/400, and 0 is VM/CMS. Change this only while disconnected. |
| `ssl_state` | How secure the connection is | A number for the security of the connection. 0 is not secure. 1 is secure and the certificate checks out. 2 is secure, but the certificate is self-signed or the list of cancelled certificates is out of date. 3 means security is still being agreed. 4 means that list is being checked. 5 means the state is not known yet. |
| `auto_reconnect` | Wait before trying to connect again | How long to wait, in thousandths of a second, before trying to connect again after a failure. 5000 means 5 seconds. Use 0 so it does not try again on its own. |
| `auto_disconnect` | Minutes to wait for the host | How many minutes the connection will wait for the host to send something before giving up. Zero means it waits as long as it needs. Change this only while disconnected. |

### The keyboard

| Name | In short | What it means |
| --- | --- | --- |
| `unlock_delay` | Pause before the keyboard unlocks | After you press Enter, Clear, PA, or PF, the keyboard stays locked until the host answers. This is how many thousandths of a second to keep it locked after the host says you can type. The usual value is 350. Use 0 to unlock as soon as the host allows it. |
| `kybdlock` | Why the keyboard is locked | Zero means you can type. Any other number means the keyboard is locked. The status line shows the reason, such as a locked field, a numbers-only field, a full field, not connected, waiting for the host, or a key the host does not accept. |
| `program_message` | Message on the status line | A number for the message on the status line. 0 means the line is clear. Other values are the X messages shown when the keyboard is locked, such as X System, X Wait, X Connected, X Not Connected, X Protected, X Numeric, X Overflow, X Inhibit, X Resolving, and X Connecting. |

## Text

### The host

| Name | In short | What it means |
| --- | --- | --- |
| `url` | Address of the host | The address used to reach the host, such as tn3270://host:23, or tn3270s://host:23 for a secure connection. If none is saved, reading this shows the built-in default address. You can change it only while disconnected. |
| `default_host` | Built-in host address | The host address this program uses when you have not chosen one. You can only look this up. |
| `host_type_name` | Kind of host | The kind of host, written as a name: S390 for a mainframe, TSO, AS400, or VM/CMS. You can change it only while disconnected. |
| `associated_lu` | Name the host gave this session | The name the host assigned to this session. It stays empty until you are connected and the host has given you one. |

### The screen

| Name | In short | What it means |
| --- | --- | --- |
| `model_name` | Name of the screen model | The model name that goes with the screen size, such as 3279-2 for a color screen or 3278-2 for black and white. An E at the end means the screen can use extra features. You can change it only while disconnected, using a model from 2 to 5, written as 2, 3279-2, or 3278-2. |
| `oversize` | Screen larger than the model | A size written as columns times rows, such as 132x43, when you want a screen bigger than the chosen model. It must be at least as wide and as tall as that model, and small enough for the program to show. Change this only while disconnected, and only when the screen allows a larger size. |
| `termtype` | Terminal type told to the host | The terminal name the host was given. If a terminal name is set, that name is used. A screen larger than the model is called IBM-DYNAMIC. Otherwise this is the full model name, such as IBM-3279-2. |
| `termname` | Terminal name for this session | A terminal name saved for this session. When it is filled in, that is the name the host is told. When it is empty, the name comes from the screen model. You can only look this up. |
| `host_charset` | Character set used with the host | How letters and symbols are translated for the host. The usual value is bracket. The program also knows us and cp500. |
| `display_charset` | Character set used on your screen | The character set used to draw the screen on your computer. You can only look this up. |

### Messages and files

| Name | In short | What it means |
| --- | --- | --- |
| `version` | Version of this program | The version number of the terminal library. It is the same for every session. You can only look this up. |
| `revision` | Revision told to the host | The revision the terminal reports when the host asks what software is connected. You can only look this up. |
| `sslmessage` | Short security message | A short sentence about the security of the connection. If there is nothing more specific, it says the connection is insecure. |
| `ssldescription` | Longer security message | A longer explanation of the security of the connection. It is empty when there is nothing extra to say. |
| `tracefile` | File for a detailed trace | The file where a detailed record of the session is written. Setting this name starts that record. |
| `logfile` | File for the session log | The file where session messages are written. Setting this name starts the log. If that file is already more than a day old, it is replaced. |
