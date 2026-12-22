/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright (C) 2008 Banco do Brasil S.A.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once
#include <lib3270/properties.h>

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Kind of action, used to group commands in the user interface.
typedef enum _lib3270_action_type {
	LIB3270_ACTION_TYPE_GENERIC,				///< @brief Action with no more specific kind.
	LIB3270_ACTION_TYPE_NAVIGATION,				///< @brief Cursor and field movement.
	LIB3270_ACTION_TYPE_NETWORK,				///< @brief Open or close the host connection.
	LIB3270_ACTION_TYPE_SELECTION,				///< @brief Highlight text or change the selection.
	LIB3270_ACTION_TYPE_FILE,					///< @brief Load or save a file.
	LIB3270_ACTION_TYPE_PRINTER,				///< @brief Print the screen.

	LIB3270_ACTION_CUSTOM						///< @brief Number of type values above. Not a type stored on an action.
} LIB3270_ACTION_TYPE;

/// @brief Condition that decides whether actions in the group can run.
///
/// @c lib3270_action_group_get_activatable() applies the test for the group.
/// Listeners registered for the group run when the session reports that the
/// condition may have changed.
typedef enum _lib3270_action_group {
	LIB3270_ACTION_GROUP_NONE,					///< @brief No extra condition. Ready for any session handle.
	LIB3270_ACTION_GROUP_ONLINE,				///< @brief Connected. The state is @c LIB3270_CONNECTED_INITIAL or later.
	LIB3270_ACTION_GROUP_OFFLINE,				///< @brief No socket. The state is @c LIB3270_NOT_CONNECTED. Connecting and pending are neither offline nor online.
	LIB3270_ACTION_GROUP_SELECTION,				///< @brief Text is highlighted.
	LIB3270_ACTION_GROUP_LOCK_STATE,			///< @brief Connected and the keyboard lock word is clear.
	LIB3270_ACTION_GROUP_FORMATTED,				///< @brief Connected and the screen has input fields.
	LIB3270_ACTION_GROUP_COPY,					///< @brief @c lib3270_set_has_copy() has marked text as available to paste.

	LIB3270_ACTION_GROUP_CUSTOM					///< @brief Number of group values above. Not a group that can be notified.
} LIB3270_ACTION_GROUP;

/// @brief One named operation the session can run.
///
/// The table from @c lib3270_get_actions() ends with an entry whose @c name
/// is NULL. @c label, @c summary, and @c description are gettext keys.
/// An underscore in @c label is a mnemonic.
typedef struct _lib3270_action {
	const char * name;									///< @brief Lookup name. See @c lib3270_action_get_by_name().
	const char * label;									///< @brief Short menu label. An underscore marks the mnemonic.
	const char * icon;									///< @brief Icon name, or NULL when the action has none.
	const char * summary;								///< @brief One-line explanation.
	const char * description;							///< @brief Longer explanation.

	LIB3270_ACTION_GROUP group;							///< @brief Condition that decides when the action is offered.
	LIB3270_ACTION_TYPE type;							///< @brief Kind of action.

	int (*activate)(H3270 *hSession, const char *arg);	///< @brief Run the action. @a arg may be NULL. Most actions ignore it.
	int (*activatable)(const H3270 *);					///< @brief Nonzero when @c lib3270_action_activate() may run the action.

	const char *keys;									///< @brief Default accelerators, or NULL when there is no default key.
} LIB3270_ACTION;

/// @brief Report whether actions in a group can run.
///
/// @c LIB3270_ACTION_GROUP_NONE is ready for any session handle.
/// @c LIB3270_ACTION_GROUP_ONLINE is ready when the connection state is
/// @c LIB3270_CONNECTED_INITIAL or later. @c LIB3270_ACTION_GROUP_OFFLINE is
/// ready only in @c LIB3270_NOT_CONNECTED, so a session that is still
/// connecting is in neither group.
/// @c LIB3270_ACTION_GROUP_SELECTION follows @c lib3270_get_has_selection().
/// @c LIB3270_ACTION_GROUP_LOCK_STATE follows @c lib3270_keyboard_is_unlocked().
/// @c LIB3270_ACTION_GROUP_FORMATTED follows @c lib3270_is_formatted().
/// @c LIB3270_ACTION_GROUP_COPY follows the flag set by @c lib3270_set_has_copy().
///
/// @param hSession	Session handle.
/// @param group	Group to test.
///
/// @return Nonzero when the group's test passes. Zero when @a hSession is
/// NULL, @a group is @c LIB3270_ACTION_GROUP_CUSTOM or larger, or the test fails.
LIB3270_EXPORT int lib3270_action_group_get_activatable(const H3270 *hSession, const LIB3270_ACTION_GROUP group);

