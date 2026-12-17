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
#include <internals.h>
#include <string.h>
#include <lib3270.h>
#include <lib3270/properties.h>
#include <lib3270/keyboard.h>

const LIB3270_UINT_PROPERTY * lib3270_unsigned_property_get_by_name(const char *name) {
	size_t ix;
	const LIB3270_UINT_PROPERTY * list = lib3270_get_unsigned_properties_list();

	for(ix = 0; list[ix].name; ix++) {
		if(!strcasecmp(list[ix].name,name))
			return &list[ix];
	}

	errno = ENOENT;
	return NULL;
}

int lib3270_host_set_type_number(H3270 *hSession, unsigned int host_type) {
	FAIL_IF_ONLINE(hSession);
	hSession->host_type = host_type;
	return 0;
}

static unsigned int lib3270_host_get_type_number(const H3270 *hSession) {
	return (unsigned int) hSession->host_type;
}

LIB3270_EXPORT unsigned int lib3270_get_auto_reconnect(const H3270 *hSession) {
	return hSession->connection.retry;
}

LIB3270_EXPORT int lib3270_set_auto_reconnect(H3270 *hSession, unsigned int timer) {
	hSession->connection.retry = timer;
	return 0;
}

static unsigned int lib3270_get_kybdlock_as_int(const H3270 *hSession) {
	return (unsigned int) lib3270_get_keyboard_lock_state(hSession);
}

static unsigned int lib3270_get_auto_disconnect(const H3270 *hSession) {
	return hSession->connection.auto_disconnect;
}

static int lib3270_set_auto_disconnect(H3270 *hSession, unsigned int timer) {
	FAIL_IF_ONLINE(hSession);
	hSession->connection.auto_disconnect = timer;
	return 0;
}

const LIB3270_UINT_PROPERTY * lib3270_get_unsigned_properties_list(void) {

	static const LIB3270_UINT_PROPERTY properties[] = {

		{
			.name = "color_type",									// Property name.
			.default_value = 16,									// Default value for the property.
			.summary = N_( "How many colors the screen uses" ),
			.description = N_( "16 or 0 means a color screen with 16 colors. 8 means eight colors. 2 means black and white. The usual value is 16. Change this only while disconnected." ),
			.get = lib3270_get_color_type,							// Get value.
			.set = lib3270_set_color_type							// Set value.
		},

		{
			.name = "host_type",									// Property name.
			.default_value = (unsigned int) LIB3270_HOST_S390,
			.summary = N_( "Kind of host, as a number" ),
			.description = N_( "6 is an IBM mainframe, which is the usual setting. 2 is TSO, 1 is an IBM AS/400, and 0 is VM/CMS. Change this only while disconnected." ),
			.get = lib3270_host_get_type_number,					// Get value.
			.set = lib3270_host_set_type_number						// Set value.
		},

		{
			.name = "model_number",									// Property name.
			.icon = "video-display",								// Property Icon.
			.label = N_("Terminal model"),							// Property label.
			.summary = N_( "Screen size model" ),
			.description = N_( "Chooses the screen size. 2 is 24 rows by 80 columns, 3 is 32 by 80, 4 is 43 by 80, and 5 is 27 by 132. The usual value is 2. Change this only while disconnected." ),
			.min = 2,												// Minimum allowable value.
			.max = 5,												// Maximum allowable value.
			.default_value = 2,										// Default value for the property.
			.get = lib3270_get_model_number,						// Get value.
			.set = lib3270_set_model_number							// Set value.
		},

		{
			.name = "width",										//  Property name.
			.summary = N_( "Columns on the screen" ),
			.description = N_( "How many characters fit on one row of the screen you are looking at." ),
			.get = lib3270_screen_get_width,								//  Get value.
			.set = NULL												//  Set value.
		},

		{
			.name = "height",										//  Property name.
			.summary = N_( "Rows on the screen" ),
			.description = N_( "How many rows are on the screen you are looking at." ),
			.get = lib3270_screen_get_height,								//  Get value.
			.set = NULL												//  Set value.
		},

		{
			.name = "max_width",									//  Property name.
			.summary = N_( "Widest screen, in columns" ),
			.description = N_( "The largest number of columns this screen is set up to use." ),
			.get = lib3270_screen_get_max_width,							//  Get value.
			.set = NULL												//  Set value.
		},

		{
			.name = "max_height",									//  Property name.
			.summary = N_( "Tallest screen, in rows" ),
			.description = N_( "The largest number of rows this screen is set up to use." ),
			.get = lib3270_screen_get_max_height,							//  Get value.
			.set = NULL												//  Set value.
		},

		{
			.name = "length",										//  Property name.
			.summary = N_( "Character positions on the screen" ),
			.description = N_( "How many character positions the current screen has. This is the number of rows multiplied by the number of columns." ),
			.get = lib3270_screen_get_length,								//  Get value.
			.set = NULL												//  Set value.
		},

		{
			.name = "auto_reconnect",								// Property name.
			.default_value = 5000,									// Default value for the property.
			.summary = N_( "Wait before trying to connect again" ),
			.description = N_( "How long to wait, in thousandths of a second, before trying to connect again after a failure. 5000 means 5 seconds. Use 0 so it does not try again on its own." ),
			.get = lib3270_get_auto_reconnect,						// Get value.
			.set = lib3270_set_auto_reconnect						// Set value.
		},

		{
			.name = "unlock_delay",																				//  Property name.
#ifdef UNLOCK_MS
			.default_value = UNLOCK_MS,
#else
			.default_value = 350,
#endif // UNLOCK_MS
			.min = 0,
			.max = 1000000,
			.label = N_("Unlock delay"),
			.summary = N_( "Pause before the keyboard unlocks" ),
			.description = N_( "After you press Enter, Clear, PA, or PF, the keyboard stays locked until the host answers. This is how many thousandths of a second to keep it locked after the host says you can type. The usual value is 350. Use 0 to unlock as soon as the host allows it." ),
			.get = lib3270_get_unlock_delay,																	//  Get value.
			.set = lib3270_set_unlock_delay																		//  Set value.
		},

		{
			.name = "kybdlock",																					//  Property name.
			.summary = N_( "Why the keyboard is locked" ),
			.description = N_( "Zero means you can type. Any other number means the keyboard is locked. The status line shows the reason, such as a locked field, a numbers-only field, a full field, not connected, waiting for the host, or a key the host does not accept." ),
			.get = lib3270_get_kybdlock_as_int,																	//  Get value.
			.set = NULL																							//  Set value.
		},

		{
			.name = "auto_disconnect",																			//  Property name.
			.summary = N_( "Minutes to wait for the host" ),
			.description = N_( "How many minutes the connection will wait for the host to send something before giving up. Zero means it waits as long as it needs. Change this only while disconnected." ),
			.get = lib3270_get_auto_disconnect,																	//  Get value.
			.set = lib3270_set_auto_disconnect																	//  Set value.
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

int lib3270_set_uint_property(H3270 *hSession, const char *name, unsigned int value, int seconds) {
	size_t ix;
	const LIB3270_UINT_PROPERTY * properties;

	if(seconds)
		lib3270_wait_for_ready(hSession, seconds);

	// Check for INT Properties
	properties = lib3270_get_unsigned_properties_list();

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

LIB3270_EXPORT unsigned int lib3270_get_task_count(const H3270 *h) {
	return h->tasks;
}

