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
#include <lib3270/screen.h>
#include <lib3270/popup.h>
#include <lib3270/toggle.h>
#include <lib3270/ssl.h>
#include <lib3270/pointer.h>
#include <lib3270/oia.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _lib3270_session_callbacks {

	// Screen
	void (*screen_update)(H3270 *session, const lib3270_screen_contents *out);
	void (*screen_erase)(H3270 *session);
	void (*screen_changed)(H3270 *session, int from, int to);
	void (*screen_display)(H3270 *session);

	// Selection
	void (*selection_changed)(H3270 *session, int start, int end);

	// Dialogs
	int (*popup)(H3270 *hSession, const LIB3270_POPUP *popup);
	void (*ssl_message)(H3270 *hSession, const LIB3270_POPUP *message);

	// OIA
	void (*program_message)(H3270 *session, LIB3270_MESSAGE id, const char *message);
	void (*luname)(H3270 *session, const char *name);

	// @brief Active after controller confirmation and cleared for terminal wait or disconnection; traditionally shown as an underlined A (or B for TN3270E)
	void (*control_unit_state)(H3270 *session, unsigned char on, const char *symbol);
	
	/// @brief Indicates the session ownership/state: (∎, N, S, or ?)
	void (*session_ownership_state)(H3270 *session, const LIB3270_CSTATE cstate, const char *symbol);

	void (*typeahead_state)(H3270 *session, unsigned char on, const char *symbol);

	// Indicates an active physical/logical connection to a 3174/3274-style Control Unit (or TCP/IP host emulating one).	
	void (*session_active_state)(H3270 *session, unsigned char on, const char *symbol);

	void (*script_state)(H3270 *session, unsigned char on, const char *symbol, const char *script_name);

	// Cursor
	void (*cursor_move)(H3270 *session, unsigned int baddr, unsigned char type, unsigned short row, unsigned short col);

	// Pointer
	void (*pointer_mode)(H3270 *session, LIB3270_POINTER id);

	// Actions
	void (*key_aid)(H3270 *hSession, unsigned char aid_code);
	int	 (*action)(H3270 *hSession, const char *name, const char *arg);
	void (*ring_bell)(H3270 *hSession, int id);

	/// @brief Run autologin script.
	/// @return 0 if the script has started, error code if not
	/// @retval ENODATA The autologin script is not defined.
	int (*autologin)(H3270 *session);


	// TODO: Check if this are still necessary
	void (*set_width)(H3270 *session, int width);
	void (*update_viewsize)(H3270 *session, unsigned short rows, unsigned short cols);
	void (*update)(H3270 *session, int baddr, unsigned short ebc, const char *asc, unsigned short attr, unsigned char cursor);
	void (*update_toggle)(H3270 *session, LIB3270_TOGGLE_ID ix, unsigned char value, LIB3270_TOGGLE_TYPE reason, const char *name);
	void (*update_connect)(H3270 *session, unsigned char connected);
	void (*update_model)(H3270 *session, const char *name, int model, int rows, int cols);
	void (*update_ssl)(H3270 *session, LIB3270_SSL_STATE state);
	void (*update_url)(H3270 *session, const char *url);

	void (*set_timer)(H3270 *session, unsigned char on);
	void (*set_selection)(H3270 *session, unsigned char on);
	void (*ctlr_done)(H3270 *session);

	// Returns 0 to indicate that reconnection is allowed and no error code is present.
	int (*reconnect_allowed)(H3270 *session);

	int  (*print)(H3270 *session, LIB3270_CONTENT_OPTION mode);
	int  (*save)(H3270 *session, LIB3270_CONTENT_OPTION mode, const char *filename);
	int  (*load)(H3270 *hSession, const char *filename);


	/// @brief Check for policy by name
	/// @return 0 if the policy is allowed, non zero if the policy is denied.
	int (*check_policy)(H3270 *hSession, const char *name, int default_value);
} lib3270_session_callbacks;

/// @brief Get lib3270 callback table.
/// @param hSession	TN3270 Session.
/// @param revision	Expected lib3270 revision.
/// @param sz		Expected lib3270_session_callbacks struct length.
/// @return Callback table if ok, NULL if failed.
LIB3270_EXPORT lib3270_session_callbacks * lib3270_session_callbacks_get(H3270 *hSession, const char *revision, unsigned short sz);

/// @brief Restore the built-in session callbacks.
///
/// Clears the session callback table and installs the library defaults.
/// The popup handler is restored, and the session log and trace are closed.
/// Listeners registered with lib3270_register_state_change() stay in place.
///
/// Display, erase, and resume redraw the screen. A selection change redraws
/// that range. Print, save, and load report that the operation is unsupported.
/// An action name with no built-in action fails with ENOENT. Reconnection is
/// allowed, and a policy check returns the default value it was given.
///
/// lib3270_session_new() leaves the session in this state.
/// @param hSession	Session handle.
/// @see lib3270_session_callbacks_get
/// @see lib3270_register_state_change
LIB3270_EXPORT void lib3270_session_callbacks_reset(H3270 *hSession);

#ifdef __cplusplus
}
#endif