/// @brief Tell listeners that a group's state may have changed.
///
/// Each callback registered for @a group is called as @c func(hSession, data),
/// with the pointer stored by @c lib3270_action_group_add_listener(). The next
/// listener is remembered before the call, so the callback may remove itself.
/// @c LIB3270_ACTION_GROUP_CUSTOM and any larger value are ignored.
///
/// @param hSession	Session handle.
/// @param group	Group whose listeners should run.
LIB3270_EXPORT void lib3270_action_group_notify(H3270 *hSession, LIB3270_ACTION_GROUP group);

/// @brief Register a callback for one action group.
///
/// @a func is invoked from @c lib3270_action_group_notify() with the session
/// and @a data. The returned pointer is the id that removes this callback.
///
/// @param hSession	Session handle.
/// @param group	Group to watch.
/// @param func		Callback. The first argument is the session. The second is @a data.
/// @param data		Pointer passed back to @a func. May be NULL.
///
/// @return Listener id, or NULL when @a group is @c LIB3270_ACTION_GROUP_CUSTOM or larger.
LIB3270_EXPORT const void * lib3270_action_group_add_listener(H3270 *hSession, LIB3270_ACTION_GROUP group, void (*func)(H3270 *, void *),void *data);

/// @brief Remove one group listener.
///
/// @a id must be a pointer returned by @c lib3270_action_group_add_listener()
/// for the same @a group. An id that is not on that list is ignored, as is a
/// group of @c LIB3270_ACTION_GROUP_CUSTOM or larger. The id is freed and
/// must not be used again.
///
/// @param hSession	Session handle.
/// @param group	Group the listener was added to.
/// @param id		Listener id from @c lib3270_action_group_add_listener().
LIB3270_EXPORT void lib3270_action_group_remove_listener(H3270 *hSession, LIB3270_ACTION_GROUP group, const void *id);

/// @brief Run a named action.
///
/// The name is resolved with @c lib3270_action_get_by_name(). A match is run
/// through @c lib3270_action_activate(), which forwards @a arg.
///
/// When no built-in action matches, the session action callback is called
/// with @a name and @a arg. The callback installed for a new session returns
/// @c ENOENT. A program that replaces the callback chooses the return value.
/// @c lib3270_action_get_by_name() sets @c errno to @c ENOTSUP before that
/// callback runs; the default callback then replaces @c errno with @c ENOENT.
///
/// @param hSession	Session handle.
/// @param name		Action name. See @c lib3270_action_get_by_name() for how names match.
/// @param arg		Text for an action that reads it, or NULL. Keyboard actions ignore it.
///
/// @return The action's return code, @c EPERM when a matched action is disabled,
/// or the session callback's return code when the name is not in the table.
///
/// @retval EPERM	The name matched an action whose activatable callback returned zero.
/// @retval ENOENT	No built-in action matched and the default session callback ran.
///
/// @see lib3270_action_activate
/// @see lib3270_action_get_by_name
LIB3270_EXPORT int lib3270_action_activate_by_name(H3270 *hSession, const char *name, const char *arg);

/// @brief Run one action from its descriptor.
///
/// The action's activatable callback is called first. A zero result skips
/// the action. Any other result, including a negative one, runs it.
/// @c lib3270_action_is_activatable() treats only a positive result as ready,
/// so the two calls disagree when a callback returns a negative value.
/// The callbacks in the built-in table return 0 or 1.
///
/// @param action	Action descriptor, usually from @c lib3270_get_actions().
/// @param hSession	Session handle.
/// @param arg		Text forwarded to the action, or NULL. Keyboard actions ignore it.
///
/// @return The value returned by the action, or @c EPERM when it was not run.
/// @c errno is set to @c EPERM in that case.
///
/// @retval EPERM	The activatable callback returned zero.
///
/// @see lib3270_action_is_activatable
LIB3270_EXPORT int lib3270_action_activate(const LIB3270_ACTION *action, H3270 *hSession, const char *arg);

