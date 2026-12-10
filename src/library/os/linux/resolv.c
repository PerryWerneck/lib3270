/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright (C) 2025 Banco do Brasil S.A.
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

 #define _GNU_SOURCE
 #include <config.h>

 #include <lib3270/defs.h>
 #include <private/network.h>
 #include <private/intl.h>
 #include <private/mainloop.h>
 
 #include <sys/signalfd.h>
 #include <signal.h>           // Definition of SIG_* constants
 #include <unistd.h>
 #include <sys/types.h>
 #include <sys/socket.h>
 #include <netdb.h>
 #include <string.h>
 #include <arpa/inet.h>

 #include <lib3270.h>
 #include <private/mainloop.h>
 #include <private/log.h>
 #include <lib3270/popup.h>
 #include <private/trace.h>
 #include <lib3270/memory.h>
 #include <private/session.h>
 #include <malloc.h>

 #include <internals.h>

 typedef struct {
	LIB3270_NET_CONTEXT parent;
	H3270 *hSession;
	struct addrinfo hints;
	struct gaicb *list[1];

	void *timer;

	char *hostname;
	char *service;

 } Context;

 /// @brief Called with the user asks for disconnection/cancel.
 /// @param hSession The tn3270 session.
 /// @param context The current context
 /// @return 0 if ok
 static int cancel(H3270 *hSession, Context *context) {	
	return gai_cancel(context->list[0]);
 }

 static int finalize(H3270 *hSession, Context *context) {

	debug("%s: Releasing resolver context %p",__FUNCTION__,context);

	if(context->timer) {
		hSession->timer.remove(hSession,context->timer);
		context->timer = NULL;
	}
	
	if(context->list[0]) {
		if(context->list[0]->ar_result) {
			freeaddrinfo(context->list[0]->ar_result);
			context->list[0]->ar_result = NULL;
		}
		free(context->list[0]);
		context->list[0] = NULL;
	}

	debug("%s",__FUNCTION__);

	lib3270_free(context);

	return 0;

 }

//  static void net_response(H3270 *hSession, int sock, LIB3270_IO_FLAG flag, Context *context) {

// 	debug("%s: GOT response on context %p socket %d",__FUNCTION__,context,context->sock);

//     struct signalfd_siginfo ssi;
//     ssize_t rret;

// 	while(1) {

//  		while ((rret = read(sock, &ssi, sizeof(ssi))) == -1 && errno == EINTR);

//     	if (rret == -1) {

//         	if (errno == EAGAIN || errno == EWOULDBLOCK)
//             	return;

// 	    } else if (rret != sizeof(ssi)) {

// 			LIB3270_POPUP popup = {
// 				.name		= "dns-error",
// 				.type		= LIB3270_NOTIFY_CONNECTION_ERROR,
// 				.title		= _("DNS error"),
// 				.summary	= _("Error resolving host name"),
// 				.body		= _("Unexpected number of bytes read from signalfd"),
// 				.label		= _("OK")
// 			};

// 			connection_close(hSession,-1);
// 			lib3270_popup(hSession, &popup, 0);

// 			return;

// 		}  else if (ssi.ssi_code != SI_ASYNCNL) {

// 			LIB3270_POPUP template = {
// 				.name		= "dns-error",
// 				.type		= LIB3270_NOTIFY_CONNECTION_ERROR,
// 				.title		= _("DNS error"),
// 				.summary	= _("Error resolving host name"),
// 				.body		= "",
// 				.label		= _("OK")
// 			};

// 			lib3270_autoptr(LIB3270_POPUP) popup =
// 				lib3270_popup_clone_printf(
// 					&template,
// 					_("Received signal with unexpected si_code '%d' while connecting to %s"),
// 					ssi.ssi_code,
// 					hSession->connection.url
// 				);

// 			connection_close(hSession,-1);
// 			lib3270_popup(hSession, popup, 0);

// 			return;

// 		}

// 		// Handle DNS response
// 		struct gaicb *req = (void *) ssi.ssi_ptr;
// 		{
// 			int rc = gai_error(req);
// 			if(rc != 0) {

// 				if(rc == EAI_INPROGRESS) {
// 					trace_network(hSession,"DNS request still in progress\n");
// 					continue;
// 				}

// 				LIB3270_POPUP popup = {
// 					.name		= "dns-error",
// 					.type		= LIB3270_NOTIFY_CONNECTION_ERROR,
// 					.title		= _("DNS error"),
// 					.summary	= _("Error resolving host name"),
// 					.body		= gai_strerror(rc),
// 					.label		= _("OK")
// 				};

// 				connection_close(hSession,-1);
// 				lib3270_popup(hSession, &popup, 0);
// 				return;

// 			} else {

// 				trace_network(hSession,"DNS request completed\n");

//  				int rc = connect_addrinfo(
// 					hSession,
// 					req->ar_result,
// 					context->list[0]->ar_name,
// 					context->list[0]->ar_service
// 				);

// 				if(!rc) {
// 					return;
// 				}

// 			}

// 		}

// 	}

