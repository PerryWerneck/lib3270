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
 * perry.werneck@gmail.com	(Alexandre Perry de Souza Werneck)
 * erico.mendonca@gmail.com	(Erico Mascarenhas Mendonça)
 *
 */

#include <config.h>
#include <strings.h>
#include <lib3270/defs.h>
#include <lib3270/popup.h>
#include <lib3270/memory.h>
#include <lib3270/charset.h>

#include <private/defs.h>
#include <private/session.h>
#include <private/intl.h>
#include <private/network.h>
#include <private/session.h>
#include <private/trace.h>

#ifdef _WIN32
	#include <private/win32_poll.h>
#endif // _WIN32

#include <private/keyboard.h>
#include <private/ansi.h>
#include <private/toggle.h>
#include <private/screen.h>
#include <private/ctlr.h>
#include "ftc.h"
#include <private/3270ds.h>
#include <private/popup.h>
#include <lib3270/trace.h>
#include <private/log.h>
#include <lib3270/properties.h>
#include <private/mainloop.h>
#include <private/screen.h>
#include <lib3270/script.h>
#include <stdlib.h>

LIB3270_EXPORT void lib3270_autoptr_cleanup_H3270(H3270 **ptr) {
	lib3270_session_free(*ptr);
	*ptr = NULL;
}

///
/// @brief Closes a TN3270 session releasing resources.
///
/// @param h handle of the session to close.
///
void lib3270_session_free(H3270 *h) {
	size_t f;

	debug("%s(%p)",__FUNCTION__,h);

	if(!h)
		return;

	// Is there any active script? If yes, finalize it.
	if(h->script) {
		debug("Finalizing %s",h->script->name);
		lib3270_script_free(h->script);
	}

	if(h->connection.context) {
		connection_close(h,-1);
	}

	if(h->task.context) {
		h->task.finalize(h,h->task.context);
		h->task.context = NULL;
	}
	
	if(h->timer.context) {
		h->timer.finalize(h,h->timer.context);
		h->timer.context = NULL;
	}

	if(h->poll.context) {
		h->poll.finalize(h,h->poll.context);
		h->poll.context = NULL;
	}

	if(h->event.finalize) {
		h->event.finalize(h,h->event.context);
	}

	// Do we have pending tasks?
	if(h->tasks) {
		lib3270_log_write(h,LIB3270_STRINGIZE_VALUE_OF(PRODUCT_NAME),"Destroying session with %u active task(s)",h->tasks);
	}

	shutdown_toggles(h);

	// Release state change callbacks
	for(f=0; f<LIB3270_STATE_USER; f++)
		lib3270_linked_list_free(&h->listeners.state[f]);

	// Release toggle change listeners.
	for(f=0; f<LIB3270_TOGGLE_COUNT; f++)
		lib3270_linked_list_free(&h->listeners.toggle[f]);

	// Release action listeners.
	for(f=0; f<LIB3270_ACTION_GROUP_CUSTOM; f++)
		lib3270_linked_list_free(&h->listeners.actions[f]);

	// Release lock listeners.
	lib3270_linked_list_free(&h->listeners.lock);

	// Release Lu names
	if(h->lu.names) {
		lib3270_free(h->lu.names);
		h->lu.names = NULL;
	}

	// Finalize charset
	if(h->charset.context && h->charset.finalize) {
		h->charset.finalize(h, h->charset.context);
		h->charset.context = NULL;
	}

	lib3270_remap_clear(h);

	// Release memory
	#define release_pointer(x) lib3270_free(x); x = NULL;

	release_pointer(h->paste_buffer);

	release_pointer(h->ibuf);
	h->ibuf_size = 0;

	for(f=0; f<(sizeof(h->buffer)/sizeof(h->buffer[0])); f++) {
		release_pointer(h->buffer[f]);
	}

	// Release hostname info
	release_pointer(h->connection.url);

	release_pointer(h->charset.host);
	release_pointer(h->charset.display);

	release_pointer(h->text);
	release_pointer(h->zero_buf);

	release_pointer(h->output.base);

	release_pointer(h->sbbuf);
	release_pointer(h->tabs);

#ifdef _WIN32
	win32_mainloop_free(h);
#endif

	// Release logfile
	lib3270_trace_close(h);
	lib3270_log_close(h);
	lib3270_free(h);

}

static void nop_void() {
}

