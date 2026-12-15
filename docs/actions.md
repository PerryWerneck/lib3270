# lib3270 action table

The built-in actions live in the static array returned by `lib3270_get_actions()` (`src/library/actions/table.c`). The array has 49 named entries and ends with a sentinel whose `name` is `NULL`.

`description` and `describe` are unset on every row, so both are `NULL`. Label and summary strings are wrapped in `N_()` for gettext. An underscore in a label (`_Reconnect`) is a mnemonic marker.

Program function keys are a separate API, `lib3270_pfkey(hSession, n)`. They have no row in this table. On an AS/400 host that call sends PA1 before the PF attention identifier.

## Calling an action

`lib3270_action_get_by_name()` walks the table twice:

1. Case-insensitive exact match (`strcasecmp`).
2. If that fails, a match on letters and digits only (`compare_alnum`). That comparison stops when either string runs out, so a shorter alphanumeric form can hit an earlier row. `"selectfield"` matches `select-field`. A name that matches nothing sets `errno` to `ENOTSUP` and returns `NULL`.

`lib3270_action_activate()` calls the row's `activatable` function. A false result sets `errno` to `EPERM` and does not call `activate`. `lib3270_activate_by_name()` does the lookup, then activate. An unknown name is passed to the session callback `hSession->cbk.action` instead of the table.

`lib3270_action_group_get_activatable()` is separate from the per-row check. It reports whether a whole group is currently usable, for listeners registered with `lib3270_register_action_group_listener()`. A row's `group` and its `activatable` callback usually agree. The exceptions are called out below.

Most handlers return `0` on success and an `errno` value on failure. A few edit keys report a protected field through `operator_error()` and still return `0`. Where a handler does that, the action text says so.

`FAIL_IF_NOT_ONLINE` rejects a `NULL` session with `EINVAL` and a session whose state is below `LIB3270_CONNECTED_INITIAL` with `ENOTCONN`. `FAIL_IF_ONLINE` is the opposite: a connected session returns `EISCONN`.

### Keyboard lock

Many cursor and edit handlers share this pattern when `kybdlock` is set:

- An operator-error lock (`KYBDLOCK_IS_OERR`) is cleared and the action continues. This applies to `next-field`, `previous-field`, and to the one-cell cursor helpers in `cursor.c`.
- Any other lock enqueues the same function with `enq_action()` and returns `0`. The action runs later, when the keyboard unlocks.

Attention-identifier keys (`enter`, `clear`, `sysreq`, `PA1`, `PA2`, `PA3`) treat `KL_OIA_MINUS` as a hard refusal. `enter` and the PA keys return `EPERM`. `clear` and `sysreq` return `0`. Any other lock enqueues the attention identifier.

`key_AID()` is the common sender. In ANSI/NVT mode, Enter becomes a carriage return and a PA key becomes the corresponding ANSI PA sequence. In SSCP-LU mode only Enter and Clear are accepted; another attention identifier sets the minus lock. Otherwise the keyboard goes to wait+locked, insert mode is cleared, modified fields are read, and the controller timer starts.

## Types

| Type | Meaning |
| --- | --- |
| `LIB3270_ACTION_TYPE_GENERIC` | Edit, attention, reset, and test actions |
| `LIB3270_ACTION_TYPE_NAVIGATION` | Cursor and field movement, plus some deletes |
| `LIB3270_ACTION_TYPE_NETWORK` | Connect and disconnect |
| `LIB3270_ACTION_TYPE_SELECTION` | Selection and paste-next |
| `LIB3270_ACTION_TYPE_FILE` | Load a file into the screen |
| `LIB3270_ACTION_TYPE_PRINTER` | Defined, unused by this table |

## Groups

The group value is what `lib3270_action_group_get_activatable()` evaluates.

| Group | Usable when |
| --- | --- |
| `LIB3270_ACTION_GROUP_NONE` | The session pointer is non-NULL. No listener fan-out. |
| `LIB3270_ACTION_GROUP_ONLINE` | `lib3270_is_connected`: connection state is at least `LIB3270_CONNECTED_INITIAL` |
| `LIB3270_ACTION_GROUP_OFFLINE` | `lib3270_is_disconnected`: state is `LIB3270_NOT_CONNECTED` |
| `LIB3270_ACTION_GROUP_SELECTION` | Online and `hSession->selected` is set |
| `LIB3270_ACTION_GROUP_LOCK_STATE` | Online and `kybdlock` is clear |
| `LIB3270_ACTION_GROUP_FORMATTED` | Online and the screen has field attributes |
| `LIB3270_ACTION_GROUP_COPY` | Online and a copy buffer is stored. No row in this table uses it. `paste-next` notifies it when the leftover paste buffer changes. |

