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

/// @brief Operator Information Area status flags.
///
/// Identifiers for the independent status indicators maintained by the
/// emulation, separate from LIB3270_MESSAGE, which represents the text in
/// the OIA input-inhibited field.
///
/// The names preserve the traditional x3270/3270 status-line terminology.
/// Applications should use these identifiers as stable API keys, not assume
/// that every host or terminal implementation displays identical glyphs.
///
/// • Column 1 ([4]): Indicates an active physical/logical connection to a 3174/3274-style Control Unit (or TCP/IP host emulating one).
/// • Column 2 (A or B): Indicates the protocol mode (in TN3270 emulators, A = standard TN3270, B = TN3270E; on physical hardware, it denoted coax port group A or B).
/// • Column 3 (∎, N, S, or ?): Indicates the session ownership/state:
///		• ∎ (solid rectangle): Active 3270 host application session (LU-LU mode).
///		• S or stick figure (🧍): SSCP-LU (system services / VTAM) session.
///		• N: NVT (ASCII/line) mode.
///		• ?: Unbound (connected to the server, but not yet bound to an LU
///
/// @see LIB3270_MESSAGE
typedef enum _lib3270_oia {
	LIB3270_OIA_CONNECTION_STATE,		///< @brief Indicates an active physical/logical connection to a 3174/3274-style Control Unit (or TCP/IP host emulating one).
	LIB3270_OIA_PROTOCOL_MODE,			///< @brief Control-unit status indicator. Active after controller confirmation and cleared for terminal wait or disconnection; traditionally shown as an underlined A (or B for TN3270E).
	LIB3270_OIA_APP_SESSION,			///< @brief 3270 application-session indicator. Active in 3270 mode, when the host session is not in SSCP-LU or NVT mode; the traditional display is a solid box.
	LIB3270_OIA_TYPEAHEAD,				///< @brief Typeahead indicator. Active while keyboard input or actions are queued because the terminal keyboard is inhibited; traditionally shown as T.
	LIB3270_OIA_PRINTER,				///< @brief Printer-session indicator. Active while a printer session or printer status is active; traditionally shown as P.
	LIB3270_OIA_REVERSE,				///< @brief Reverse-input-mode indicator. Active while reverse input mode is enabled; traditionally shown as R.
	LIB3270_OIA_SCRIPT,					///< @brief Script-indicator. Active while a script is running; traditionally shown as s and reported by lib3270_has_active_script().

	LIB3270_OIA_STATUS_COUNT			///< @brief Number of status fields in this enum. Reserved as an array-size sentinel and not an active OIA indicator.

} LIB3270_OIA_STATUS;

/// @brief 3270 OIA program messages.
///
/// Text for the input-inhibited field of the Operator Information Area
/// (the 3270 status line). The terminal shows an X plus the reason the
/// keyboard will not accept input. The names follow the TN3270 status-line
/// indicators: X SYSTEM, the clock (X Wait), X -f, and the protected,
/// numeric, and overflow operator errors.
///
/// lib3270_get_program_message_as_string() returns the text for each value.
/// LIB3270_MESSAGE_USER and any greater value are reserved for the application.
///
/// @see lib3270_get_program_message
/// @see lib3270_get_program_message_as_string
/// @see lib3270_get_lock_status
typedef enum _LIB3270_MESSAGE {
	LIB3270_MESSAGE_NONE,				///< @brief No message. The terminal is ready for input.
	LIB3270_MESSAGE_SYSWAIT,			///< @brief "X System". The host left the keyboard disabled: a Write arrived without the WCC keyboard-restore bit while a terminal wait was pending.
	LIB3270_MESSAGE_TWAIT,				///< @brief "X Wait" (clock). Terminal wait after an AID key (Enter, Clear, PA, or PF); the host has yet to answer.
	LIB3270_MESSAGE_CONNECTED,			///< @brief "X Connected". The session is connected to the host.
	LIB3270_MESSAGE_DISCONNECTED,		///< @brief "X Not Connected". There is no host session.
	LIB3270_MESSAGE_AWAITING_FIRST,		///< @brief "X". Connected, with the keyboard locked until the first host output or a WCC keyboard restore.
	LIB3270_MESSAGE_MINUS,				///< @brief "X -f". The requested function is unavailable (minus function), such as a PF or PA key in SSCP-LU mode. Reset clears it.
	LIB3270_MESSAGE_PROTECTED,			///< @brief "X Protected". Input was attempted in a protected field. Reset, then move to an unprotected field.
	LIB3270_MESSAGE_NUMERIC,			///< @brief "X Numeric". A non-numeric character was entered in a numeric-only field.
	LIB3270_MESSAGE_OVERFLOW,			///< @brief "X Overflow". The field cannot hold the character just typed or inserted.
	LIB3270_MESSAGE_INHIBIT,			///< @brief "X Inhibit". Entry is inhibited, for example after a Query Reply is sent and until the host writes again.
	LIB3270_MESSAGE_KYBDLOCK,			///< @brief "X". The keyboard is locked.

	LIB3270_MESSAGE_X,					///< @brief "X". Deferred unlock: the host restored the keyboard and the unlock delay is still running.
	LIB3270_MESSAGE_RESOLVING,			///< @brief "X Resolving". The host name is being resolved (DNS query in progress).
	LIB3270_MESSAGE_CONNECTING,			///< @brief "X Connecting". The TCP connection to the host is in progress.

	LIB3270_MESSAGE_USER				///< @brief First value an application may use for its own program messages.

} LIB3270_MESSAGE;