/// @brief Test whether an action may run.
///
/// Calls the descriptor's activatable callback and reports the result.
/// This is a query: the action is not run, and a disabled action is not an error.
///
/// @param action	Action descriptor.
/// @param hSession	Session handle passed to the callback.
///
/// @return Nonzero when the callback returns a value greater than zero.
/// Zero when the callback returns zero or a negative value.
///
/// @see lib3270_action_activate
LIB3270_EXPORT int lib3270_action_is_activatable(const LIB3270_ACTION *action, H3270 *hSession);

/// @brief Send the Enter attention identifier.
///
/// In 3270 mode the session sends a Read Modified carrying the Enter AID.
/// The keyboard shows X Wait and stays locked until the host replies, and
/// insert mode is turned off. In ANSI mode the session sends a carriage return.
/// In SSCP-LU mode Enter is accepted and sent; it does not raise X -f.
///
/// X -f (@c LIB3270_KL_OIA_MINUS) refuses the key. Any other keyboard lock
/// stores it as typeahead.
///
/// @param hSession	Session handle.
///
/// @return 0 when Enter was sent or stored for later.
///
/// @retval 0        Enter was sent or queued.
/// @retval EPERM    The keyboard is in X -f. @c errno is set to @c EPERM.
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_enter(H3270 *hSession);

/// @brief Send a program-function key.
///
/// @a keycode is the PF number from 1 through 24. In 3270 mode the session
/// sends a Read Modified carrying that PF attention identifier, then shows
/// X Wait until the host replies. In ANSI mode the session sends the ANSI
/// PF sequence. In SSCP-LU mode a PF key is not sent: the keyboard goes to
/// X -f and this call returns 0.
///
/// On an AS/400 host the same call also sends PA1 before the PF key, both
/// when the key runs now and when it is queued.
///
/// X -f that is already showing refuses the key. Any other keyboard lock
/// stores it as typeahead.
///
/// @param hSession	Session handle.
/// @param keycode	PF key number, from 1 to 24.
///
/// @return 0 when the key was sent, queued, or rejected by SSCP-LU mode.
///
/// @retval 0        The PF key was sent or queued, or SSCP-LU mode turned on X -f.
/// @retval EINVAL   @a hSession is NULL, or @a keycode is outside 1..24.
/// @retval EPERM    The keyboard is already in X -f.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_pfkey(H3270 *hSession, int keycode);

/// @brief Send a program-attention key.
///
/// @a keycode is the PA number from 1 through 3. In 3270 mode the session
/// sends a Read Modified carrying that PA attention identifier, then shows
/// X Wait until the host replies. In ANSI mode the session sends the ANSI
/// PA sequence. In SSCP-LU mode a PA key is not sent: the keyboard goes to
/// X -f and this call returns 0.
///
/// X -f that is already showing refuses the key. Any other keyboard lock
/// stores it as typeahead.
///
/// @param hSession	Session handle.
/// @param keycode	PA key number, from 1 to 3.
///
/// @return 0 when the key was sent, queued, or rejected by SSCP-LU mode.
///
/// @retval 0        The PA key was sent or queued, or SSCP-LU mode turned on X -f.
/// @retval EINVAL   @a hSession is NULL, or @a keycode is outside 1..3.
/// @retval EPERM    The keyboard is already in X -f.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_pakey(H3270 *hSession, int keycode);

/// @brief Move the cursor up one row.
///
/// The call is @c lib3270_cursor_move(hSession, -1, 0, 0).
/// @c lib3270_cursor_move() returns @c EINVAL unless the row delta and the
/// column delta are both non-zero. This call passes a column delta of 0,
/// so a connected session leaves the cursor where it is and returns @c EINVAL.
///
/// @param hSession	Session handle.
///
/// @retval EINVAL   @a hSession is NULL, or the session is connected and the one-axis move was rejected.
/// @retval ENOTCONN The session is not connected.
///
/// @see lib3270_cursor_move
LIB3270_EXPORT int lib3270_cursor_up(H3270 *hSession);