static int default_action(H3270, const char *, const char *) {
	return errno = ENOENT;
}

static int print(H3270 *session, LIB3270_CONTENT_OPTION GNUC_UNUSED(mode)) {
	lib3270_log_write(session, "print", "%s", "Printing is unavailable");
	lib3270_popup_dialog(session, LIB3270_POPUP_TYPE_WARNING, _( "Can't print" ), _( "Unable to print" ), "%s", strerror(ENOTSUP));
	return errno = ENOTSUP;
}

static int save(H3270 *session, LIB3270_CONTENT_OPTION GNUC_UNUSED(mode), const char *filename) {

	lib3270_log_write(session, "save", "Saving of '%s' is unavailable",filename);

	lib3270_autoptr(char) summary = lib3270_strdup_printf( _("Cant save '%s'"),filename);
	LIB3270_POPUP popup = {
		.name		= "cant-save",
		.type		= LIB3270_POPUP_TYPE_INFO,
		.title		= _("Unsupported call"),
		.summary	= summary,
		.body		= _("The save operation is not supported by this session.")
	};

	lib3270_popup_present(session,&popup);

	return errno = ENOTSUP;
}

static int load(H3270 *session, const char GNUC_UNUSED(*filename)) {

	lib3270_log_write(session, "load", "loading of '%s' is unavailable",filename);

	lib3270_autoptr(char) summary = lib3270_strdup_printf( _("Cant load '%s'"),filename);
	LIB3270_POPUP popup = {
		.name		= "cant-save",
		.type		= LIB3270_POPUP_TYPE_INFO,
		.title		= _("Unsupported call"),
		.summary	= summary,
		.body		= _("The load operation is not supported by this session.")
	};

	lib3270_popup_present(session,&popup);
	
	return errno = ENOTSUP;
}

static void display(H3270 *hSession) {
	hSession->cbk.screen_changed(hSession,0,(hSession->view.rows*hSession->view.cols)-1);
}

static void erase(H3270 *hSession) {
	debug("%s",__FUNCTION__);
	hSession->cbk.screen_display(hSession);
}

static int do_update_region(H3270 *hSession, const lib3270_screen_contents *contents, void *) {
	debug("row=%02d col=%03d len=%02d |%s|",(int) contents->row, (int) contents->col, (int) contents->length, contents->asc);
	hSession->cbk.screen_update(hSession,contents);
	return 0;
}

static void update_region(H3270 *hSession, int bstart, int bend) {
	screen_enumerate_contents(
		hSession, 
		&hSession->charset,
		bstart, 
		bend, 
		do_update_region,
		NULL
	);

#ifdef DEBUG
	{
		size_t maxlen = (hSession->view.rows * hSession->view.cols);
	
		printf("%s(%d,%d):\n",__FUNCTION__,bstart,bend);
		if(bstart != 0) {
			lib3270_autoptr(char) text = lib3270_get_string_at_address(hSession,0,bstart,"\n");
			printf("\x1b[32m%s\x1b[0m",text);
		}
		{
			lib3270_autoptr(char) text = lib3270_get_string_at_address(hSession,bstart,bend-bstart,"\n");
			printf("\x1b[31m%s\x1b[0m",text);
		}
		if(bend != maxlen) {
			lib3270_autoptr(char) text = lib3270_get_string_at_address(hSession,bend+1,maxlen-bend,"\n");
			printf("\x1b[32m%s\x1b[0m",text);
		}

		printf("\n");
	}
#endif
}

///
/// @brief Check if reconnection is allowed.
///
/// Returns 0 to indicate that reconnection is allowed and no error code is present.
/// This function is likely part of a larger process that manages session connections.
/// Returning 0 typically signifies a successful operation or a state where no errors
/// have occurred, allowing the session to attempt reconnection.
///
/// @param hSession A pointer to the H3270 session structure.
/// @return 0 if reconnection is allowed.
static int reconnect_allowed(H3270 *session) {
	return 0;
}