## Accelerators

`keys` is a GTK accelerator string. A comma separates alternatives. `<Primary>` is Control on Windows and Linux and Command on macOS. `NULL` means no default binding. `erase-input` stores an empty string rather than `NULL`.

Icon names are Freedesktop icon names. A missing icon is `NULL`.

## Catalog

| Name | Type | Group | Keys | Icon | Handler |
| --- | --- | --- | --- | --- | --- |
| `reconnect` | network | offline | | `connect` | `connect_host` |
| `disconnect` | network | online | | `disconnect` | `lib3270_session_disconnect` |
| `up` | navigation | online | `Up`, `KP_Up` | `go-up` | `lib3270_cursor_up` |
| `down` | navigation | online | `Down`, `KP_Down` | `go-down` | `lib3270_cursor_down` |
| `left` | navigation | online | `Left`, `KP_Left` | `go-previous` | `lib3270_cursor_left` |
| `right` | navigation | online | `Right`, `KP_Right` | `go-next` | `lib3270_cursor_right` |
| `newline` | navigation | online | `Control_R` | | `lib3270_newline` |
| `previous-word` | navigation | online | | | `lib3270_previousword` |
| `next-word` | navigation | online | `<Primary>Right` | | `lib3270_nextword` |
| `paste-from-file` | file | lock | | `document-load` | `paste_file` |
| `select-all` | selection | online | `<Primary>a` | `edit-select-all` | `lib3270_select_all` |
| `unselect` | selection | selection | `<Primary>u` | | `lib3270_unselect` |
| `reselect` | selection | online | `<Primary>r` | | `lib3270_reselect` |
| `select-word` | selection | online | | | `lib3270_select_word` |
| `select-up` | selection | online | `<Shift>Up` | | `select_up` |
| `select-down` | selection | online | `<Shift>Down` | | `select_down` |
| `select-left` | selection | online | `<Shift>Left` | | `select_left` |
| `select-right` | selection | online | `<Shift>Right` | | `select_right` |
| `selection-up` | selection | selection | `<Alt>Up` | | `selection_up` |
| `selection-down` | selection | selection | `<Alt>Down` | | `selection_down` |
| `selection-left` | selection | selection | `<Alt>Left` | | `selection_left` |
| `selection-right` | selection | none | `<Alt>Right` | | `selection_right` |
| `select-field` | selection | formatted | `<Primary>f` | | `lib3270_select_field` |
| `field-end` | navigation | formatted | | | `lib3270_fieldend` |
| `first-field` | navigation | formatted | `Home` | `go-first` | `lib3270_firstfield` |
| `next-field` | navigation | formatted | `Tab` | `go-next` | `lib3270_nextfield` |
| `previous-field` | navigation | formatted | `<Shift>ISO_Left_Tab` | `go-previous` | `lib3270_previousfield` |
| `delete-word` | navigation | lock | `<Primary>w` | | `lib3270_deleteword` |
| `delete-field` | navigation | formatted | | | `lib3270_deletefield` |
| `erase-input` | generic | formatted | `""` | `edit-clear` | `lib3270_eraseinput` |
| `erase-eof` | generic | formatted | `End` | | `lib3270_eraseeof` |
| `erase-eol` | generic | online | | | `lib3270_eraseeol` |
| `erase` | generic | online | `BackSpace` | | `lib3270_erase` |
| `clear` | generic | online | `<Alt>F1` | `edit-clear-all` | `lib3270_clear_aid_key` |
| `enter` | generic | online | | `ok` | `lib3270_enter` |
| `kybdreset` | generic | online | `Escape` | | `lib3270_kybdreset` |
| `delete` | generic | online | `Delete` | | `lib3270_delete` |
| `dup` | generic | online | `<Shift>KP_Multiply` | | `lib3270_dup` |
| `fieldmark` | generic | online | `<Shift>Home` | | `lib3270_fieldmark` |
| `backspace` | navigation | online | | | `lib3270_backspace` |
| `attn` | generic | online | `<shift>Escape` | | `lib3270_attn` |
| `break` | generic | online | | | `lib3270_break` |
| `paste-next` | selection | lock | `<shift><alt>v` | `edit-paste` | `lib3270_paste_next` |
| `sysreq` | generic | online | `<shift>Print` | | `lib3270_sysreq` |
| `testpattern` | generic | offline | | | `lib3270_screen_display_pattern` |
| `charsettable` | generic | offline | | | `lib3270_screen_display_charset` |
| `PA1` | generic | online | `<Alt>1` | | `pa1` |
| `PA2` | generic | online | `<Alt>2` | | `pa2` |
| `PA3` | generic | online | `<Alt>3` | | `pa3` |

