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
#include <lib3270.h>

#ifdef __cplusplus
extern "C"
{
#endif

	/// @brief Creates a TN3270 session.
	/// @param model			Terminal model (NULL for default).
	/// @param gui				If non zero use defaults for graphical interfaces.
	/// @param display_charset	The display charset (NULL for default).
	/// @param host_charset		The host charset (NULL for bracket).
	/// @return Handle of the new session (release it with lib3270_session_free to avoid memory leaks).
	LIB3270_EXPORT H3270 *lib3270_session_new(const char *model, int gui, const char *display_charset, const char *host_charset);

	/// @brief Closes a TN3270 session releasing resources.
	/// @param hSession handle of the session to close.
	LIB3270_EXPORT void lib3270_session_free(H3270 *hSession);

	/// @brief Associate user data with 3270 session.
	/// @param hSession The session handle.
	/// @param ptr The pointer to store in the session. This pointer will be returned by lib3270_session_get_userdata.
	LIB3270_EXPORT void lib3270_session_set_userdata(H3270 *hSession, void *ptr);

	/// @brief Get associated user data.
	/// @param hSession The session handle.
	/// @return The pointer previously set by lib3270_session_set_userdata or NULL if not set.
	LIB3270_EXPORT void *lib3270_session_get_userdata(H3270 *hSession);

	LIB3270_EXPORT void lib3270_autoptr_cleanup_H3270(H3270 **ptr);

	/// @brief Register a function interested in a state change.
	/// @param hSession	Session handle.
	/// @param tx		State ID
	/// @param func		Callback
	/// @param data		Data
	/// @return State change identifier.
	LIB3270_EXPORT const void *lib3270_register_state_change(H3270 *hSession, LIB3270_STATE tx, void (*func)(H3270 *, int, void *), void *data);

	/// @brief Unregister a function interested in a state change.
	/// @param hSession	Session handle.
	/// @param id		State change identifier.
	LIB3270_EXPORT void lib3270_unregister_state_change(H3270 *hSession, LIB3270_STATE tx, const void *id);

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
	/// @see lib3270_get_session_callbacks
	/// @see lib3270_register_state_change
	/// @see lib3270_set_popup_handler
	/// @see lib3270_log_close
	/// @see lib3270_trace_close
	LIB3270_EXPORT void lib3270_session_reset_callbacks(H3270 *hSession);

	/// @brief Connect to defined host.
	/// This function starts the process of establishing a connection to remote
	/// host without blocking the calling thread. It sets up necessary parameters
	/// and begins the connection attempt, allowing other operations to proceed
	/// concurrently.
	/// @param hSession	Session handle.
	/// @param seconds		Seconds to wait for connection (-1 for default).
	/// @return 0 for success, non zero if fails (sets errno).
	/// @retval ENODATA	The host URL is empty.
	/// @retval EINVAL		The host URL is invalid.
	/// @retval EBUSY		Connection already in progress.
	/// @retval EISCONN	Session is connected.
	/// @retval -1			Unexpected error.
	LIB3270_EXPORT int lib3270_session_connect(H3270 *hSession, int seconds);

	/// @brief Connect by URL
	/// @param hSession	Session handle.
	/// @param url		Host URL (NULL for default)
	/// @param seconds	Seconds to wait for connection (-1 for default)
	/// @see lib3270_connect
	/// @return 0 for success, non zero if fails (sets errno).
	/// @retval ENODATA	The host URL is empty.
	/// @retval EINVAL		The host URL is invalid.
	/// @retval EBUSY		Connection already in progress.
	/// @retval EISCONN	Session is connected.
	/// @retval -1			Unexpected error.
	LIB3270_EXPORT int lib3270_session_connect_url(H3270 *hSession, const char *url, int seconds);

	/// @brief Disconnect from host.
	/// @param hSession	Session handle.
	/// @return 0 if ok, non zero if failed (sets errno).
	/// @retval ENOTCONN The session is not connected
	LIB3270_EXPORT int lib3270_session_disconnect(H3270 *hSession);

	LIB3270_EXPORT void lib3270_session_set_id(H3270 *hSession, char id);
	LIB3270_EXPORT char lib3270_session_get_id(H3270 *hSession);

#ifdef __cplusplus
}
#endif