/// @brief Move the cursor down one row.
///
/// The call is @c lib3270_cursor_move(hSession, 1, 0, 0).
/// @c lib3270_cursor_move() returns @c EINVAL unless the row delta and the
/// column delta are both non-zero. This call passes a column delta of 0,
/// so a connected session leaves the cursor where it is and returns @c EINVAL.
///
/// @param hSession	Session handle.
///
/// @retval EINVAL   @a hSession is NULL, or the session is connected and the one-axis move was rejected.
/// @retval ENOTCONN The session is not connected.
///
/// @see lib3270_cursor_move
LIB3270_EXPORT int lib3270_cursor_down(H3270 *hSession);

/// @brief Move the cursor one position to the left.
///
/// The call is @c lib3270_cursor_move(hSession, 0, -1, 0).
/// @c lib3270_cursor_move() returns @c EINVAL unless the row delta and the
/// column delta are both non-zero. This call passes a row delta of 0, so a
/// connected session leaves the cursor where it is and returns @c EINVAL.
///
/// @param hSession	Session handle.
///
/// @retval EINVAL   @a hSession is NULL, or the session is connected and the one-axis move was rejected.
/// @retval ENOTCONN The session is not connected.
///
/// @see lib3270_cursor_move
LIB3270_EXPORT int lib3270_cursor_left(H3270 *hSession);

/// @brief Move the cursor one position to the right.
///
/// The call is @c lib3270_cursor_move(hSession, 0, 1, 0).
/// @c lib3270_cursor_move() returns @c EINVAL unless the row delta and the
/// column delta are both non-zero. This call passes a row delta of 0, so a
/// connected session leaves the cursor where it is and returns @c EINVAL.
///
/// @param hSession	Session handle.
///
/// @retval EINVAL   @a hSession is NULL, or the session is connected and the one-axis move was rejected.
/// @retval ENOTCONN The session is not connected.
///
/// @see lib3270_cursor_move
LIB3270_EXPORT int lib3270_cursor_right(H3270 *hSession);

/// @brief Move the cursor to the first column of the next row.
///
/// The address wraps from the last row to the first. When that cell is a
/// field attribute, or the field there is protected, the cursor moves to
/// the next unprotected field instead. In ANSI mode the session sends a
/// newline character and does not edit the local cursor.
///
/// A locked keyboard stores the key as typeahead. A queue that cannot
/// accept it drops the key. In both cases this function returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, a newline was sent, or the key was queued or dropped.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_newline(H3270 *hSession);

/// @brief Reset the keyboard and clear the selection.
///
/// The highlight is removed first, including when nothing is selected.
/// Pending typeahead is then discarded. When the queue held at least one
/// key, the call stops there: insert mode and the keyboard lock are left
/// as they were.
///
/// When the queue was empty, insert mode is turned off. With no host
/// session that is the end of the reset. A connected session also clears
/// every keyboard-lock bit immediately, resets the status line, and unlocks
/// the pointer. The unlock delay used after a host restore is not applied.
///
/// @param hSession	Session handle.
///
/// @return 0.
LIB3270_EXPORT int lib3270_kybdreset(H3270 *hSession);

/// @brief Erase every unprotected field.
///
/// On a formatted screen each unprotected field is filled with nulls, its
/// modified-data tag is cleared, and the cursor moves to the first of those
/// fields. When every field is protected the cursor moves to the first
/// screen position. On an unformatted screen the whole display is cleared
/// and the cursor goes home. In ANSI mode the call returns 0 and the screen
/// is left unchanged.
///
/// The connection is not tested here. A locked keyboard, including the
/// not-connected lock, stores the key as typeahead. The queue drops it when
/// there is no host session. This function still returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the fields were cleared or the key was queued or dropped.
LIB3270_EXPORT int lib3270_eraseinput(H3270 *hSession);