//  }

 static int net_timeout(H3270 *hSession, Context *context) {

	debug("%s: TIMEOUT",__FUNCTION__);

	context->timer = NULL;

	int rc = gai_cancel(context->list[0]);
	connection_close(hSession,-1);

	debug("gai_cancel() = %d",rc);

	if(rc) {

		LIB3270_POPUP popup = {
			.name		= "dns-error",
			.type		= LIB3270_NOTIFY_CONNECTION_ERROR,
			.title		= _("DNS error"),
			.summary	= _("Unexpected response to cancel request"),
			.body		= gai_strerror(rc),
			.label		= _("OK")
		};

		lib3270_popup(hSession, &popup, 0);

	} else {

		LIB3270_POPUP popup = {
			.name		= "dns-timeout",
			.type		= LIB3270_NOTIFY_CONNECTION_ERROR,
			.title		= _("DNS error"),
			.summary	= _("Unable to resolve host name"),
			.body		= strerror(ETIMEDOUT),
			.label		= _("OK")
		};

		lib3270_popup(hSession, &popup, 0);

	}
	return 0;
 }

 struct dns_state {
	int err;
 };

 static int popup_failure(H3270 *hSession, struct dns_state *args) {

	LIB3270_POPUP popup = {
		.name		= "dns-error",
		.type		= LIB3270_NOTIFY_CONNECTION_ERROR,
		.title		= _("DNS error"),
		.summary	= _("Unable to resolve host name"),
		.body		= gai_strerror(args->err),
		.label		= _("OK")
	};

	connection_close(hSession,-1);
	lib3270_popup(hSession, &popup, 0);

	return 0;
 }

 // Callback executed in a separate thread when DNS resolution completes
 static void on_dns_resolver_complete(union sigval sv) {

	debug("%s",__FUNCTION__);

    Context *context = (Context *) sv.sival_ptr;

	struct dns_state state;
	state.err = gai_error(context->list[0]);

	if (state.err == 0) {

		// DNS Resolved
		debug("%s: DNS resolution complete",__FUNCTION__);
		
		int rc = connect_addrinfo(
			context->hSession,
			context->list[0]->ar_result,
			context->list[0]->ar_name,
			context->list[0]->ar_service
		);

		debug("%s: connect_addrinfo response was %d",__FUNCTION__,rc);
		
	} else {

		// DNS Resolution failed.
		debug("%s: DNS Resolution failed: %s",__FUNCTION__,gai_strerror(state.err));

		// Forward action to main thread.
		post_action(
			context->hSession,
			(void(*)(H3270 *, void *)) popup_failure,
			&state,
			sizeof(state)
		);

	}

 }

 ///
 /// @brief Asynchronously resolves the hostname to an IP address.
 ///
 /// This function takes a hostname as input and performs an asynchronous DNS
 /// resolution to obtain the corresponding IP address. It uses non-blocking
 /// operations to ensure that the main thread is not blocked while waiting for
 /// the DNS resolution to complete.
 ///
 /// @param hostname The hostname to be resolved.
 /// @param service The service/port name.
 /// @param timeout The connection timeout in seconds.
 /// @return The resolver network context, NULL if failed.
 ///
 LIB3270_INTERNAL LIB3270_NET_CONTEXT * resolv_hostname(H3270 *hSession, const char *hostname, const char *service, time_t timeout) {

	// Reference: https://github.com/kazuho/examples/blob/master/getaddrinfo_a%2Bsignalfd.c

	debug("Connection %s:%s",hostname,service);

	// Allocate and setup context
	Context *context = lib3270_malloc(sizeof(Context) + strlen(hostname) + strlen(service) + 3);
	memset(context,0,sizeof(Context));
	context->hSession = hSession;
	context->hostname = (char *) (context + 1);
	strcpy(context->hostname,hostname);
	context->service = context->hostname + strlen(hostname) + 1;
	strcpy(context->service,service);	
	
	// Set disconnect handler
	context->parent.disconnect = (void *) cancel;
	context->parent.finalize = (void *) finalize;

	// Setup DNS search
	context->list[0] = malloc(sizeof(struct gaicb));
	memset(context->list[0],0,sizeof(struct gaicb));

	context->list[0]->ar_name = context->hostname;
	context->list[0]->ar_service = context->service;

	context->hints.ai_family 		= AF_UNSPEC;	// Allow IPv4 or IPv6
	context->hints.ai_socktype		= SOCK_STREAM;	// Stream socket
	context->hints.ai_flags			= AI_PASSIVE;	// For wildcard IP address
	context->hints.ai_protocol		= 0;			// Any protocol
	context->list[0]->ar_request 	= &context->hints;

	struct sigevent sev;
	memset(&sev,0,sizeof(sev));
	sev.sigev_notify = SIGEV_THREAD;
    sev.sigev_notify_function = on_dns_resolver_complete;
    sev.sigev_value.sival_ptr = context; // Passed to callback via sv.sival_ptr

	// Send request.
	int ret = getaddrinfo_a(GAI_NOWAIT, context->list, 1, &sev);
	if(ret) {

		connection_close(hSession,-1);

		LIB3270_POPUP popup = {
			.name		= "dns-error",
			.type		= LIB3270_NOTIFY_CONNECTION_ERROR,
			.title		= _("DNS error"),
			.summary	= _("Unable to resolve host name"),
			.body		= gai_strerror(ret),
			.label		= _("OK")
		};

		lib3270_popup(hSession, &popup, 0);

		return NULL;

	}

	context->timer = hSession->timer.add(hSession,timeout*1000,(void *) net_timeout,context);

	return (LIB3270_NET_CONTEXT *) context;
 }
