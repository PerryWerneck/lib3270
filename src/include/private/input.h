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
#include <lib3270/input.h>

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Character set for a key stored on the 3270 screen.
///
/// @c KT_GE is the keyboard form of a 3270 Graphic Escape (GE, X'08').
/// The character is stored with the graphic-escape attribute and drawn
/// from the APL/graphic set. @c lib3270_emulate_input uses it for the
/// character after an ESC that is not a field mark (@c ;) or DUP (@c *).
enum keytype {
	KT_STD,	///< @brief Base character set, stored with no graphic-escape attribute.
	KT_GE	///< @brief Graphic-escape character, stored with the graphic-escape attribute.
};

/// @brief Origin of an input action.
///
/// @c key_ACharacter uses the value as an index into the trace labels in
/// @c kybd.c, in this order: "String", "Paste", "Screen redraw", "Keypad",
/// "Default", "Key", "Macro", "Script", "Peek", "Typeahead", "File transfer",
/// "Command", "Keymap", and "Idle".
///
/// @c lib3270_emulate_input passes @c IA_PASTE while pasting and @c IA_STRING
/// otherwise. @c lib3270_input_string passes @c IA_KEY. Paste passes
/// @c IA_PASTE.
enum iaction {
	IA_STRING,		///< @brief String action, or emulated input other than a paste.
	IA_PASTE,		///< @brief Paste into the screen.
	IA_REDRAW,		///< @brief Screen redraw.
	IA_KEYPAD,		///< @brief On-screen keypad.
	IA_DEFAULT,		///< @brief Compiled-in default keymap.
	IA_KEY,			///< @brief Direct character input, as from a Key action.
	IA_MACRO,		///< @brief Macro.
	IA_SCRIPT,		///< @brief Script command.
	IA_PEEK,		///< @brief Peek at emulator state.
	IA_TYPEAHEAD,	///< @brief Action replayed from the typeahead queue.
	IA_FT,			///< @brief File transfer.
	IA_COMMAND,		///< @brief Command from the command line or an execute-action dialog.
	IA_KEYMAP,		///< @brief User or temporary keymap.
	IA_IDLE			///< @brief Idle-time command.
};


/// @brief Enter the next local character as a key.
///
/// Reads one character from @p input in the session display charset and
/// returns the pointer just past it. ISO-8859-1 consumes one byte; UTF-8
/// consumes one code point. The pointer advances when the character is
/// stored and when it is dropped. Callers walk a string by assigning the
/// return value back to their input cursor.
///
/// In 3270 mode the character is translated to EBCDIC and stored at the
/// cursor as keyboard input. Insert mode, field protection, numeric lock,
/// and auto-skip apply. A translation of zero is dropped and @c errno is
/// set to @c EINVAL. A locked keyboard queues the character as typeahead.
/// @c KT_GE stores the character with the graphic-escape attribute.
///
/// In ANSI or NVT mode the character is sent to the host. Any other
/// connection state drops the character and sets @c errno to @c ENOTCONN.
///
/// @param hSession Session handle.
/// @param input Next character in the local encoding. Must address a character.
/// @param keytype @c KT_STD stores an ordinary character. @c KT_GE stores it
/// with the graphic-escape attribute.
/// @param cause Why the character is being entered (@c IA_KEY, @c IA_PASTE,
/// @c IA_STRING, and the other @c iaction values). Used as the trace label.
/// @param skipped Optional. Cleared on entry. In 3270 mode, set when storing
/// the character walks the cursor past a field attribute. @c NULL ignores it.
///
/// @return @p input advanced past the consumed character.
LIB3270_INTERNAL const char * key_ACharacter(H3270 *hSession, const char *input, enum keytype keytype, enum iaction cause, char *skipped);

// LIB3270_INTERNAL void status_compose(int on, unsigned char c, enum keytype keytype);

/// @brief Turn on keyboard-lock bits.
///
/// ORs @p bits into the session @c kybdlock field. When the stored value
/// changes, listeners are notified with @c LIB3270_MESSAGE_KYBDLOCK.
/// When that change also makes the @c LIB3270_KL_DEFERRED_UNLOCK bit in
/// @p bits differ from the bit already stored, @c unlock_delay_time is
/// set to the current time.
///
/// @param session Session handle.
/// @param bits Lock bits to set. Several @c LIB3270_KEYBOARD_LOCK_STATE
/// values may be combined.
LIB3270_INTERNAL void kybdlock_set(H3270 *session, LIB3270_KEYBOARD_LOCK_STATE bits);

/// @brief Turn off keyboard-lock bits.
///
/// Clears every @c kybdlock bit that is set in @p bits. When the stored
/// value changes, listeners are notified with @c LIB3270_MESSAGE_KYBDLOCK.
/// Turning off @c LIB3270_KL_DEFERRED_UNLOCK sets @c unlock_delay_time
/// to zero.
///
/// A value with every bit set, including -1, clears the whole lock. The
/// complement of one lock bit, such as @c ~LIB3270_KL_AWAITING_FIRST,
/// clears every bit except that one.
///
/// @param hSession Session handle.
/// @param bits Lock bits to clear.
LIB3270_INTERNAL void kybdlock_clear(H3270 *hSession, LIB3270_KEYBOARD_LOCK_STATE bits);

LIB3270_INTERNAL void kybdlock_notify(H3270 *hSession, LIB3270_KEYBOARD_LOCK_STATE bits);

#ifdef __cplusplus
}
#endif