`selection-right` leaves `group` unset, so the value is `LIB3270_ACTION_GROUP_NONE`. Its `activatable` callback is still `lib3270_get_has_selection`. `attn`, `paste-next`, and `sysreq` store the modifier names in lowercase (`<shift>`, `<alt>`); the other rows use `<Shift>`, `<Alt>`, and `<Primary>`.

## Network

### reconnect

Label `_Reconnect`. Summary: reconnect to the same host. Activatable when `lib3270_allow_connect` is true.

`connect_host()` calls `lib3270_session_connect()` with `hSession->connection.timeout`. A new session starts that timeout at 10 seconds, and a successful call stores the same value back into `connection.timeout`.

`lib3270_allow_connect` fails, and sets `errno`, when auto-reconnect is already running (`EBUSY`), the session is not disconnected (`EISCONN`), or `connection.url` is empty (`ENODATA`). Connect itself returns `ENODATA` for an empty URL and `EINVAL` when the URL has no scheme or no host. The URL is parsed for scheme, host, and port, then the TCP (and TLS, when the scheme asks for it) handshake starts.

### disconnect

Label `_Disconnect`. Summary: disconnect from host. Activatable while `lib3270_is_connected` is true.

Calls `lib3270_session_disconnect()`, which closes the connection with reason code 0 (`connection_close`).

## Cursor movement

### up, down, left, right

Summaries: cursor one position up, down, left, or right. Activatable while connected.

Each one calls `lib3270_cursor_move()` with a delta of 1 on one axis, 0 on the other, and `selecting` clear:

| Action | Call |
| --- | --- |
| `up` | `lib3270_cursor_move(h, -1, 0, 0)` |
| `down` | `lib3270_cursor_move(h, 1, 0, 0)` |
| `left` | `lib3270_cursor_move(h, 0, -1, 0)` |
| `right` | `lib3270_cursor_move(h, 0, 1, 0)` |

On a connected session that call returns `EINVAL`. `lib3270_cursor_move` rejects the request unless both the row delta and the column delta are non-zero, and the move loop is `while (rows && cols)`, so a one-axis move never enters it.

The one-cell helpers in `src/library/cursor.c` (`cursor_up`, `cursor_down`, `cursor_left`, `cursor_right`) are what those summaries describe, and they are only reached from that loop:

- Up and down wrap at the top and bottom of the screen.
- Left and right wrap through the buffer (`DEC_BA` / `INC_BA`). With `X3270_DBCS` they skip the other half of a DBCS cell.
- A flipped screen swaps the meaning of left and right.
- ANSI/NVT mode sends the corresponding ANSI cursor sequence.
- An operator-error lock is cleared. Any other lock enqueues the helper.

Those helpers write the address through `do_move()`, which assigns `cursor_addr` when the new address is negative or already equal to the cursor, and does not emit the cursor-move callback. Field and edit actions use the internal `cursor_move()` instead, which stores a new in-range address and does emit the callback.

A move that reached the tail of `lib3270_cursor_move` with `selecting` clear would drop the current selection unless `LIB3270_TOGGLE_KEEP_SELECTED` is on.

### newline

Label `New line`. Summary: cursor to the first field on the next line, or on a later line. Key `Control_R`. Activatable while connected.

Requires an online session. A locked keyboard enqueues the action. ANSI/NVT sends a line feed. Otherwise the cursor goes to column 0 of the next row, wrapping to the top of the screen. If that cell sits inside an unprotected field, it stays there. If the cell is a field attribute or the field is protected, the cursor moves to the next unprotected field.

