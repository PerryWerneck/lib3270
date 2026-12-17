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

/*
 * Contatos:
 *
 * perry.werneck@gmail.com      (Alexandre Perry de Souza Werneck)
 * erico.mendonca@gmail.com     (Erico Mascarenhas Mendonça)
 *
 */

#include <config.h>

#ifdef HAVE_UNISTD_H
	#include <unistd.h>
#endif

#include <internals.h>

#include "telnetc.h"
#include <private/host.h>
#include <private/status.h>
#include <errno.h>
#include <private/log.h>
#include <lib3270/trace.h>
#include <lib3270/toggle.h>
#include <lib3270/ssl.h>
#include <private/session.h>
#include <private/intl.h>
#include <private/trace.h>
#include <private/pointer.h>
#include <private/util.h>
#include <string.h>

#include <private/network.h>
#include <private/nonssl.h>

#ifdef HAVE_OPENSSL
	#include <private/openssl.h>
#endif // HAVE_OPENSSL

#include <uriparser/Uri.h>

LIB3270_EXPORT int lib3270_session_connect_url(H3270 *hSession, const char *url, int seconds) {
	if(url && *url) {
		lib3270_host_set_url(hSession,url);
	}
	return session_connect(hSession,seconds);
}

LIB3270_EXPORT int lib3270_session_connect(H3270 *hSession, int seconds) {

	// Enable autostart...
	hSession->autostart = 1;

	// ... and connect
	return session_connect(hSession,seconds);

}

LIB3270_INTERNAL int session_connect(H3270 *hSession, int seconds) {

	if(seconds < 0) {
		seconds = hSession->connection.timeout;
	}

	if(!(hSession->connection.url && *hSession->connection.url)) {
		trace_event(hSession,"No URL to connect to\n");
		return ENODATA;
	}

	if(!lib3270_allow_connect(hSession)) {
		debug("%s:%s",__FUNCTION__,strerror(errno));
		trace_event(hSession,"Unable to connect: %s\n",strerror(errno));
		return errno == 0 ? -1 : errno;
	}

	// https://uriparser.github.io/doc/api/latest/
	UriUriA uri;
	const char * errorPos;
	if(uriParseSingleUriA(&uri, hSession->connection.url, &errorPos) != URI_SUCCESS) {
		return EINVAL;	
	}

	// Extract scheme
	size_t szscheme = (uri.scheme.afterLast-uri.scheme.first);
	if(!szscheme) {
		return EINVAL;
	}
	char scheme[szscheme+2];
	strncpy(scheme,uri.scheme.first,szscheme);
	scheme[szscheme] = 0;

	debug("Scheme is '%s'",scheme);

	// Extract hostname
	size_t szhost = (uri.hostText.afterLast-uri.hostText.first);
	if(!szhost) {
		return EINVAL;
	}
	char hostname[szhost+2];
	strncpy(hostname,uri.hostText.first,szhost);
	hostname[szhost] = 0;

	// Extract port
	size_t szport = (uri.portText.afterLast-uri.portText.first);
	char port[szport+2];
	if(szport) {
		strncpy(port,uri.portText.first,szport);
	}
	port[szport] = 0;

	uriFreeUriMembersA(&uri);

	debug("%s(%s,%s,%u)",__FUNCTION__,hostname,port,seconds);

	//
	// Prepare to connect.
	//
	set_ssl_state(hSession,LIB3270_SSL_UNDEFINED);

	snprintf(
	    hSession->full_model_name,
	    LIB3270_FULL_MODEL_NAME_LENGTH,
	    "IBM-327%c-%d%s",
	    hSession->m3279 ? '9' : '8',
	    hSession->model_num,
	    hSession->extended ? "-E" : ""
	);

	hSession->ever_3270	= 0;

	//
	// Starting 'connect' task.
	//
	trace_event(
		hSession,
		"Connecting to %s:%s with %d seconds timeout\n",
			hostname,
			port,
			seconds
	);

	// Setup connection
	{
		int rc = 0;

		if(!strcasecmp(scheme,"tn3270")) {

			// Dont use SSL
			nonssl_setup(hSession);

	#ifdef HAVE_OPENSSL
		} else if(!strcasecmp(scheme,"tn3270s")) {

			rc = openssl_setup(hSession);

	#endif // HAVE_OPENSSL
		} else {

			rc = ENOTSUP;
		
		}

		if(rc) {
			
			static const LIB3270_POPUP failed = {
				.name		= "scheme-init-failed",
				.type		= LIB3270_NOTIFY_CRITICAL,
				.title		= N_("Connection error"),
				.summary	= N_("Connection scheme initialization failed"),
				.body		= "",
				.label		= N_("OK")
			};

			lib3270_autoptr(LIB3270_POPUP) popup =
				lib3270_popup_clone_printf(
					&failed,
					_("Initialization scheme '%s' in URL %s failed with error '%s'"),
					scheme,
					hSession->connection.url,
					strerror(rc)
				);

			lib3270_popup(hSession, popup, 0);
			connection_close(hSession,rc);
			return rc;

		}

	}

	pointer_locked(hSession);
	notify_new_state(hSession, LIB3270_STATE_RESOLVING, 1);
	message_changed(hSession, LIB3270_MESSAGE_RESOLVING);

	hSession->connection.timeout = seconds;
	hSession->connection.context = resolv_hostname(hSession,hostname,port,seconds);

	if(!hSession->connection.context) {
		// No context, the DNS query has failed, call disconnect to clear flags.
		trace_event(hSession,"Unable to start DNS resolver\n");
		connection_close(hSession,ENOTCONN);
		return errno = ENOTCONN;
	}

	// Got context, the connect is running.
	return 0;

 }

 static void connection_complete(H3270 *hSession) {
	
	setup_session(hSession);
	set_connected_initial(hSession);

#ifdef _WIN32
	{

		// Set timeouts for windows sockets

	}
#else 
	{

		// Set timeouts for linux sockets

		struct timeval timeout;      
		timeout.tv_sec = hSession->connection.auto_disconnect * 60;
		timeout.tv_usec = 0;

		if (setsockopt(hSession->connection.sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout) < 0) {
			LIB3270_POPUP popup = {
				.name		= "socket-timeout-failed",
				.type		= LIB3270_NOTIFY_NETWORK_ERROR,
				.title		= _("Network I/O error"),
				.summary	= _("Unable to set socket receive timeout"),
				.body		= strerror(errno),
				.label		= _("OK")
			};
			connection_close(hSession,errno);
			lib3270_popup(hSession, &popup, 0);
			return;
		}

		if (setsockopt(hSession->connection.sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout) < 0) {
			LIB3270_POPUP popup = {
				.name		= "socket-timeout-failed",
				.type		= LIB3270_NOTIFY_NETWORK_ERROR,
				.title		= _("Network I/O error"),
				.summary	= _("Unable to set socket send timeout"),
				.body		= strerror(errno),
				.label		= _("OK")
			};
			connection_close(hSession,errno);
			lib3270_popup(hSession, &popup, 0);
			return;
		}

	}
#endif


 }

