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

///
/// @brief Implements the boolean properties.
///

#include <config.h>
#include <internals.h>
#include <string.h>
#include <lib3270.h>
#include <lib3270/properties.h>
#include <lib3270/keyboard.h>
#include <lib3270/selection.h>
#include <lib3270/ssl.h>
#include <private/trace.h>

int lib3270_is_starting(const H3270 *hSession) {
	return hSession->starting != 0;
}

LIB3270_EXPORT int lib3270_ssl_set_crl_download(H3270 *hSession, int enabled) {
	FAIL_IF_ONLINE(hSession);
	hSession->ssl.download_crl = (enabled ? 1 : 0);
	return 0;
}

LIB3270_EXPORT int lib3270_ssl_get_crl_download(const H3270 *hSession) {
	return hSession->ssl.download_crl;
}

const LIB3270_INT_PROPERTY * lib3270_get_boolean_properties_list(void) {

	static const LIB3270_INT_PROPERTY properties[] = {
		{
			.name = "ready",												//  Property name.
			.summary = N_( "Terminal is ready" ),
			.description = N_( "Yes when the status line is clear and you can type. No while the terminal is waiting, locked, or showing an error." ),
			.get = lib3270_is_ready,										//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "connected",											//  Property name.
			.summary = N_( "Connected to the host" ),
			.description = N_( "Yes after the host has accepted the connection. No while you are disconnected or still opening the connection." ),
			.get = lib3270_is_connected,									//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "secure",												//  Property name.
			.summary = N_( "Connection is secure" ),
			.description = N_( "Yes when the connection is protected and the host certificate checks out. No for an ordinary connection, or while security is still being checked." ),
			.get = lib3270_is_secure,										//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "tso",													//  Property name.
			.summary = N_( "Host is TSO" ),
			.description = N_( "Yes when this session is marked for TSO. The usual mainframe setting is also marked for TSO. You can change it only while disconnected." ),
			.get = lib3270_host_is_tso,											//  Get value.
			.set = lib3270_host_set_tso											//  Set value.
		},

		{
			.name = "as400",												//  Property name.
			.summary = N_( "Host is AS/400" ),
			.description = N_( "Yes when this session is set up for an IBM AS/400. On that host, a PF key also sends PA1. You can change it only while disconnected." ),
			.get = lib3270_host_is_as400,										//  Get value.
			.set = lib3270_host_set_as400										//  Set value.
		},

		{
			.name = "pconnected",											//  Property name.
			.summary = N_( "Connection is opening or open" ),
			.description = N_( "Yes from the moment a connection starts until it ends. This includes the time spent opening the connection and the time you are online." ),
			.get = lib3270_pconnected,										//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "half_connected",										//  Property name.
			.summary = N_( "Still opening the connection" ),
			.description = N_( "Yes only while the terminal is opening the connection or waiting for the host to accept it." ),
			.get = lib3270_half_connected,									//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "neither",												//  Property name.
			.summary = N_( "Connected, screen mode not chosen" ),
			.description = N_( "Yes when the host has answered but the session has not yet chosen a 3270 screen or a plain text screen." ),
			.get = lib3270_in_neither,										//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "ansi",													//  Property name.
			.summary = N_( "Plain text terminal" ),
			.description = N_( "Yes when the session is a simple text terminal instead of a 3270 screen." ),
			.get = lib3270_in_ansi,											//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "tn3270",												//  Property name.
			.summary = N_( "3270 screen session" ),
			.description = N_( "Yes when you are in a 3270 screen, including the system screen and the application screen." ),
			.get = lib3270_in_3270,											//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "sscp",													//  Property name.
			.summary = N_( "On the system screen" ),
			.description = N_( "Yes when you are on the system screen, before the application screen is shown." ),
			.get = lib3270_in_sscp,											//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "tn3270e",												//  Property name.
			.summary = N_( "On the application screen" ),
			.description = N_( "Yes when the session is on the full application screen of a TN3270E connection." ),
			.get = lib3270_in_tn3270e,										//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "e",													//  Property name.
			.summary = N_( "Using TN3270E" ),
			.description = N_( "Yes when the host is using the newer TN3270E connection, even if the application screen is not up yet." ),
			.get = lib3270_in_e,											//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "has_selection",										//  Property name.
			.summary = N_( "Text is highlighted" ),
			.description = N_( "Yes when part of the screen is highlighted so you can copy it." ),
			.get = lib3270_get_has_selection,								//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "can_paste_next",										//  Property name.
			.summary = N_( "Text left to paste" ),
			.description = N_( "Zero when the last paste finished. Any other number is how many characters are still waiting to be pasted." ),
			.get = lib3270_can_paste_next,									//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "starting",												//  Property name.
			.summary = N_( "Waiting for the first screen" ),
			.description = N_( "Yes after you connect, until the host sends the first screen." ),
			.get = lib3270_is_starting,										//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "formatted",											//  Property name.
			.summary = N_( "Screen has fields" ),
			.description = N_( "Yes when the screen is divided into fields. Some of those fields can be typed in, and some are locked." ),
			.get = lib3270_screen_is_formatted,									//  Get value.
			.set = NULL														//  Set value.
		},

		{
			.name = "oerrlock",												//  Property name.
			.summary = N_( "Lock the keyboard on a typing mistake" ),
			.description = N_( "When this is on, typing in a locked field or making a similar mistake locks the keyboard and shows a message on the status line. When it is off, the terminal only rings the bell." ),
			.get = lib3270_keyboard_get_lock_on_operator_error,						//  Get value.
			.set = lib3270_keyboard_set_lock_on_operator_error						//  Set value.
		},

		{
			.name = "numericlock",											//  Property name.
			.summary = N_( "Numbers-only fields accept numbers" ),
			.description = N_( "When this is on, a field marked for numbers accepts digits, a minus sign, and a decimal point. Any other character is treated as a typing mistake." ),
			.get = lib3270_keyboard_get_numeric_lock,								//  Get value.
			.set = lib3270_keyboard_set_numeric_lock									//  Set value.
		},

		{
			.name = "crl_download",												//  Property name.
			.summary = N_( "Download the list of cancelled certificates" ),
			.description = N_( "Yes asks the program to download the list of cancelled security certificates before trusting a secure connection. Change this only while disconnected." ),
			.get = lib3270_ssl_get_crl_download,								//  Get value.
			.set = lib3270_ssl_set_crl_download,								//  Set value.
#if defined(SSL_ENABLE_CRL_CHECK)
			.default_value = 1
#else
			.default_value = 0
#endif
		},

		{
			.name = NULL,
			.summary = NULL,
			.get = NULL,
			.set = NULL
		}

	};

	return properties;

}

int lib3270_set_boolean_property(H3270 *hSession, const char *name, int value, int seconds) {

	if(seconds) {
		lib3270_wait_for_ready(hSession, seconds);
	}

	size_t ix;
	const LIB3270_INT_PROPERTY * properties = lib3270_get_boolean_properties_list();
	for(ix = 0; properties[ix].name; ix++) {
		if(!strcasecmp(name,properties[ix].name)) {
			if(properties[ix].set) {
				trace_event(hSession,"%s %s\n",(value ? "Enabling" : "Disabling"),properties[ix].name);
				return properties[ix].set(hSession, value);
			} else {
				return errno = EPERM;
			}
		}

	}

	return errno = ENOENT;

}

