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
/// @c lib3270_keyboard_get_lock_state() and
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
/// @see lib3270_keyboard_get_lock_state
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
LIB3270_EXPORT const char * lib3270_keyboard_emulate_input(H3270 *hSession, const char *input, int pasting);

/// @brief Input a single character from keyboard, respect special key names.
/// @param hSession The session
/// @param input The character or key-name
/// @return 0 if the caracter was inserted, error code if not.
LIB3270_EXPORT int lib3270_keyboard_input_character(H3270 *hSession, const char *input);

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
/// @c lib3270_keyboard_emulate_input calls this function.
///
/// @param hSession	Session handle.
///
/// @return 0.
LIB3270_EXPORT int lib3270_keyboard_clear_aid_key(H3270 *hSession);

/// @brief Test whether the keyboard accepts input.
///
/// The keyboard accepts input only while the session is connected and the
/// stored lock word is @c LIB3270_KL_UNLOCKED. Any other bit counts as
/// locked, including an operator error, terminal wait, system lock, the
/// wait for the first screen, entry inhibit, and a deferred unlock.
///
/// The call reports only yes or no. The bits that are set are returned by
/// @c lib3270_keyboard_get_lock_state().
///
/// @param hSession	Session handle.
///
/// @return Nonzero when the keyboard accepts input. Zero when any lock bit
/// is set or the session is disconnected.
///
/// @see lib3270_keyboard_get_lock_state
/// @see LIB3270_KL_UNLOCKED
LIB3270_EXPORT int lib3270_keyboard_is_unlocked(const H3270 *hSession);

///
/// @brief Wait for keyboard unlock.
///
/// Return status if the keyboard is locked by operator error ou if disconnected from host, waits until keyboard is unlocked if not.
///
/// @param seconds	Number of seconds to wait.
///
/// @return keyboard lock status.
///
/// @retval LIB3270_KL_UNLOCKED	Keyboard unlocked, acess ok.
LIB3270_EXPORT LIB3270_KEYBOARD_LOCK_STATE lib3270_wait_for_keyboard_unlock(H3270 *hSession, int seconds);

/// @brief Get the keyboard lock bits.
///
/// While the session is connected, the return value is the lock word stored
/// for that session. @c LIB3270_KL_UNLOCKED means every bit is clear and the
/// keyboard accepts input. An operator-error code, when one is stored, occupies
/// the low nibble (@c LIB3270_KL_OERR_MASK). Each remaining value is an
/// independent bit and can be combined with the others.
///
/// With no host session the function returns @c LIB3270_KL_NOT_CONNECTED and
/// sets @c errno to @c ENOTCONN, in place of whatever bits are stored. A NULL
/// @a hSession returns the same value and sets @c errno to @c EINVAL.
///
/// The status-line text for a lock is a @c LIB3270_MESSAGE, from
/// @c lib3270_get_lock_status().
///
/// @param hSession	Session handle.
///
/// @return The lock bits, or @c LIB3270_KL_NOT_CONNECTED when the session is
/// offline or @a hSession is NULL.
///
/// @see LIB3270_KEYBOARD_LOCK_STATE
/// @see lib3270_keyboard_is_unlocked
/// @see lib3270_get_lock_status
LIB3270_EXPORT LIB3270_KEYBOARD_LOCK_STATE lib3270_keyboard_get_lock_state(const H3270 *hSession);

/// @brief Choose whether a typing mistake locks the keyboard.
///
/// A new session has this setting enabled. The call stores the choice for
/// later mistakes and leaves the current lock word unchanged. A keyboard
/// already locked by a mistake stays locked.
///
/// When the setting is enabled, a mistake stores an operator-error code,
/// shows the matching message on the status line, and drops input that was
/// waiting to be typed. The codes are a protected field
/// (@c LIB3270_KL_OERR_PROTECTED), a character rejected by numeric lock
/// (@c LIB3270_KL_OERR_NUMERIC), a field or insert that cannot hold another
/// character (@c LIB3270_KL_OERR_OVERFLOW), and an SBCS character entered in
/// a DBCS field (@c LIB3270_KL_OERR_DBCS).
///
/// When the setting is disabled, those mistakes ring the terminal bell. No
/// lock bit is stored and the status line is left as it was.
///
/// @param hSession	Session handle.
/// @param enable	Nonzero to lock the keyboard on a typing mistake, zero to ring the bell.
///
/// @return 0.
///
/// @see lib3270_keyboard_get_lock_on_operator_error
/// @see lib3270_keyboard_set_numeric_lock
/// @see LIB3270_KL_OERR_MASK
LIB3270_EXPORT int lib3270_keyboard_set_lock_on_operator_error(H3270 *hSession, int enable);

/// @brief Report whether a typing mistake locks the keyboard.
///
/// The result is the setting, not the lock currently held. Use
/// @c lib3270_keyboard_get_lock_state() to read the bits.
///
/// @param hSession	Session handle.
///
/// @return Nonzero when a typing mistake locks the keyboard and shows a
/// status-line message. Zero when the same mistake only rings the bell.
/// A new session returns nonzero.
///
/// @see lib3270_keyboard_set_lock_on_operator_error
LIB3270_EXPORT int lib3270_keyboard_get_lock_on_operator_error(const H3270 *hSession);

/// @brief Choose whether a numeric field accepts only numbers.
///
/// A new session has numeric lock disabled. The call stores the choice for
/// later keystrokes and leaves the current lock word unchanged.
///
/// When numeric lock is enabled, a character typed into a field marked
/// numeric is accepted only when it is a digit, a minus sign, or a period.
/// Any other character is a typing mistake (@c LIB3270_KL_OERR_NUMERIC).
/// Locking the keyboard for that mistake, or only ringing the bell, follows
/// @c lib3270_keyboard_set_lock_on_operator_error().
///
/// When numeric lock is disabled, the numeric field attribute does not
/// restrict the character. Protected fields, DBCS fields, and overflow are
/// still checked.
///
/// @param hSession	Session handle.
/// @param enable	Nonzero to restrict numeric fields to a digit, a minus sign, or a period. Zero to leave the character unrestricted.
///
/// @return 0.
///
/// @see lib3270_keyboard_get_numeric_lock
/// @see lib3270_keyboard_set_lock_on_operator_error
/// @see LIB3270_KL_OERR_NUMERIC
LIB3270_EXPORT int lib3270_keyboard_set_numeric_lock(H3270 *hSession, int enable);

/// @brief Report whether a numeric field accepts only numbers.
///
/// @param hSession	Session handle.
///
/// @return Nonzero when a numeric field accepts only a digit, a minus sign,
/// or a period. Zero when the numeric attribute does not restrict the
/// character. A new session returns zero.
///
/// @see lib3270_keyboard_set_numeric_lock
LIB3270_EXPORT int lib3270_keyboard_get_numeric_lock(const H3270 *hSession);

LIB3270_EXPORT const void * lib3270_register_lock_change(H3270 *hSession, void (*func)(H3270 *, LIB3270_KEYBOARD_LOCK_STATE, void *), void *userdata);
LIB3270_EXPORT void lib3270_unregister_lock_change(H3270 *hSession, const void *id);

#ifdef __cplusplus
}
#endif