/// @brief Highlight the field that contains the cursor.
///
/// The field's data cells are selected. The field attribute itself is not
/// part of the highlight. An unformatted screen, a disconnected session, or
/// an address with no field leaves the selection unchanged. That failure is
/// discarded: this function returns 0 either way.
///
/// @param hSession	Session handle.
///
/// @return 0, whether or not a field was highlighted.
///
/// @see lib3270_select_field_at
LIB3270_EXPORT int lib3270_select_field(H3270 *hSession);

/// @brief Highlight every character on the screen.
///
/// The selection runs from the first screen position through the last.
/// The rectangle-select toggle is not applied; the span is the whole buffer.
///
/// @param hSession	Session handle.
///
/// @return 0 when the screen was highlighted.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_select_all(H3270 *hSession);

/// @brief Remove the highlight.
///
/// When text is selected, the selected attribute is cleared, the user
/// interface is told that the selection is empty, and
/// @c LIB3270_ACTION_GROUP_SELECTION is notified. The stored start and end
/// addresses are kept, so @c lib3270_reselect() can restore them.
/// With nothing selected the call still returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0.
///
/// @see lib3270_reselect
LIB3270_EXPORT int lib3270_unselect(H3270 *hSession);

/// @brief Highlight the same area again.
///
/// Restores the range saved by the last selection when the session is
/// connected, the saved start and end differ, and nothing is selected now.
/// The rectangle-select toggle chooses a rectangular restore or a linear one.
/// A connected session with no saved range, or with a selection already
/// active, returns 0 and leaves the screen as it is.
///
/// @param hSession	Session handle.
///
/// @return 0 when the area was restored or there was nothing to restore.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
///
/// @see lib3270_unselect
LIB3270_EXPORT int lib3270_reselect(H3270 *hSession);

/// @brief Erase from the cursor to the end of the field.
///
/// On a formatted screen every character from the cursor up to, and not
/// including, the next field attribute becomes a null. The cursor stays
/// where it is and the field is marked modified. On an unformatted screen
/// the erase runs from the cursor through the last screen position and
/// stops when the address wraps to 0. Position 0 is cleared only when the
/// cursor started there, which then clears the whole screen. In ANSI mode
/// the call returns 0 and the screen is left unchanged.
///
/// A protected field, or a cursor sitting on a field attribute, raises an
/// operator error and returns @c EPERM. When operator-error locking is off,
/// the terminal bell rings and the return value is still @c EPERM.
///
/// The connection is not tested here. A locked keyboard stores the key as
/// typeahead and the call returns 0. The queue drops that key when there is
/// no host session, and the return value is still 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the field was erased or the key was queued or dropped.
///
/// @retval EPERM	The field is protected or the cursor is on a field attribute.
LIB3270_EXPORT int lib3270_eraseeof(H3270 *hSession);

/// @brief Erase from the cursor to the end of the line.
///
/// Characters from the cursor through the last column of its row become
/// nulls. The cursor stays where it is. On a formatted screen the erase
/// also stops at the next field attribute, and the field is marked modified.
/// In ANSI mode the call returns 0 and the screen is left unchanged.
///
/// A protected field, or a cursor sitting on a field attribute, raises an
/// operator error and returns @c EPERM.
///
/// The connection is not tested here. A locked keyboard stores the key as
/// typeahead and the call returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the line was erased or the key was queued or dropped.
///
/// @retval EPERM	The field is protected or the cursor is on a field attribute.
LIB3270_EXPORT int lib3270_eraseeol(H3270 *hSession);

/// @brief Delete the character to the left of the cursor.
///
/// The cursor moves one position left and that character is deleted. The
/// rest of the field shifts left, the end is filled with a null, and the
/// field is marked modified.
///
/// A cursor on a field attribute raises an operator error and stays put.
/// A cursor already on the first character after a field attribute does
/// nothing, except at screen address 0, where the move is attempted.
/// In a protected field the cursor still moves left, and the delete is then
/// refused with an operator error. The return value is 0 in every one of
/// these cases.
///
/// In ANSI mode the session sends the erase character instead of editing
/// the buffer. A locked keyboard stores the key as typeahead.
///
/// @param hSession	Session handle.
///
/// @return 0 when the character was deleted, the key was refused as an
/// operator error, or the key was queued or dropped.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_erase(H3270 *hSession);

