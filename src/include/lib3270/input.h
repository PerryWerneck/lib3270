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
#include <lib3270/defs.h>

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Keyboard lock bits.
///
/// Stored in the session @c kybdlock field.
/// @c lib3270_get_keyboard_lock_state() and
/// @c lib3270_wait_for_keyboard_unlock() return this type.
/// @c LIB3270_KL_UNLOCKED means no bits are set and the keyboard accepts
/// input. The operator-error codes share the low nibble and are selected
/// with @c LIB3270_KL_OERR_MASK. Each remaining value is an independent
/// bit. Operator-error codes are stored while the operator-error lock is
/// enabled; otherwise the terminal bell rings.
///
/// The Operator Information Area text for a lock is a @c LIB3270_MESSAGE.
///
/// @see LIB3270_MESSAGE
/// @see lib3270_get_keyboard_lock_state
/// @see lib3270_wait_for_keyboard_unlock
typedef enum lib3270_keyboard_lock_state {
	LIB3270_KL_UNLOCKED			= 0x0000,	///< @brief No lock bits are set. The keyboard accepts input.

	LIB3270_KL_OERR_MASK		= 0x000f,	///< @brief Mask for the operator-error code in the low nibble.
	LIB3270_KL_OERR_PROTECTED	= 0x0001,	///< @brief "X Protected". Input was attempted in a protected field. Reset, then move to an unprotected field.
	LIB3270_KL_OERR_NUMERIC		= 0x0002,	///< @brief "X Numeric". A non-numeric character was entered in a numeric-only field.
	LIB3270_KL_OERR_OVERFLOW	= 0x0003,	///< @brief "X Overflow". The field cannot hold the character just typed or inserted.
	LIB3270_KL_OERR_DBCS		= 0x0004,	///< @brief DBCS operator error. An SBCS character was entered in a DBCS field.

	LIB3270_KL_NOT_CONNECTED	= 0x0010,	///< @brief "X Not Connected". There is no host session. Set when the session is created and when the host disconnects.
	LIB3270_KL_AWAITING_FIRST	= 0x0020,	///< @brief "X". Connected, with the keyboard locked until the first host output or a WCC keyboard restore.
	LIB3270_KL_OIA_TWAIT		= 0x0040,	///< @brief "X Wait" (clock). Terminal wait after an AID key (Enter, Clear, PA, or PF); the host has yet to answer.
	LIB3270_KL_OIA_LOCKED		= 0x0080,	///< @brief System lock. Set with @c LIB3270_KL_OIA_TWAIT when an AID is sent. After a Write without the WCC keyboard-restore bit, the terminal wait is cleared and this bit remains; the status line shows "X System".
	LIB3270_KL_DEFERRED_UNLOCK	= 0x0100,	///< @brief "X". The host restored the keyboard and the unlock delay is still running.
	LIB3270_KL_ENTER_INHIBIT	= 0x0200,	///< @brief "X Inhibit". Entry is inhibited, for example after a Query Reply is sent and until the host writes again.
	LIB3270_KL_SCROLLED			= 0x0400,	///< @brief Scroll lock. Input is dropped instead of queued as typeahead.
	LIB3270_KL_OIA_MINUS		= 0x0800	///< @brief "X -f". The requested function is unavailable (minus function), such as a PF or PA key in SSCP-LU mode. Reset clears it.

} LIB3270_KEYBOARD_LOCK_STATE;

/// @brief Pretend that a sequence of keys was entered at the keyboard.
///
/// "Pasting" means that the sequence came from the clipboard.  Returns are
/// ignored; newlines mean "move to beginning of next line"; tabs and formfeeds
/// become spaces.  Backslashes are not special, but ASCII ESC characters are
/// used to signify 3270 Graphic Escapes.
///
/// "Not pasting" means that the sequence is a login string specified in the
/// hosts file, or a parameter to the String action.  Returns are "move to
/// beginning of next line"; newlines mean "Enter AID" and the termination of
/// processing the string.  Backslashes are processed as in C.
///
/// @param input	String to input.
/// @param pasting	Non zero for pasting (See comments).
///
/// @return Pointer to the first unprocessed character or NULL if failed (set errno).
LIB3270_EXPORT const char * lib3270_emulate_input(H3270 *hSession, const char *input, int pasting);

/// @brief Send the Clear AID key.
///
/// Erases the display and, in 3270 mode, sends the Clear attention
/// identifier (AID_CLEAR, X'6D') as a short read. The host receives the
/// AID byte and no field data, and the keyboard shows X Wait until the
/// host replies. In SSCP-LU mode Clear is accepted without that wait.
///
/// The local clear removes the text, field formatting, and extended
/// attributes, moves the cursor to the first screen position, and drops
/// the selection unless the keep-selected toggle is on. When screen
/// tracing is on and the display has data, that screen is written to the
/// trace before it is erased.
///
/// In ANSI or NVT mode the session sends the erase-line sequence
/// ESC [ 2 K.
///
/// A locked keyboard on a connected session queues the clear as typeahead.
/// The X -f lock drops the key. With no host session, only the local
/// screen is cleared.
///
/// A form feed, or the escape @c \\f, in a non-paste string passed to
/// @c lib3270_emulate_input calls this function.
///
/// @param hSession	Session handle.
///
/// @return 0.
LIB3270_EXPORT int lib3270_clear_aid_key(H3270 *hSession);


LIB3270_EXPORT int lib3270_keyboard_is_unlocked(const H3270 *hSession);


LIB3270_EXPORT const void * lib3270_register_lock_change(H3270 *hSession, void (*func)(H3270 *, LIB3270_KEYBOARD_LOCK_STATE, void *), void *userdata);
LIB3270_EXPORT void lib3270_unregister_lock_change(H3270 *hSession, const void *id);

#ifdef __cplusplus
}
#endif