### previous-word

Label `Previous word`. Summary: cursor to previous word. Activatable while connected.

Requires an online session. A locked keyboard enqueues the action. ANSI/NVT and an unformatted screen return 0. On a formatted screen the cursor moves to the first character of the previous word in an unprotected field. Space and null are the separators. A protected field is skipped. If the cursor is already inside a word, that word is skipped first.

### next-word

Label `Next word`. Summary: cursor to next unprotected word. Key `<Primary>Right`. Activatable while connected.

Same online, lock, ANSI, and unformatted behavior as `previous-word`. From a field attribute or a protected field, the cursor jumps to the next unprotected word, wrapping the screen. Inside an unprotected field it goes to the next word in that field, or to the first space or null after the current word, or to the next unprotected word if this field has nothing further.

### backspace

Label `Back space`. Summary: 3270-style backspace. No default key. `BackSpace` is bound to `erase`. Activatable while connected.

Requires an online session. A locked keyboard enqueues the action. ANSI/NVT sends an erase. With the reverse toggle on, the character at the cursor is deleted. On a flipped screen the cursor moves one buffer cell backward. Otherwise the cursor moves left one cell, skipping a DBCS pair when `X3270_DBCS` is enabled, and the screen is redrawn. This path uses the internal `cursor_move()`, so the address and the cursor callback are updated.

## File

### paste-from-file

Label `Paste from file`. Summary: paste from text file. Icon `document-load`. Activatable while the keyboard is unlocked (`lib3270_keyboard_is_unlocked`: connected and `kybdlock` clear).

`paste_file()` calls `lib3270_load(hSession, NULL)`. The `NULL` filename is forwarded to the session load callback, which is the UI hook for choosing a file. The call requires an online session (`ENOTCONN` or `EINVAL` from `check_online_session`).

## Selection

Selection drawing goes through `do_select()`. The rectangle-select toggle (`LIB3270_TOGGLE_RECTANGLE_SELECT`) chooses a rectangle versus a linear range for `reselect` and for a cursor move that is selecting. Moving an existing selection keeps the rectangle flag already stored on the session (`hSession->rectsel`).

### select-all

Label `Select all`. Key `<Primary>a`. Icon `edit-select-all`. Activatable while connected.

Selects every cell from address 0 through `rows * cols - 1`, as a linear range.

### unselect

Label `Remove selection`. Key `<Primary>u`. Activatable while `lib3270_get_has_selection` is true (online, and `selected` is set).

Clears `selected`, strips `LIB3270_ATTR_SELECTED` from every selected cell, tells the UI the selection is gone, and notifies `LIB3270_ACTION_GROUP_SELECTION`. Returns 0 when nothing was selected.

### reselect

Label `Reselect`. Key `<Primary>r`. Activatable while connected.

Restores the saved `select.start` / `select.end` range, using the rectangle-select toggle. Returns 0 when that range is empty (`start == end`) or a selection is already active.

### select-word

Label `Select word`. Activatable while connected.

Selects the word under the cursor. The bounds walk the display character (`text[].chr`) with `isspace`, so the split is on the decoded screen text. A negative address means the cursor. An address past the screen returns `EINVAL`. A disconnected session returns `ENOTCONN` from the bounds call; the action gate already requires a connection. The stored range is inclusive. When the word stops before the last cell, the end is the last non-space cell. When the word runs through the last cell, the end stored is `rows * cols`, one past the last cell, and `do_select()` accepts that value. After the selection is drawn, `word_selected` runs so the UI can test the word as a URL.

### select-up, select-down, select-left, select-right

Labels: `Select UP`, `Select Down`, `Select Left`, `Select right`. Summaries say the cursor moves one cell and extends the selection. The `select-right` summary string in the table is `"Move cursor rigth and select"`. Keys are Shift plus the arrow key. Activatable while connected.

Each wrapper calls `lib3270_cursor_move()` with the same one-axis delta as `up` / `down` / `left` / `right` and `selecting` set:

| Action | Call |
| --- | --- |
| `select-up` | `lib3270_cursor_move(h, -1, 0, 1)` |
| `select-down` | `lib3270_cursor_move(h, 1, 0, 1)` |
| `select-left` | `lib3270_cursor_move(h, 0, -1, 1)` |
| `select-right` | `lib3270_cursor_move(h, 0, 1, 1)` |

