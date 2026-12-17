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
#include <stdlib.h>
#include <internals.h>
#include <string.h>
#include <lib3270.h>
#include <lib3270/properties.h>
#include <private/log.h>
#include <lib3270/ssl.h>
#include <lib3270/trace.h>
#include <lib3270/memory.h>
#include <lib3270/session.h>
#include <lib3270/host.h>
#include <lib3270/version.h>

#include <uriparser/Uri.h>

LIB3270_EXPORT const char * lib3270_get_termtype(const H3270 *hSession) {
	return hSession->termtype;
}

LIB3270_EXPORT const char * lib3270_get_termname(const H3270 *hSession) {
	return hSession->termname;
}

static const char * get_version(const H3270 GNUC_UNUSED(*hSession)) {
	return lib3270_get_version();
}

static const char * get_revision(const H3270 GNUC_UNUSED(*hSession)) {
	return lib3270_get_rpq_revision();
}

static int log_open(H3270 *hSession, const char *filename) {
	return lib3270_log_open_file(hSession,filename,86400);
}

LIB3270_EXPORT const LIB3270_STRING_PROPERTY * lib3270_get_string_properties_list(void) {

	static const LIB3270_STRING_PROPERTY properties[] = {

		{
			.name = "associated_lu",												//  Property name.
			.summary = N_( "Name the host gave this session" ),
			.description = N_( "The name the host assigned to this session. It stays empty until you are connected and the host has given you one." ),
			.get = lib3270_get_associated_luname,									//  Get value.
			.set = NULL																//  Set value.
		},

		{
			.name = "url",															// Property name.
#ifdef LIB3270_DEFAULT_HOST
			.default_value = LIB3270_STRINGIZE_VALUE_OF(LIB3270_DEFAULT_HOST),		// Default value.
#endif // LIB3270_DEFAULT_HOST
			.icon = "network-server",												// Property icon.
			.summary = N_( "Address of the host" ),
			.description = N_( "The address used to reach the host, such as tn3270://host:23, or tn3270s://host:23 for a secure connection. If none is saved, reading this shows the built-in default address. You can change it only while disconnected." ),
			.get = lib3270_host_get_url,													// Get value.
			.set = lib3270_host_set_url													// Set value.
		},

		{
			.name = "model_name",													// Property name.
			.summary = N_( "Name of the screen model" ),
			.description = N_( "The model name that goes with the screen size, such as 3279-2 for a color screen or 3278-2 for black and white. An E at the end means the screen can use extra features. You can change it only while disconnected, using a model from 2 to 5, written as 2, 3279-2, or 3278-2." ),
			.get = lib3270_get_model_name,											// Get value.
			.set = lib3270_set_model_name											// Set value.
		},

		{
			.name = "host_type_name",												// Property name.
			.summary = N_( "Kind of host" ),
			.description = N_( "The kind of host, written as a name: S390 for a mainframe, TSO, AS400, or VM/CMS. You can change it only while disconnected." ),
			.get = lib3270_host_get_type_name,										// Get value.
			.set = lib3270_host_set_type_by_name									// Set value.
		},

		{
			.name = "termtype",														//  Property name.
			.summary = N_( "Terminal type told to the host" ),
			.description = N_( "The terminal name the host was given. If a terminal name is set, that name is used. A screen larger than the model is called IBM-DYNAMIC. Otherwise this is the full model name, such as IBM-3279-2." ),
			.get = lib3270_get_termtype,											//  Get value.
			.set = NULL																//  Set value.
		},

		{
			.name = "termname",														//  Property name.
			.summary = N_( "Terminal name for this session" ),
			.description = N_( "A terminal name saved for this session. When it is filled in, that is the name the host is told. When it is empty, the name comes from the screen model. You can only look this up." ),
			.get = lib3270_get_termname,											//  Get value.
			.set = NULL																//  Set value.
		},

		{
			.name = "host_charset",													// Property name.
			.default_value = "bracket",												// Default charset.
			.summary = N_( "Character set used with the host" ),
			.description = N_( "How letters and symbols are translated for the host. The usual value is bracket. The program also knows us and cp500." ),
			.get = lib3270_get_host_charset,										// Get value.
			.set = lib3270_set_host_charset											// Set value.
		},

		{
			.name = "display_charset",								//  Property name.
			.summary = N_( "Character set used on your screen" ),
			.description = N_( "The character set used to draw the screen on your computer. You can only look this up." ),
			.get = lib3270_get_display_charset,						//  Get value.
			.set = NULL												//  Set value.
		},

		{
			.name = "version",										//  Property name.
			.summary = N_( "Version of this program" ),
			.description = N_( "The version number of the terminal library. It is the same for every session. You can only look this up." ),
			.get = get_version,										//  Get value.
			.set = NULL												//  Set value.
		},

		{
			.name = "revision",										// Property name.
			.summary = N_( "Revision told to the host" ),
			.description = N_( "The revision the terminal reports when the host asks what software is connected. You can only look this up." ),
			.get = get_revision,									// Get value.
			.set = NULL												// Set value.
		},

		/*
		{
			.name = "crl_preferred_protocol",									// Property name.
			.group = LIB3270_ACTION_GROUP_OFFLINE,								// Property group.
			.summary = N_( "Preferred protocol for CRL download" ),			// Property description.
			.get = lib3270_crl_get_preferred_protocol,							// Get value.
			.set = lib3270_crl_set_preferred_protocol,							// Set value.
		},
		*/

		{
			.name = "default_host",												// Property name.
			.summary = N_( "Built-in host address" ),
			.description = N_( "The host address this program uses when you have not chosen one. You can only look this up." ),
			.get = lib3270_get_default_host,									// Get value.
			.set = NULL															// Set value.
		},

		{
			.name = "sslmessage",												//  Property name.
			.summary = N_( "Short security message" ),
			.description = N_( "A short sentence about the security of the connection. If there is nothing more specific, it says the connection is insecure." ),
			.get = lib3270_get_ssl_state_message,								//  Get value.
			.set = NULL															//  Set value.
		},

		{
			.name = "ssldescription",											//  Property name.
			.summary = N_( "Longer security message" ),
			.description = N_( "A longer explanation of the security of the connection. It is empty when there is nothing extra to say." ),
			.get = lib3270_get_ssl_state_description,							//  Get value.
			.set = NULL															//  Set value.
		},

		{
			.name = "oversize",														//  Property name.
			.summary = N_( "Screen larger than the model" ),
			.description = N_( "A size written as columns times rows, such as 132x43, when you want a screen bigger than the chosen model. It must be at least as wide and as tall as that model, and small enough for the program to show. Change this only while disconnected, and only when the screen allows a larger size." ),
			.get = lib3270_get_oversize,											//  Get value.
			.set = lib3270_set_oversize												//  Set value.
		},

		{
			.name = "tracefile",													//  Property name.
			.summary = N_( "File for a detailed trace" ),
			.description = N_( "The file where a detailed record of the session is written. Setting this name starts that record." ),
			.get = lib3270_trace_get_filename,										//  Get value.
			.set = lib3270_trace_open_file											//  Set value.
		},

		{
			.name = "logfile",														//  Property name.
			.summary = N_( "File for the session log" ),
			.description = N_( "The file where session messages are written. Setting this name starts the log. If that file is already more than a day old, it is replaced." ),
			.get = lib3270_log_get_filename,										//  Get value.
			.set = log_open															//  Set value.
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

int lib3270_set_string_property(H3270 *hSession, const char *name, const char * value, int seconds) {
	size_t ix;

	if(seconds) {
		lib3270_wait_for_ready(hSession, seconds);
	}

	//
	// Check for string property
	//
	{
		const LIB3270_STRING_PROPERTY * properties = lib3270_get_string_properties_list();
		for(ix = 0; properties[ix].name; ix++) {
			if(!strcasecmp(name,properties[ix].name)) {
				if(properties[ix].set) {
					return properties[ix].set(hSession, value);
				} else {
					return errno = EPERM;
				}
			}

		}
	}

	//
	// Check for signed int property
	//
	{
		const LIB3270_INT_PROPERTY * properties = lib3270_get_int_properties_list();
		for(ix = 0; properties[ix].name; ix++) {
			if(!strcasecmp(name,properties[ix].name)) {
				if(properties[ix].set) {
					return properties[ix].set(hSession, atoi(value));
				} else {
					return errno = EPERM;
				}
			}

		}
	}

	//
	// Check for unsigned int property
	//
	{
		const LIB3270_UINT_PROPERTY * properties = lib3270_get_unsigned_properties_list();
		for(ix = 0; properties[ix].name; ix++) {
			if(!strcasecmp(name,properties[ix].name)) {
				if(properties[ix].set) {
					return properties[ix].set(hSession, strtoul(value,NULL,0));
				} else {
					return errno = EPERM;
				}
			}

		}
	}

	//
	// Check for boolean property
	//
	{
		const LIB3270_INT_PROPERTY * properties = lib3270_get_int_properties_list();
		for(ix = 0; properties[ix].name; ix++) {
			if(!strcasecmp(name,properties[ix].name)) {
				if(properties[ix].set) {
					return properties[ix].set(hSession, atoi(value));
				} else {
					return errno = EPERM;
				}
			}

		}
	}

	return errno = ENOENT;

}

LIB3270_EXPORT int lib3270_set_lunames(H3270 *hSession, const char *lunames) {
	FAIL_IF_ONLINE(hSession);

	if(hSession->lu.names) {
		lib3270_free(hSession->lu.names);
		hSession->lu.names = NULL;
	}

	// Do I have lunames to set? If not just return.
	if(!lunames)
		return 0;

	//
	// Count the commas in the LU names.  That plus one is the
	// number of LUs to try.
	//
	char *comma;
	char *lu;
	int n_lus = 1;

	lu = (char *) lunames;
	while ((comma = strchr(lu, ',')) != CN) {
		n_lus++;
		lu++;
	}

	//
	// Allocate enough memory to construct an argv[] array for
	// the LUs.
	//
	Replace(hSession->lu.names,(char **)lib3270_malloc((n_lus+1) * sizeof(char *) + strlen(lunames) + 1));

	// Copy each LU into the array.
	lu = (char *)(hSession->lu.names + n_lus + 1);
	(void) strcpy(lu, lunames);

	size_t i = 0;
	do {
		hSession->lu.names[i++] = lu;
		comma = strchr(lu, ',');
		if (comma != CN) {
			*comma = '\0';
			lu = comma + 1;
		}
	} while (comma != CN);

	hSession->lu.names[i]	= CN;

	return 0;
}

LIB3270_EXPORT const char ** lib3270_get_lunames(H3270 *hSession) {
	return (const char **) hSession->lu.names;
}

LIB3270_EXPORT char * lib3270_get_server_name(const H3270 *hSession) {

	if(hSession->connection.url && *hSession->connection.url) {

		UriUriA uri;
		const char * errorPos;
		if(uriParseSingleUriA(&uri, hSession->connection.url, &errorPos) != URI_SUCCESS) {
			errno = EINVAL;
			return NULL;	
		}
	
		size_t szhost = (uri.hostText.afterLast-uri.hostText.first);
		if(!szhost) {
			uriFreeUriMembersA(&uri);
			errno = EINVAL;
			return NULL;	
		}

		char hostname[szhost+2];
		strncpy(hostname,uri.hostText.first,szhost);
		hostname[szhost] = 0;

		uriFreeUriMembersA(&uri);

		return lib3270_strdup(hostname);
		
	}

	errno = ENODATA;
	return NULL;
}