/// @brief Delete the character under the cursor.
///
/// The character at the cursor is removed and the rest of the field shifts
/// left. The gap at the end of the field is filled with a null, and the
/// field is marked modified. With reverse input on, the cursor also moves
/// one position left when that cell is not a field attribute.
///
/// A protected field, or a cursor sitting on a field attribute, raises an
/// operator error. The call still returns 0. In ANSI mode the session sends
/// DEL (0x7F) instead of editing the buffer. A locked keyboard stores the
/// key as typeahead.
///
/// @param hSession	Session handle.
///
/// @return 0 when the character was deleted, the key was refused as an
/// operator error, or the key was queued or dropped.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_delete(H3270 *hSession);

/// @brief Store a DUP character and leave the field.
///
/// The DUP character is written at the cursor. When that write is accepted,
/// the cursor moves to the next unprotected field. A protected field, a
/// numeric-only field, or a DBCS field rejects the character with an
/// operator error. The cursor stays and the call still returns 0.
/// In ANSI mode the call returns 0 and the screen is left unchanged.
/// A locked keyboard stores the key as typeahead.
///
/// @param hSession	Session handle.
///
/// @return 0 when DUP was stored, refused, or queued.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_dup(H3270 *hSession);

/// @brief Store a field-mark character at the cursor.
///
/// The field-mark character is written at the cursor and the cursor is left
/// on that character. The host uses the mark to separate values inside one
/// field. A protected field, a numeric-only field, or a DBCS field rejects
/// the character with an operator error, and the call still returns 0.
/// In ANSI mode the call returns 0 and the screen is left unchanged.
/// A locked keyboard stores the key as typeahead.
///
/// @param hSession	Session handle.
///
/// @return 0 when the mark was stored, refused, or queued.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_fieldmark(H3270 *hSession);

/// @brief 3270 backspace.
///
/// On a normal 3270 screen the character under the cursor stays and the
/// cursor moves left, wrapping from the first column to the last column of
/// the row above. With the reverse-input toggle on, the character under
/// the cursor is deleted and the rest of the field shifts left. The cursor
/// stays on that position. With the flipped-screen toggle on, and reverse
/// input off, the cursor moves one buffer position left.
///
/// In ANSI mode the session sends the erase character. A locked keyboard
/// stores the key as typeahead. Those paths return 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, a character was deleted, or the key was queued.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
///
/// @see lib3270_erase
/// @see lib3270_delete
LIB3270_EXPORT int lib3270_backspace(H3270 *hSession);

/// @brief Move the cursor to the previous word that can be typed in.
///
/// On a formatted 3270 screen the cursor moves to the first character of
/// the preceding word. A word is a run of characters other than spaces and
/// nulls. Protected fields are skipped. When the cursor is already inside
/// a word, that word is left behind before the search starts.
///
/// An unformatted screen, ANSI mode, and a screen with no earlier word
/// leave the cursor where it is and return 0. A locked keyboard stores the
/// key as typeahead and also returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, stayed, or the key was queued.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_previousword(H3270 *hSession);

/// @brief Move the cursor to the next word that can be typed in.
///
/// On a formatted 3270 screen, a cursor in a protected field or on a field
/// attribute jumps to the next word in an unprotected field. Inside an
/// unprotected field, the cursor moves to the next word in that field.
/// When the field has no further word, the cursor moves to the first space
/// or null after the word it is in, or to the next unprotected word if the
/// field ends first.
///
/// An unformatted screen and ANSI mode leave the cursor where it is and
/// return 0. A locked keyboard stores the key as typeahead and also returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, stayed, or the key was queued.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_nextword(H3270 *hSession);

/// @brief Move the cursor to the end of the text in this field.
///
/// The target is the first space or null after the last character that is
/// neither, in the unprotected field under the cursor. When that field is
/// full, the cursor stays on its last character. An empty field moves the
/// cursor to the field's first data cell.
///
/// An unformatted screen, ANSI mode, and a protected field leave the cursor
/// where it is. The field lookup may set @c errno to @c ENOTSUP or @c EPERM,
/// and this function still returns 0. A locked keyboard stores the key as
/// typeahead and returns 0. The connection is not tested here.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, stayed, or the key was queued.
LIB3270_EXPORT int lib3270_fieldend(H3270 *hSession);