/// @brief Get the current OIA program message.
///
/// @param hSession	Session handle.
///
/// @return The current LIB3270_MESSAGE, or LIB3270_MESSAGE_NONE when no
///         program message is active.
///
/// @see LIB3270_MESSAGE
/// @see lib3270_get_program_message_as_string
/// @see lib3270_get_lock_status
LIB3270_EXPORT LIB3270_MESSAGE lib3270_get_program_message(const H3270 *hSession);

/// @brief Get the text displayed for the current OIA program message.
///
/// Returns the localized status-line text associated with
/// lib3270_get_program_message(). Applications may set a custom program-message
/// converter through the session charset callbacks.
///
/// @param hSession	Session handle.
/// @return Constant string with the program-message text.
///
/// @see LIB3270_MESSAGE
/// @see lib3270_get_program_message
LIB3270_EXPORT const char * lib3270_get_program_message_as_string(const H3270 *hSession);

/// @brief Get the reason the terminal is not ready for input.
///
/// This function combines the internal keyboard-lock state with the OIA
/// program message. It is the status to check before sending an action or
/// waiting for terminal input.
///
/// @param hSession	Session handle.
/// @return LIB3270_MESSAGE_KYBDLOCK when the keyboard is locked,
///         the current LIB3270_MESSAGE when another input inhibitor is active,
///         or LIB3270_MESSAGE_NONE when the terminal is ready.
///
/// @see lib3270_is_ready
/// @see lib3270_get_program_message
LIB3270_EXPORT LIB3270_MESSAGE lib3270_get_lock_status(const H3270 *hSession);

/// @brief Check the OIA control-unit status indicator.
///
/// This flag corresponds to the underlined A/B position in the left part of
/// the traditional 3270 status line. It indicates that controller
/// confirmation is complete and normal 3270 processing is active. The flag is
/// cleared while the terminal is waiting for a host response or is
/// disconnected.
///
/// @param hSession	Session handle.
/// @return Nonzero if the control-unit status is active, zero otherwise.
///
/// @see LIB3270_OIA_PROTOCOL_MODE
/// @see lib3270_oia_get_app_session
// LIB3270_EXPORT int lib3270_oia_get_control_unit_status(const H3270 *hSession);

/// @brief Check the OIA application-session indicator.
///
/// This flag corresponds to the solid-box position at the right of the
/// traditional 3270 controller-status area. It is active only in 3270
/// application mode, and is cleared in TN3270E SSCP-LU mode, NVT mode,
/// reconnecting states, and while disconnected.
///
/// @param hSession	Session handle.
/// @return Nonzero if an application session is active, zero otherwise.
///
/// @see LIB3270_OIA_APP_SESSION
/// @see lib3270_in_3270
// LIB3270_EXPORT int lib3270_oia_get_app_session(const H3270 *hSession);

#ifdef __cplusplus
}
#endif