///
/// @brief Checks the policy for the given session and name.
///
/// This function evaluates the policy associated with the specified session
/// and name to determine if it complies with the required rules or constraints.
///
/// @param hSession A pointer to the H3270 session structure.
/// @param name A constant character pointer representing the name to check against the policy.
/// @return 0 if the action was allowed, non zero if not.
static int check_policy(H3270 *hSession, const char *name, int default_value) {

	debug("%s(%s)",__FUNCTION__,name);

#ifdef DEBUG
	static const char *debug_names[] = {
		"X509_V_ERR_DEPTH_ZERO_SELF_SIGNED_CERT",
		"X509_V_ERR_UNABLE_TO_GET_ISSUER_CERT_LOCALLY",
		"X509_V_ERR_UNABLE_TO_VERIFY_LEAF_SIGNATURE",
		"SUBJECT_ALT_NAME_MISMATCH",
	};

	size_t ix;

	for(ix = 0; ix < (sizeof(debug_names)/sizeof(debug_names[0])); ix++) {
		if(!strcasecmp(name,debug_names[ix])) {
			debug("%s: Allowing %s for testing",__FUNCTION__,name);
			return 0;
		}
	}
#endif // DEBUG

	return default_value;
}

static void selection_changed(H3270 *hSession, int start, int end) {
	hSession->cbk.screen_changed(hSession,start,end);
}

static int autologin(H3270 *hSession) {
	debug("%s",__FUNCTION__);

	if(hSession->cbk.check_policy(hSession,"allow_autologin",1)) {
		const char *script_name = getenv("LIB3270_AUTOLOGIN_SCRIPT");
		if(script_name) {
			trace_event(hSession,"Requesting autologin ('%s')\n",script_name);
			lib3270_session_run_script_file(hSession,script_name);
			return 0;
		}
	}
	
	return ENODATA;

}

#ifdef DEBUG
static void control_unit_state(H3270 *, unsigned char, const char *symbol) {
	debug("%s changes to ---> '%s'",__FUNCTION__,symbol);
}
	
static void session_ownership_state(H3270 *, const LIB3270_CSTATE state, const char *symbol) {
	debug("%s changes to ---> '%s' (%d)",__FUNCTION__,symbol,(int) state);
}

static void session_active_state(H3270 *, unsigned char, const char *symbol) {
	debug("%s changes to ---> '%s'",__FUNCTION__,symbol);
}

static void program_message(H3270 *, LIB3270_MESSAGE, const char *message) {
	debug("%s changes to ---> '%s'",__FUNCTION__,message);
}

static void typeahead_state(H3270 *, unsigned char, const char *symbol) {
	debug("%s changes to ---> '%s'",__FUNCTION__,symbol);
}

static void script_state(H3270 *, unsigned char, const char *symbol, const char *) {
	debug("%s changes to ---> '%s'",__FUNCTION__,symbol);
}

#endif // DEBUG

static int def_popup(H3270 *hSession, const LIB3270_POPUP *popup) {
#ifdef DEBUG 
	const char * text[] = {
		popup->name,
		popup->title,
		popup->summary,
		popup->body
	};

	size_t ix;

	for(ix = 0; ix < (sizeof(text)/sizeof(text[0])); ix++) {
		if(text[ix] && *text[ix]) {
			debug("---> %s",text[ix]);
		}
	}
#endif // DEBUG

	return ENOTSUP;
}