/// @brief Move the cursor to the first unprotected field.
///
/// On a formatted 3270 screen the cursor moves to the first character of
/// the first field that accepts input. When the screen has no such field,
/// the cursor moves to the first screen position. An unformatted screen
/// does the same. In ANSI mode the session sends the Home sequence.
///
/// Any keyboard lock, including an operator error, stores the key as
/// typeahead. A queue that cannot accept it drops the key. The return
/// value is 0 in either case.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, Home was sent, or the key was queued or dropped.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_firstfield(H3270 *hSession);

/// @brief Move the cursor to the next unprotected field.
///
/// The search starts at the cursor. A cursor already on an unprotected
/// field attribute moves to that field's first character. Any other position
/// on a formatted screen moves to the next unprotected field, wrapping from
/// the last field to the first. An unformatted screen leaves the cursor
/// where it is. In ANSI mode the session sends a Tab character.
///
/// An operator-error lock is cleared and the move still runs. Any other
/// keyboard lock stores the key as typeahead. A queue that cannot accept
/// it drops the key. The return value is 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, Tab was sent, or the key was queued or dropped.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_nextfield(H3270 *hSession);

/// @brief Move the cursor to the previous unprotected field.
///
/// The search walks backward to an unprotected field that has at least one
/// data cell, and leaves the cursor on the first of those cells. When the
/// screen has no such field the cursor moves to the first screen position.
/// Outside 3270 mode, including ANSI, the call returns 0 after the lock
/// check and does not send a key.
///
/// An operator-error lock is cleared and the move still runs. Any other
/// keyboard lock stores the key as typeahead.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, the session is not in 3270 mode, or the key was queued.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_previousfield(H3270 *hSession);

/// @brief Send the 3270 Attention key.
///
/// Per RFC 2355 the Attention key is the Telnet Interrupt Process command
/// (IAC IP). The session sends that command and does not consult the
/// keyboard lock. The call is accepted in 3270 mode, TN3270E 3270 mode,
/// and SSCP-LU mode.
///
/// @param hSession	Session handle.
///
/// @return 0 when Interrupt Process was sent.
///
/// @retval ENOTCONN The session is not in 3270, TN3270E, or SSCP-LU mode.
///                  @c errno is set to @c ENOTCONN. ANSI and NVT take this path.
LIB3270_EXPORT int lib3270_attn(H3270 *hSession);

/// @brief Send a Telnet Break.
///
/// The session sends the Telnet Break command (IAC BREAK) and does not
/// consult the keyboard lock. The call is accepted in 3270 mode, TN3270E
/// 3270 mode, and SSCP-LU mode.
///
/// @param hSession	Session handle.
///
/// @return 0 when Break was sent.
///
/// @retval ENOTCONN The session is not in 3270, TN3270E, or SSCP-LU mode.
///                  @c errno is set to @c ENOTCONN. ANSI and NVT take this path.
LIB3270_EXPORT int lib3270_break(H3270 *hSession);

/// @brief Paste the text left over from the last paste.
///
/// @c lib3270_paste_text() keeps the tail of a string that did not fit and
/// notifies @c LIB3270_ACTION_GROUP_COPY. This call types that tail at the
/// cursor. A tail that still does not fit is stored again.
///
/// With no leftover text the terminal bell rings and the call returns 0.
/// The same 0 is returned when the whole tail fits.
///
/// @param hSession	Session handle.
///
/// @return 0 when there was nothing to paste or the whole tail was typed.
/// A positive value is the number of characters still waiting. A negative
/// value is the paste failure, including @c -EPERM when the keyboard is locked.
///
/// @retval 0        Nothing was waiting, or the waiting text was typed.
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
///
/// @see lib3270_paste_text
/// @see lib3270_can_paste_next
LIB3270_EXPORT int lib3270_paste_next(H3270 *hSession);

