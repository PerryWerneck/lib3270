/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright (C) 2026 Perry Werneck <perry.werneck@gmail.com>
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
#include <lib3270/defs.h>

#ifdef __cplusplus
extern "C" {
#endif

///
/// @brief Get cursor address.
///
/// @param hSession Session handle.
///
/// @return Cursor address or negative if invalid (sets errno).
///
/// @retval -ENOTCONN	Disconnected from host.
/// @retval -EINVAL		Invalid session handle.
/// @retval -1			Unexpected error.
///
LIB3270_EXPORT int lib3270_cursor_get_address(const H3270 *hSession);

///
/// @brief Move cursor to a new position.
///
/// @see lib3270_cursor_set_position
///
/// @param hSession	TN3270 session.
/// @param baddr		New cursor position.
///
/// @return Old cursor address or negative in case of error (sets errno).
///
/// @retval -EOVERFLOW	The address is beyond the screen length.
/// @retval -ENOTCONN	Disconnected from host.
///
LIB3270_EXPORT int lib3270_cursor_set_address(H3270 *hSession, int baddr);

///
/// @brief Set cursor position.
///
/// @param h		Session handle.
/// @param row	New cursor row.
/// @param col	New cursor col.
///
/// @return Old cursor address or negative in case of error (sets errno).
///
/// @retval -EOVERFLOW	The address is beyond the screen length.
/// @retval -ENOTCONN	Disconnected from host.
///
LIB3270_EXPORT int lib3270_cursor_set_position(H3270 *h, unsigned int row, unsigned int col);

///
/// @brief Get row/col of the current cursor position.
///
/// @param hSession	Session handler.
/// @param row		Pointer for current cursor row.
/// @param col		Pointer for current cursor column.
///
/// @return 0 if ok, error code if not (sets errno).
///
/// @retval EINVAL	Invalid session.
/// @retval ENOTCONN	Not connected to host.
///
LIB3270_EXPORT int lib3270_cursor_get_position(const H3270 *hSession, unsigned short *row, unsigned short *col);

///
/// @brief Move cursor
///
/// @param hSession	Session handler.
/// @param rows		Number of rows to move.
/// @param cols		Number of columns to move.
/// @param selecting	Non zero if it's selecting.
///
/// @return 0 if the movement can be done, non zero if failed or parcially done (sets errno).
///
LIB3270_EXPORT int lib3270_cursor_move(H3270 *hSession, short rows, short cols, unsigned char selecting);

///
/// @brief Move the cursor up one row.
///
/// The call is @c lib3270_cursor_move(hSession, -1, 0, 0). The cursor wraps
/// from the first row to the last row and stays in the same column. In ANSI
/// mode the session sends an up-arrow sequence and leaves the local cursor
/// where it is.
///
/// An operator-error lock is cleared and the move still runs. Any other
/// keyboard lock stores the move as typeahead. A highlight is removed unless
/// the keep-selected toggle is on. A queued move leaves the highlight until
/// it runs.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, an ANSI sequence was sent, or the move
/// was queued. -1 when a locked keyboard cannot queue the move (sets errno).
///
/// @retval EINVAL		@a hSession is NULL.
/// @retval ENOTCONN	The session is not connected.
///
/// @see lib3270_cursor_move
///
LIB3270_EXPORT int lib3270_cursor_up(H3270 *hSession);

///
/// @brief Move the cursor down one row.
///
/// The call is @c lib3270_cursor_move(hSession, 1, 0, 0). The cursor wraps
/// from the last row to the first row and stays in the same column. In ANSI
/// mode the session sends a down-arrow sequence and leaves the local cursor
/// where it is.
///
/// An operator-error lock is cleared and the move still runs. Any other
/// keyboard lock stores the move as typeahead. A highlight is removed unless
/// the keep-selected toggle is on. A queued move leaves the highlight until
/// it runs.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, an ANSI sequence was sent, or the move
/// was queued. -1 when a locked keyboard cannot queue the move (sets errno).
///
/// @retval EINVAL		@a hSession is NULL.
/// @retval ENOTCONN	The session is not connected.
///
/// @see lib3270_cursor_move
///
LIB3270_EXPORT int lib3270_cursor_down(H3270 *hSession);

///
/// @brief Move the cursor one position to the left.
///
/// The call is @c lib3270_cursor_move(hSession, 0, -1, 0). The cursor moves
/// one buffer position toward the start of the screen and wraps from the
/// first cell to the last. In ANSI mode the session sends a left-arrow
/// sequence and leaves the local cursor where it is.
///
/// An operator-error lock is cleared and the move still runs. Any other
/// keyboard lock stores the move as typeahead. A highlight is removed unless
/// the keep-selected toggle is on. A queued move leaves the highlight until
/// it runs.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, an ANSI sequence was sent, or the move
/// was queued. -1 when a locked keyboard cannot queue the move (sets errno).
///
/// @retval EINVAL		@a hSession is NULL.
/// @retval ENOTCONN	The session is not connected.
///
/// @see lib3270_cursor_move
///
LIB3270_EXPORT int lib3270_cursor_left(H3270 *hSession);

///
/// @brief Move the cursor one position to the right.
///
/// The call is @c lib3270_cursor_move(hSession, 0, 1, 0). The cursor moves
/// one buffer position toward the end of the screen and wraps from the last
/// cell to the first. In ANSI mode the session sends a right-arrow sequence
/// and leaves the local cursor where it is.
///
/// An operator-error lock is cleared and the move still runs. Any other
/// keyboard lock stores the move as typeahead. A highlight is removed unless
/// the keep-selected toggle is on. A queued move leaves the highlight until
/// it runs.
///
/// @param hSession	Session handle.
///
/// @return 0 when the cursor moved, an ANSI sequence was sent, or the move
/// was queued. -1 when a locked keyboard cannot queue the move (sets errno).
///
/// @retval EINVAL		@a hSession is NULL.
/// @retval ENOTCONN	The session is not connected.
///
/// @see lib3270_cursor_move
///
LIB3270_EXPORT int lib3270_cursor_right(H3270 *hSession);

#ifdef __cplusplus
}
#endif