#ifdef _WIN32
 void set_connected_socket(H3270 *hSession, SOCKET sock) {
#else
 void set_connected_socket(H3270 *hSession, int sock) {
#endif //_WIN32

	debug("%s(%d)",__FUNCTION__,sock);

	trace_dsn(
		hSession,
		"Connected to %s\n", 
		hSession->connection.url
	);
	
	if(hSession->connection.context) {
		trace_network(hSession,"Connection established, cleaning 'connect' context\n");
		hSession->connection.context->finalize(hSession,hSession->connection.context);
		hSession->connection.context = NULL;
	}

	hSession->connection.sock = sock;

	if(hSession->ssl.host) {

		hSession->ssl.start(hSession,connection_complete);

	} else {

		trace_network(hSession,"Starting non-tls context\n");
		setup_non_tls_context(hSession);
		connection_complete(hSession);

	}

 }

 int lib3270_allow_connect(const H3270 *hSession) {
	//
	// Can't reconnect if already reconnecting *OR* there's an open popup
	// (to avoid open more than one connect error popup).
	//
	if(hSession->auto_reconnect_inprogress) {
		debug("%s: auto_reconnect_inprogress",__FUNCTION__);
		errno = EBUSY;
		return 0;
	}

	// Is the session disconnected?
	if(!lib3270_is_disconnected(hSession)) {
		debug("%s: is_disconnected=FALSE",__FUNCTION__);
		errno = EISCONN;
		return 0;
	}

	// Do I have a defined host?
	if(!(hSession->connection.url && *hSession->connection.url)) {
		debug("%s('%s')",__FUNCTION__,hSession->connection.url);
		errno = ENODATA;
		return 0;
	}

	return 1;
}