void lib3270_session_reset_callbacks(H3270 *hSession) {
	
	// Default calls
	memset(&hSession->cbk,0,sizeof(hSession->cbk));

	#pragma GCC diagnostic push
	#pragma GCC diagnostic ignored "-Wincompatible-pointer-types"

	// Screen
	hSession->cbk.screen_update				= nop_void;
	hSession->cbk.screen_erase				= erase;
	hSession->cbk.screen_changed			= update_region;
	hSession->cbk.screen_display			= display;

	// Selection
	hSession->cbk.selection_changed			= selection_changed;

	// OIA
	hSession->cbk.luname					= nop_void;

#ifdef DEBUG
	hSession->cbk.program_message			= program_message;
	hSession->cbk.control_unit_state		= control_unit_state;
	hSession->cbk.session_ownership_state	= session_ownership_state;
	hSession->cbk.session_active_state		= session_active_state;
	hSession->cbk.typeahead_state			= typeahead_state;
	hSession->cbk.script_state				= script_state;
#else
	hSession->cbk.program_message			= nop_void;
	hSession->cbk.control_unit_state		= nop_void;
	hSession->cbk.session_ownership_state	= nop_void;
	hSession->cbk.session_active_state		= nop_void;
	hSession->cbk.typeahead_state			= nop_void;
	hSession->cbk.script_state				= nop_void;
#endif

	// Cursor
	hSession->cbk.cursor_move				= nop_void;

	// Pointer
	hSession->cbk.pointer_mode 				= nop_void;

	// Actions
	hSession->cbk.key_aid					= nop_void;
	hSession->cbk.ring_bell					= nop_void;

	// Misc
	hSession->cbk.check_policy				= check_policy;

	// Legacy
	hSession->cbk.update_viewsize			= nop_void;
	hSession->cbk.update_connect			= nop_void;
	hSession->cbk.update_model				= nop_void;
	hSession->cbk.update_toggle				= nop_void;
	hSession->cbk.set_selection 			= nop_void;
	hSession->cbk.ctlr_done					= nop_void;
	hSession->cbk.changed					= nop_void;
	hSession->cbk.update_ssl				= nop_void;
	hSession->cbk.set_width					= nop_void;
	hSession->cbk.autologin					= autologin;
	hSession->cbk.set_timer					= nop_void;
	hSession->cbk.print						= print;
	hSession->cbk.save						= save;
	hSession->cbk.load						= load;
	hSession->cbk.update_url				= nop_void;
	hSession->cbk.action					= default_action;
	hSession->cbk.reconnect_allowed			= reconnect_allowed;
	hSession->cbk.popup						= def_popup;
	hSession->cbk.ssl_message				= nop_void;

	#pragma GCC diagnostic pop

	lib3270_log_close(hSession);
	lib3270_trace_close(hSession);

}

static void session_init(H3270 *hSession, const char *model, const char *display_charset, const char *host_charset) {
	int f;

	memset(hSession,0,sizeof(H3270));
	lib3270_session_reset_callbacks(hSession);
	hSession->ssl.download_crl = 1;

	lib3270_set_charsets(hSession,display_charset,host_charset);

	// Set the defaults.
	hSession->extended  			=  1;
	hSession->typeahead				=  1;
	hSession->oerr_lock 			=  1;
	hSession->unlock_delay			=  1;
	hSession->icrnl 				=  1;
	hSession->onlcr					=  1;
	hSession->model_num				= -1;
	hSession->connection.state		= LIB3270_NOT_CONNECTED;
	hSession->connection.timeout	= 10;
	hSession->connection.retry		= 0;
	hSession->oia.program_message	= LIB3270_MESSAGE_DISCONNECTED;
	hSession->kybdlock 				= KL_NOT_CONNECTED;
	hSession->aid 					= AID_NO;
	hSession->reply_mode 			= SF_SRM_FIELD;
	hSession->linemode				= 1;
	hSession->tn3270e_submode		= E_NONE;
	hSession->scroll_top 			= -1;
	hSession->scroll_bottom			= -1;
	hSession->wraparound_mode 		= 1;
	hSession->saved_wraparound_mode	= 1;
	hSession->once_cset 			= -1;
	hSession->state					= LIB3270_ANSI_STATE_DATA;
	hSession->host_type				= LIB3270_HOSTTYPE_DEFAULT;
	hSession->colors				= 16;
	hSession->m3279					= 1;

	lib3270_set_unlock_delay(hSession,UNLOCK_MS);

	// CSD
	for(f=0; f<4; f++)
		hSession->csd[f] = hSession->saved_csd[f] = LIB3270_ANSI_CSD_US;

#ifdef _WIN32
	// Get defaults from registry.
	{
		lib3270_auto_cleanup(HKEY) hKey = 0;
		DWORD disp = 0;
		LSTATUS	rc = RegCreateKeyEx(
		                 HKEY_LOCAL_MACHINE,
		                 "Software\\" LIB3270_STRINGIZE_VALUE_OF(PRODUCT_NAME) "\\" PACKAGE_NAME,
		                 0,
		                 NULL,
		                 REG_OPTION_NON_VOLATILE,
		                 KEY_QUERY_VALUE|KEY_READ,
		                 NULL,
		                 &hKey,
		                 &disp);

		if(rc == ERROR_SUCCESS) {
			size_t property;

			// Load unsigned int properties.
			const LIB3270_UINT_PROPERTY * uiProps = lib3270_get_unsigned_properties_list();

			for(property = 0; uiProps[property].name; property++) {
				if(!(uiProps[property].set && uiProps[property].group == LIB3270_ACTION_GROUP_OFFLINE))
					continue;

				DWORD val = (DWORD) uiProps[property].default_value;
				DWORD cbData = sizeof(DWORD);
				DWORD dwRet = RegQueryValueEx(hKey, uiProps[property].name, NULL, NULL, (LPBYTE) &val, &cbData);

				if(dwRet == ERROR_SUCCESS) {
					debug("%s=%u",uiProps[property].name,(unsigned int) val);
					uiProps[property].set(hSession,(unsigned int) val);
				} else {
					uiProps[property].set(hSession,uiProps[property].default_value);
				}

			}

			// TODO: load other properties, except toggles (load then in initialize_toggles).

		}
	}
#endif // _WIN32

	// Initialize toggles
	initialize_toggles(hSession);

	lib3270_set_model_name(hSession,model);

	// Set an empty network context.
	set_network_context(hSession,NULL);

}