On a connected session these return `EINVAL` for the same reason as the plain cursor actions.

The selecting block after that check would extend the range from the previous anchor: moving backward selects from the new cursor through the old selection end (or the old cursor, if nothing was selected); moving forward selects from the old selection start (or the old cursor) through the new cursor. The rectangle-select toggle applies. That block is past the zero-delta rejection, so these four actions do not reach it.

### selection-up, selection-down, selection-left, selection-right

Labels and summaries: move the selection up, down, left, or right. Keys are Alt plus the arrow key. Activatable while a selection exists.

`lib3270_move_selection()` shifts both edges of the current selection by one row or one column. The screen text stays where it is. The cursor moves to the new `select.end`. The existing rectangle flag is kept.

Returns `ENOENT` when nothing is selected or the range is empty (`start == end`). Returns `EINVAL` when the shift would leave the screen: up from the first row, down from the last row, left from column 0, or right from the last column.

`selection-up`, `selection-down`, and `selection-left` belong to `LIB3270_ACTION_GROUP_SELECTION`. `selection-right` does not set `group`, so it is `LIB3270_ACTION_GROUP_NONE` and selection-group listeners are not tied to that row. Activation still requires a selection, because `activatable` is `lib3270_get_has_selection`.

### select-field

Label `Select field`. Summary string: `Select Field`. Key `<Primary>f`. Activatable while the screen is formatted.

Selects the field that contains the cursor, as a linear range. The start is the first data cell, the cell after the field attribute. The end is that start plus the field length, inclusive, and it is capped at the last screen cell. Field length counts data cells up to the next field attribute, so when the sum still fits, the end lands on that next attribute. `lib3270_select_field()` ignores the status from the bounds lookup and returns 0.

## Field navigation

These four require a formatted screen to be activatable (`lib3270_is_formatted`). The handlers still check the keyboard lock and the online state themselves.

### field-end

Label `Field end`. Summary: move to the first blank after the last non-blank in the field.

Moves to the first space or null after the last non-blank cell in the current field. A field that is full lands on its last character. An empty field lands on its first data cell. A protected field, or the cursor sitting on the field attribute, returns `EPERM`. An unformatted screen or ANSI/NVT returns `ENOTSUP`. A locked keyboard enqueues the action.

### first-field

Label `First field`. Summary: move to the first unprotected field on the screen. Key `Home`. Icon `go-first`.

A locked keyboard always enqueues, including an operator-error lock. ANSI/NVT sends the ANSI home sequence. An unformatted screen puts the cursor at address 0. A formatted screen moves to the next unprotected field after the last cell, which wraps to the first unprotected field.

### next-field

Label `Next field`. Summary: move to the next unprotected field. Key `Tab`. Icon `go-next`.

An operator-error lock is cleared. Any other lock enqueues the action. ANSI/NVT sends a tab. Otherwise the cursor moves to the next unprotected field after the current address, wrapping the screen.

### previous-field

Label `Previous field`. Summary: move to the previous unprotected field. Key `<Shift>ISO_Left_Tab`. Icon `go-previous`.

Same lock handling as `next-field`. Outside 3270 mode the function returns 0. Otherwise it walks backward to the start of the previous unprotected field, skipping a field that has no data cell. If the walk circles the whole screen without finding one, the cursor goes to address 0.

## Erase and delete

### delete-word

Label `Delete word`. Summary: backspace until the cursor hits the front of a word. Key `<Primary>w`. Type is navigation. Activatable while the keyboard is unlocked, so the action table will not run it during a lock. A direct `lib3270_deleteword()` call still enqueues when the keyboard is locked.

This is the Unix `^W` behavior. ANSI/NVT sends a word-erase. An unformatted screen returns 0. A protected field, or the cursor on a field attribute, raises an operator error and returns `EPERM`. Otherwise it destructively backspaces across spaces and nulls to the left of the cursor, then across the word, and stops on the separator. The screen is redrawn.

### delete-field

Label `Delete field`. Summary string is `Delete field`. Type is navigation. Activatable on a formatted screen.

