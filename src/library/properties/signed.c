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

/**
 * @brief Signed int properties.
 */

#include <config.h>
#include <internals.h>
#include <string.h>
#include <lib3270/properties.h>
#include <lib3270/keyboard.h>
#include <lib3270/oia.h>
#include <lib3270/cursor.h>

LIB3270_EXPORT const char * lib3270_get_connection_state_as_string(const H3270 *hSession) {

	static const char * values[] = {
		N_("Disconnected"),
		N_("Connecting to host"),
		N_("Connection pending"),
		N_("Connected, no mode yet"),
		N_("Connected in NVT ANSI mode"),
		N_("Connected in old-style 3270 mode"),
		N_("Connected in TN3270E mode, no negotiated"),
		N_("Connected in TN3270E mode, NVT mode"),
		N_("Connected in TN3270E mode, SSCP-LU mode"),
		N_("Connected in TN3270E mode, 3270 mode")
	};

	size_t value = (size_t) lib3270_get_connection_state(hSession);
	if(value < (sizeof(value)/sizeof(values[0]))) {
		return dgettext(GETTEXT_PACKAGE,values[value]);
	}

	return _( "Unknown" );

}

LIB3270_EXPORT const char * lib3270_get_program_message_as_string(const H3270 *hSession) {

	// HTML Entities: &#10060; or &#x274C;

	static const  char *messages[] = {
			"",
			N_( "X System" ),
			N_( "X Wait" ),
			N_( "X Connected" ),
			N_( "X Not Connected" ),
			N_( "X" ),
			N_( "X -f" ),
			N_( "X Protected" ),
			N_( "X Numeric" ),
			N_( "X Overflow" ),
			N_( "X Inhibit" ),
			N_( "X" ),
			N_( "X" ),
			N_( "X Resolving" ),
			N_( "X Connecting" )
	};

	if(hSession->oia.program_message > (sizeof(messages)/sizeof(messages[0]))) {
		return _("Unknown");
	}

	// Does the charset overrides?
	if(hSession->charset.program_message) {
		return dgettext(GETTEXT_PACKAGE,hSession->charset.program_message(hSession->oia.program_message));
	} 
	
	// Return the default message.
	return dgettext(GETTEXT_PACKAGE,messages[hSession->oia.program_message]);
	
}

LIB3270_EXPORT const char * lib3270_get_ssl_state_as_string(const H3270 * hSession) {

	static const char * values[] = {
		N_("No secure connection"),
		N_("Connection secure with CA check"),
		N_("Connection secure, no CA, self-signed or expired CRL"),
		N_("Negotiating SSL"),
		N_("Verifying SSL (Getting CRL)"),
		N_("Undefined")
	};

	if(hSession->ssl.state < (sizeof(values)/sizeof(values[0]))) {
		return dgettext(GETTEXT_PACKAGE,values[hSession->ssl.state]);
	}

	return _( "Unknown" );
}

static int lib3270_get_connection_state_as_int(const H3270 *hSession) {
	return (int) lib3270_get_connection_state(hSession);
}

static int lib3270_get_ssl_state_as_int(const H3270 * hSession) {
	return (int) lib3270_get_ssl_state(hSession);
}

static int lib3270_get_program_message_as_int(const H3270 *hSession) {
	return (int) lib3270_get_program_message(hSession);
}

const LIB3270_INT_PROPERTY * lib3270_get_int_properties_list(void) {

	static const LIB3270_INT_PROPERTY properties[] = {

		{
			.name = "cstate",									//  Property name.
			.summary = N_( "Where the connection is" ),
			.description = N_( "A number for the connection. 0 is disconnected. 1 and 2 mean it is still opening. 3 means connected, with no screen mode yet. 4 is a plain text screen. 5 is an older 3270 screen. From 6 on, the host is using TN3270E: 6 is not finished agreeing, 7 is plain text, 8 is the system screen, and 9 is the application screen." ),
			.get = lib3270_get_connection_state_as_int,			//  Get value.
			.set = NULL,										//  Set value.
			.status = lib3270_get_connection_state_as_string
		},

		{
			.name = "cursor_address",								// Property name.
			.summary = N_( "Cursor position on the screen" ),
			.description = N_( "The cursor counted from the first character on the screen. The first position is 0. You can move the cursor by changing this while you are connected. Moving it clears the highlight unless you have chosen to keep the selection." ),
			.get = lib3270_cursor_get_address,						// Get value.
			.set = lib3270_cursor_set_address,						// Set value.
			.status = NULL
		},

		{
			.name = "program_message",									//  Property name.
			.summary = N_( "Message on the status line" ),
			.description = N_( "A number for the message on the status line. 0 means the line is clear. Other values are the X messages shown when the keyboard is locked, such as X System, X Wait, X Connected, X Not Connected, X Protected, X Numeric, X Overflow, X Inhibit, X Resolving, and X Connecting." ),
			.get = lib3270_get_program_message_as_int,					//  Get value.
			.set = NULL,												//  Set value.
			.status = lib3270_get_program_message_as_string
		},

		{
			.name = "ssl_state",										//  Property name.
			.summary = N_( "How secure the connection is" ),
			.description = N_( "A number for the security of the connection. 0 is not secure. 1 is secure and the certificate checks out. 2 is secure, but the certificate is self-signed or the list of cancelled certificates is out of date. 3 means security is still being agreed. 4 means that list is being checked. 5 means the state is not known yet." ),
			.get = lib3270_get_ssl_state_as_int,						//  Get value.
			.set = NULL,												//  Set value.
			.status = lib3270_get_ssl_state_as_string
		},

		{
			.name = NULL,
			.summary = NULL,
			.get = NULL,
			.set = NULL,										//  Set value.
			.status = NULL
		}
	};

	return properties;
}


int lib3270_get_int_property(H3270 *hSession, const char *name, int seconds) {
	size_t ix;
	const LIB3270_INT_PROPERTY * properties;

	if(seconds) {
		lib3270_wait_for_ready(hSession, seconds);
	}

	// Check for boolean properties
	properties = lib3270_get_boolean_properties_list();
	for(ix = 0; properties[ix].name; ix++) {
		if(!strcasecmp(name,properties[ix].name)) {
			if(properties[ix].get) {
				return properties[ix].get(hSession);
			} else {
				errno = EPERM;
				return -1;
			}
		}


	}

	// Check for int properties
	properties = lib3270_get_int_properties_list();
	for(ix = 0; properties[ix].name; ix++) {
		if(!strcasecmp(name,properties[ix].name)) {
			if(properties[ix].get) {
				return properties[ix].get(hSession);
			} else {
				errno = EPERM;
				return -1;
			}
		}


	}

	errno = ENOENT;
	return -1;
}

int lib3270_set_int_property(H3270 *hSession, const char *name, int value, int seconds) {
	size_t ix;
	const LIB3270_INT_PROPERTY * properties;

	if(seconds)
		lib3270_wait_for_ready(hSession, seconds);

	// Check for INT Properties
	properties = lib3270_get_int_properties_list();
	for(ix = 0; properties[ix].name; ix++) {
		if(!strcasecmp(name,properties[ix].name)) {
			if(properties[ix].set)
				return properties[ix].set(hSession, value);
			else
				return errno = EPERM;
		}

	}

	// Check for boolean properties
	properties = lib3270_get_boolean_properties_list();
	for(ix = 0; properties[ix].name; ix++) {
		if(!strcasecmp(name,properties[ix].name)) {
			if(properties[ix].set)
				return properties[ix].set(hSession, value);
			else
				return errno = EPERM;
		}

	}

	return errno = ENOENT;

}