H3270 * lib3270_session_new(const char *model, int gui, const char *display_charset, const char *host_charset) {

	H3270 * hSession;

	debug("%s - gui=%s",__FUNCTION__,gui ? "Yes" : "No");

	hSession = lib3270_malloc(sizeof(H3270));

	session_init(hSession, model, display_charset, host_charset);

	lib3270_trace_close(hSession); // Initialize trace callbacks.
	lib3270_log_close(hSession); // Initialize log callbacks.

#ifdef _WIN32
	// Win32 mainloop already support gui.
	win32_mainloop_new(hSession);
#else
	if(!gui || setup_glib_mainloop(hSession)) {
		setup_default_mainloop(hSession);
	}
#endif // _WIN32

	if(screen_init(hSession)) {
		lib3270_free(hSession);
		return NULL;
	}

	debug("%s: Initializing KYBD",__FUNCTION__);
	lib3270_register_state_change(hSession,LIB3270_STATE_CONNECT,kybd_connect,NULL);
	lib3270_register_state_change(hSession,LIB3270_STATE_3270_MODE,kybd_in3270,NULL);

#if defined(X3270_ANSI)
	debug("%s: Initializing ANSI",__FUNCTION__);
	lib3270_register_state_change(hSession,LIB3270_STATE_3270_MODE,ansi_in3270,NULL);
#endif // X3270_ANSI

#if defined(X3270_FT)
	ft_init(hSession);
#endif

	lib3270_host_set_url(hSession,NULL);	// Set default URL (if available).

	debug("%s finished",__FUNCTION__);

	errno = 0;
	return hSession;
}

LIB3270_INTERNAL int check_online_session(const H3270 *hSession) {

	// Is the session valid?
	if(!hSession)
		return errno = EINVAL;

	// Is it connected?
	if((int) hSession->connection.state < (int)LIB3270_CONNECTED_INITIAL)
		return errno = ENOTCONN;

	return 0;
}

LIB3270_INTERNAL int check_offline_session(const H3270 *hSession) {

	// Is the session valid?
	if(!hSession)
		return errno = EINVAL;

	// Is it connected?
	if((int) hSession->connection.state >= (int)LIB3270_CONNECTED_INITIAL)
		return errno = EISCONN;

	return 0;
}

LIB3270_EXPORT void lib3270_session_set_userdata(H3270 *hSession, void *ptr) {
	hSession->user_data = ptr;
}

LIB3270_EXPORT void * lib3270_session_get_userdata(H3270 *hSession) {
	return hSession->user_data;
}

LIB3270_EXPORT void lib3270_session_set_id(H3270 *hSession, char id) {
	hSession->id = id;
}

LIB3270_EXPORT char lib3270_session_get_id(H3270 *hSession) {
	return hSession->id;
}

lib3270_session_callbacks * lib3270_get_session_callbacks(H3270 *hSession, const char *revision, unsigned short sz) {

	#define REQUIRED_REVISION "20261201"

	if(revision && strcasecmp(revision,REQUIRED_REVISION) < 0) {
		errno = EINVAL;
		lib3270_log_write(hSession,PACKAGE_NAME,"Invalid revision %s when setting callback table",revision);
		return NULL;
	}

	if(sz != sizeof(lib3270_session_callbacks)) {

		lib3270_log_write(hSession,PACKAGE_NAME,"Invalid callback table (sz=%u expected=%u)",sz,(unsigned int) sizeof(lib3270_session_callbacks));
		errno = EINVAL;
		return NULL;
	}

	return &hSession->cbk;
}