This is the Unix `^U` behavior. A locked keyboard enqueues the action. ANSI/NVT sends a kill. An unformatted screen returns 0. A protected field, or the cursor on a field attribute, raises an operator error and returns `EPERM`. Otherwise the whole field is filled with nulls, the modified-data tag is set, and the cursor is left on the first data cell.

### erase-input

Label `Erase input`. Summary: erase all unprotected fields. Icon `edit-clear`. The `keys` field is an empty string. The group is formatted, and the `activatable` callback is `lib3270_is_connected`, so the action runs on a connected unformatted screen as well.

A locked keyboard enqueues the action. ANSI/NVT returns 0. On a formatted screen every unprotected field is filled with nulls, its modified-data tag is cleared, and the cursor moves to the first unprotected field (address 0 if every field is protected). On an unformatted screen the controller buffer is cleared and the cursor goes to address 0.

### erase-eof

Label `Erase EOF`. Summary: erase end of field. Key `End`. Activatable on a formatted screen. The handler itself also accepts an unformatted screen; the action gate is what limits it to a formatted one.

A locked keyboard enqueues the action. ANSI/NVT returns 0. A protected field, or the cursor on a field attribute, raises an operator error and returns `EPERM`. From the cursor, cells are set to null up to the next field attribute. On an unformatted screen the erase runs to the end of the screen. A formatted screen sets the modified-data tag. With `X3270_DBCS`, an SI is put back if the cursor was inside a DBCS subfield.

### erase-eol

Label `Erase EOL`. Summary: erase end of line. Activatable while connected.

Same lock, ANSI, protected-field, and DBCS behavior as `erase-eof`. The erase also stops at the end of the current line. On a formatted screen that is the next field attribute or the end of the line, whichever comes first. On an unformatted screen it is the end of the line only.

### erase

Label `Erase`. Summary string is `Erase`. Key `BackSpace`. Activatable while connected.

Destructive backspace, the Unix erase key. A locked keyboard enqueues the action. ANSI/NVT sends an erase. A protected field, or the cursor on the field attribute, raises an operator error and returns 0. Otherwise the cursor moves left and that character is deleted (the same shift-left used by `delete`). With `X3270_DBCS` the cursor steps off an SI or the right half of a DBCS character first, and a leftover SO/SI pair is removed after the delete.

### clear

Label `Clear`. Summary: Clear AID key. Key `<Alt>F1`. Icon `edit-clear-all`. Activatable while connected.

`KL_OIA_MINUS` returns 0. Any other lock, while the session is connected, enqueues the action. ANSI/NVT sends the ANSI clear sequence. Otherwise the buffer address is set to 0, the controller buffer is cleared, the cursor moves to 0, and a connected session sends the Clear attention identifier.

### delete

Label `Delete`. Summary string is `Delete`. Key `Delete`. Activatable while connected.

Deletes the character at the cursor and shifts the rest of the field left, null-filling the end. Sets the modified-data tag. A locked keyboard enqueues the action. ANSI/NVT sends DEL (`0x7F`). A field attribute or a protected field raises an operator error and `lib3270_delete()` returns 0. An SO or SI is deleted only together with the matching partner. A DBCS character deletes both halves. On an unformatted screen, a delete in the last column of the line changes nothing. With the reverse toggle on, the cursor also steps left when the previous cell is not a field attribute.

### dup

Label `Dup`. Summary: DUP key. Key `<Shift>KP_Multiply`. Activatable while connected.

A locked keyboard enqueues the action. ANSI/NVT returns 0. Otherwise the EBCDIC DUP character is inserted at the cursor and, when that insert succeeds, the cursor moves to the next unprotected field.

### fieldmark

Label `FM key`. Summary: Field Mark. Key `<Shift>Home`. Activatable while connected.

A locked keyboard enqueues the action. ANSI/NVT returns 0. Otherwise the EBCDIC field-mark character is inserted at the cursor.

## Attention and keyboard state

### enter

Label `Enter`. Summary: send an Enter action. Icon `ok`. No default key in the table. Activatable while connected.

Requires an online session. `KL_OIA_MINUS` returns `EPERM`. Any other lock enqueues Enter. Otherwise `key_AID()` sends `AID_ENTER` (carriage return in ANSI/NVT).

### kybdreset

Label `Reset`. Summary: reset keyboard lock. Key `Escape`. Activatable while connected.

