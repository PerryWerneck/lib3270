/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright (C) 2025 Perry Werneck <perry.werneck@gmail.com>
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
 #define _GNU_SOURCE
 #include <config.h>

 #ifdef _WIN32
	#include <winsock2.h>
	#include <windows.h>
 #else
	 #include <sys/socket.h>
 #endif

 #include <time.h>
 #include <lib3270/defs.h>
 #include <lib3270/popup.h>
 #include <lib3270/ssl.h>
 #include <netdb.h>

 #define NETWORK_BUFFER_LENGTH	16384

 typedef struct lib3270_ssl_message {
	LIB3270_POPUP_HEAD			///< @brief Standard popup fields.
	const char		* icon;		///< @brief Icon name from https://specifications.freedesktop.org/icon-naming-spec/icon-naming-spec-latest.html
 } LIB3270_SSL_MESSAGE;

 typedef struct _lib3270_net_context {

	const char *name;
	
	/// @brief Disconnect context, doesnt cleanup.
	int (*disconnect)(H3270 *hSession, struct _lib3270_net_context *context);

	/// @brief Release context resources.
	int (*finalize)(H3270 *hSession, struct _lib3270_net_context *context);

	int (*except)(H3270 *hSession, struct _lib3270_net_context *context);

	int (*write)(H3270 *hSession, const void *a , size_t v, struct _lib3270_net_context *context);


 } LIB3270_NET_CONTEXT;

 /// @brief Close connection to host.
 /// @param hSession The TN3270 session
 /// @param code The error code (0 = ok) 
 /// @return 0 if ok or error code if not.
 LIB3270_INTERNAL int connection_close(H3270 *hSession,int code);

 #ifdef _WIN32

	 /// @brief Connection completed, set socket session.
	 /// @param hSession The tn3270 session.
	 /// @param sock The socket to use.
	 /// @return 
	 LIB3270_INTERNAL void set_connected_socket(H3270 *hSession, SOCKET sock);

	 /// @brief DNS resolver completed, wait for connection.
	 /// @param hSession TN3270 session.
	 /// @param sock Socket with pending connection.
	 LIB3270_INTERNAL void set_resolved(H3270 *hSession, SOCKET sock);

 #else

	 /// @brief Connection completed, set socket session.
	 /// @param hSession The tn3270 session.
	 /// @param sock The socket to use.
 	LIB3270_INTERNAL void set_connected_socket(H3270 *hSession, int sock);

	/// @brief Try connect to host.
	/// Try connecting to host, change network context on success.
	/// @param hSession The tn3270 session.
	/// @param sock The socket to connect.
	/// @param addr The address to connect.
	/// @param addrlen Length of addr.
	/// @return 0 if ok (and the network context changed), error code if not.
	LIB3270_INTERNAL int connect_socket(H3270 *hSession, int sock, const struct sockaddr *addr, socklen_t addrlen);
 
	/// @brief Connect using addrinfo structure.
	/// Try connecting to hosts in addr, change network context on success.
	/// @return 0 if ok, non-zero if failed.
	LIB3270_INTERNAL int connect_addrinfo(H3270 *hSession, const struct addrinfo *addr, const char *hostname, const char *service);

 #endif

 LIB3270_INTERNAL void set_connected_initial(H3270 *hSession);
 LIB3270_INTERNAL void net_input(H3270 *hSession, const unsigned char *buffer, size_t len);

 LIB3270_INTERNAL LIB3270_NET_CONTEXT * resolv_hostname(H3270 *hSession, const char *hostname, const char *service, time_t timeout);	
 
 
 LIB3270_INTERNAL void setup_session(H3270 *hSession);

 #ifdef _WIN32
 LIB3270_INTERNAL int set_blocking_mode(H3270 *hSession, SOCKET sock, const unsigned char on);
 #else
 LIB3270_INTERNAL int set_blocking_mode(H3270 *hSession, int sock, const unsigned char on);
 #endif // _WIN32
 
 LIB3270_INTERNAL void setup_non_tls_context(H3270 *hSession);
 
 LIB3270_INTERNAL void set_network_context(H3270 *hSession, LIB3270_NET_CONTEXT *context);

 /// @brief Set SSL message for session.
 /// @param hSession Session handle.
 /// @param message The message to set.
 /// @return 0 if the message was already set, 1 if the message was set.
 LIB3270_INTERNAL int set_ssl_message(H3270 *hSession, const LIB3270_SSL_MESSAGE *message);

 ///
 /// @brief Start TLS/SSL
 /// @param hSession	Session handle.
 /// @param complete	Callback to notify that TLS is complete.
 ///
 /// @return 0 if ok, non zero if failed.
 /// @retval ENOTSUP no SSL support.
 LIB3270_INTERNAL int start_tls(H3270 *hSession, void (*complete)(H3270 *hSession));

 /// @brief Set the popup body based on network error code.
 /// @param popup The popup to update.
 /// @param error The error code
 LIB3270_INTERNAL void set_popup_body(LIB3270_POPUP *popup, int error);

 /// @brief Set SSL state for connection.
 /// @param session The TN3270 Session.
 /// @param state The new state for TLS/SSL
 LIB3270_INTERNAL void set_ssl_state(H3270 *session, LIB3270_SSL_STATE state);

 /// @brief Connect to host keeping the autologin flag unchanged.
 /// @param hSession The TN3270 session.
 /// @param seconds Seconds for timeout (-1 for default);
 /// @return 0 if ok, non zero if failed.
 LIB3270_INTERNAL int session_connect(H3270 *hSession, int seconds);
