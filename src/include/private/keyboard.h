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
#include <lib3270/keyboard.h>

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Character set for a key stored on the 3270 screen.
///
/// @c KT_GE is the keyboard form of a 3270 Graphic Escape (GE, X'08').
/// The character is stored with the graphic-escape attribute and drawn
/// from the APL/graphic set. @c lib3270_keyboard_emulate_input uses it for the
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
/// @c lib3270_keyboard_emulate_input passes @c IA_PASTE while pasting and @c IA_STRING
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

LIB3270_INTERNAL void kybdlock_changed(H3270 *hSession);

typedef enum _ta_type {
	TA_TYPE_DEFAULT,
	TA_TYPE_KEY_AID,
	TA_TYPE_ACTION,
	TA_TYPE_CURSOR_MOVE,
	TA_TYPE_USER
} TA_TYPE;

/// @brief Element in typeahead queue.
struct ta {
	struct ta *next;

	TA_TYPE type;

	union {
		unsigned char aid_code;
		struct {
			void (*fn)(H3270 *, const char *, const char *);
			char *parm[2];
		} def;

		int (*action)(H3270 *);

		struct {
			short rows;
			short cols;
			unsigned char selecting;
			int (*fn)(H3270 *, short, short, unsigned char);
		} move;

	} args;

};

#define KL_OERR_MASK		LIB3270_KL_OERR_MASK
#define KL_OERR_PROTECTED	LIB3270_KL_OERR_PROTECTED
#define KL_OERR_NUMERIC		LIB3270_KL_OERR_NUMERIC
#define KL_OERR_OVERFLOW	LIB3270_KL_OERR_OVERFLOW
#define KL_OERR_DBCS		LIB3270_KL_OERR_DBCS
#define	KL_NOT_CONNECTED	LIB3270_KL_NOT_CONNECTED
#define	KL_AWAITING_FIRST	LIB3270_KL_AWAITING_FIRST
#define	KL_OIA_TWAIT		LIB3270_KL_OIA_TWAIT
#define	KL_OIA_LOCKED		LIB3270_KL_OIA_LOCKED
#define	KL_DEFERRED_UNLOCK	LIB3270_KL_DEFERRED_UNLOCK
#define KL_ENTER_INHIBIT	LIB3270_KL_ENTER_INHIBIT
#define KL_SCROLLED			LIB3270_KL_SCROLLED
#define KL_OIA_MINUS		LIB3270_KL_OIA_MINUS

#define KYBDLOCK_IS_OERR(hSession)	(hSession->kybdlock && !(hSession->kybdlock & ~KL_OERR_MASK))

/* other functions */
//LIB3270_INTERNAL void add_xk(KeySym key, KeySym assoc);
LIB3270_INTERNAL void clear_xks(void);
LIB3270_INTERNAL void do_reset(H3270 *session, Boolean explicit);

/// @brief Set or clear enter-inhibit mode.
/// @param session	Session handle
/// @param inhibit	New state
LIB3270_INTERNAL void kybd_inhibit(H3270 *session, Boolean inhibit);
LIB3270_INTERNAL int  kybd_prime(H3270 *hSession);
LIB3270_INTERNAL void kybd_scroll_lock(Boolean lock);

/// @brief Called when a host connects or disconnects.
LIB3270_INTERNAL void kybd_connect(H3270 *session, int connected, void *dunno);

/// @brief Called when we switch between 3270 and ANSI modes.
LIB3270_INTERNAL void kybd_in3270(H3270 *session, int in3270, void *dunno);

/// @brief Execute an action from the typeahead queue.
/// @return 1 if an action was executed.
LIB3270_INTERNAL int run_ta(H3270 *hSession);

LIB3270_INTERNAL struct ta * new_ta(H3270 *hSession, enum _ta_type type);

/// @brief Put a lib3270 action on the typeahead queue.
LIB3270_INTERNAL void enq_action(H3270 *hSession, int (*fn)(H3270 *));

/// @brief Put a typeahed action on the typeahead queue.
LIB3270_INTERNAL void enq_ta(H3270 *hSession, void (*fn)(H3270 *, const char *, const char *), const char *parm1, const char *parm2);

/// @brief Lock the keyboard because of an operator error.
LIB3270_INTERNAL void operator_error(H3270 *hSession, int error_type);

#ifdef __cplusplus
}
#endif