Clears the selection (`lib3270_unselect`), then runs an explicit keyboard reset:

- Insert mode is turned off.
- Typeahead or a half-composed key is flushed. If there was typeahead, the reset stops there.
- A disconnected session stops after insert mode is cleared.
- A connected session cancels a deferred unlock and unlocks the keyboard immediately, because this reset is explicit.
- The operator-information area is reset and the pointer is set back to the unlocked shape.

The function returns 0.

### attn

Label `Attn`. Summary: ATTN key, per RFC 2355; sends IP regardless. The accelerator string is `<shift>Escape`, with a lowercase modifier name. Activatable while connected.

Requires 3270, TN3270E, or SSCP mode (`IN_3270`). Anything else returns `ENOTCONN`. Sends TELNET IAC IP (`net_interrupt`). The keyboard lock is not consulted.

### break

Label `Break`. Summary string is `Break`. Activatable while connected.

Same `IN_3270` check as `attn`, with the same `ENOTCONN` result. Sends TELNET IAC BREAK (`net_break`).

### sysreq

Label `Sys Req`. Summary: Sys Request. The accelerator string is `<shift>Print`. Activatable while connected.

Requires an online session. ANSI/NVT returns 0. In TN3270E mode (`IN_E`, and a build with `X3270_TN3270E`) it calls `net_abort()`. That sends TELNET IAC AO only when the TN3270E SYSREQ function was negotiated and the submode is 3270 or SSCP-LU. A 3270 submode then switches locally to SSCP-LU. An SSCP-LU submode switches back to 3270 when the session is bound, or when BIND-IMAGE was not negotiated. The NVT and unset TN3270E submodes send nothing. Outside that TN3270E path this is the SysReq attention identifier: `KL_OIA_MINUS` returns 0, any other lock enqueues it, and an unlocked keyboard sends `AID_SYSREQ`.

### paste-next

Label `Paste next`. Summary string is `Paste next`. Icon `edit-paste`. The accelerator string is `<shift><alt>v`. Type is selection. Activatable while the keyboard is unlocked.

Pastes the tail saved by an earlier paste that did not fit in the field. Requires an online session. With no leftover buffer the terminal bell rings and the function returns 0. Otherwise `lib3270_paste_text()` inserts the saved text. A paste that still does not fit stores a new tail and notifies `LIB3270_ACTION_GROUP_COPY`. When the tail is fully consumed, that group is notified again.

### PA1, PA2, PA3

Summaries: Program Action 1, 2, and 3. Keys `<Alt>1`, `<Alt>2`, `<Alt>3`. Activatable while connected.

Each wrapper calls `lib3270_pakey()` with 1, 2, or 3. The session must be online. A key outside `1 .. PA_SZ` returns `EINVAL`. `KL_OIA_MINUS` returns `EPERM`. Any other lock enqueues the translated PA attention identifier. An unlocked keyboard sends it through `key_AID()`.

The label stored for `PA2` and for `PA3` is `PA1`. The summaries name the key correctly.

## Offline test screens

Both actions are activatable only while disconnected (`lib3270_is_disconnected`). The handlers repeat that check with `FAIL_IF_ONLINE`.

### testpattern

Label `Test pattern`. Summary: show test pattern.

Fills the whole screen (`max.rows * max.cols`) by repeating two sequences: APL/CG line-drawing and symbol bytes, then a Latin-1 and EBCDIC text sample. Foreground runs from blue toward white. Background is white when the foreground is black, and black otherwise. Graphic rendition cycles through plain, underline, and blink. The screen is then redrawn.

### charsettable

Label `Charset table`. Summary: show charset table.

Clears the screen and draws, from the left margin:

- The display charset name and the host charset name.
- `abcdefghijklmnopqrstuvwxyz`, `ABCDEFGHIJKLMNOPQRSTUVWXYZ`, and `0123456789`, converted into the host code page.
- A row of EBCDIC bytes for a Latin-1 sample (`çÇ ãõÃÕ áéíóú ÁÉÍÓÚ âêîôû ÂÊÎÔÛ ºª§`).

When the display charset is UTF-8, that sample is also written as UTF-8 through `asc2ebc`. For another display charset, and when iconv is available, the sample is converted from UTF-8 first and then written the same way. A failed conversion is logged and that extra row is skipped. The screen is then redrawn.