/// @brief Delete the word to the left of the cursor.
///
/// Spaces and nulls immediately left of the cursor are erased, then
/// characters are erased back to the start of the word. The blank that
/// separates that word from the one before it is left in place. Each
/// erased character follows the same field rules as @c lib3270_erase().
///
/// The field must be formatted and unprotected. A protected field, or a
/// cursor on a field attribute, raises an operator error and returns
/// @c EPERM. An unformatted screen returns 0 and changes nothing. In ANSI
/// mode the session sends the word-erase control and returns 0.
///
/// The connection is not tested here. A locked keyboard stores the key as
/// typeahead and the call returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the word was deleted, the screen was left unchanged, or the key was queued.
///
/// @retval EPERM	The field is protected or the cursor is on a field attribute.
///
/// @see lib3270_erase
LIB3270_EXPORT int lib3270_deleteword(H3270 *hSession);

/// @brief Erase the whole field and home the cursor inside it.
///
/// On a formatted screen every data cell of the unprotected field under
/// the cursor becomes a null, the field is marked modified, and the cursor
/// is left on the field's first data cell. A protected field, or a cursor
/// on a field attribute, raises an operator error and returns @c EPERM.
/// An unformatted screen returns 0 and changes nothing.
///
/// In ANSI mode the session sends the kill control and returns 0. The
/// connection is not tested here. A locked keyboard stores the key as
/// typeahead and the call returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the field was erased, the screen was left unchanged, or the key was queued.
///
/// @retval EPERM	The field is protected or the cursor is on a field attribute.
LIB3270_EXPORT int lib3270_deletefield(H3270 *hSession);

/// @brief Send System Request.
///
/// In ANSI mode the call returns 0 and sends nothing.
///
/// In a TN3270E session the key sends Telnet Abort Output (IAC AO) when the
/// host negotiated the SYSREQ function. Abort Output in 3270 submode moves
/// the session to SSCP-LU, and Abort Output in SSCP-LU moves it back to
/// 3270 mode when the session is bound or the host did not negotiate bind
/// image. In TN3270E NVT mode, and before negotiation finishes, nothing is sent.
///
/// Outside TN3270E the session sends the SysReq attention identifier.
/// X -f drops that key and the call returns 0. Any other keyboard lock
/// stores it as typeahead. In SSCP-LU mode SysReq is not transmitted: the
/// keyboard goes to X -f and the call returns 0.
///
/// @param hSession	Session handle.
///
/// @return 0 when the request was sent, queued, or had no effect in this mode.
///
/// @retval EINVAL   @a hSession is NULL.
/// @retval ENOTCONN The session is not connected.
LIB3270_EXPORT int lib3270_sysreq(H3270 *hSession);

/// @brief Find an action by name.
///
/// The first pass compares @a name with each table entry, ignoring case.
/// The first equal name is returned.
///
/// The second pass keeps only letters and digits and ignores case. It treats
/// the two names as equal when either string runs out of characters, so a
/// shorter name can select a longer one. The first table entry that compares
/// equal is returned. @c "paste" selects @c paste-from-file, which is the
/// first entry whose letters and digits begin with those of @c "paste".
/// An exact match on the first pass still wins: @c "erase" selects @c erase
/// even though @c erase-input is earlier in the table.
///
/// @param name	Action name. NULL is not a valid name.
///
/// @return The matching descriptor, or NULL when no entry matches.
/// On failure @c errno is set to @c ENOTSUP. A successful search leaves
/// @c errno unchanged.
///
/// @see lib3270_get_actions
/// @see lib3270_action_activate_by_name
LIB3270_EXPORT const LIB3270_ACTION * lib3270_action_get_by_name(const char *name);

/// @brief Get the built-in action table.
///
/// The pointer addresses a static array. The caller does not free it.
/// Walk the array until @c name is NULL. @c label, @c summary, and
/// @c description of each entry are gettext keys.
///
/// @return The first entry of the table. The pointer is never NULL.
///
/// @see lib3270_action_get_by_name
LIB3270_EXPORT const LIB3270_ACTION * lib3270_get_actions();

#ifdef __cplusplus
}
#endif
