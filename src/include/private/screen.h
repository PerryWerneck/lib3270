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

#include <lib3270/screen.h>
#include <lib3270/oia.h>
#include <lib3270.h>

#define GR_BLINK		0x01
#define GR_REVERSE		0x02
#define GR_UNDERLINE	0x04
#define GR_INTENSIFY	0x08

typedef struct _lib3270_charset_context LIB3270_CHARSET_CONTEXT;

typedef struct _lib3270_charset {

	char					* host;			///< @brief Host charset name
	char					* display;		///< @brief Display charset name
	unsigned long			  cgcsgid;		///< @brief CGCSGID code
	const char 				**symbols;		///< @brief Symbols.

 	LIB3270_CHARSET_CONTEXT * context;	///< @brief Charset context.

	const unsigned char (*asc2ebc)(const LIB3270_CHARSET_CONTEXT *context, const char **asc);
	const char * (*ebc2asc)(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc);
	const char * (*ebc2cg)(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc);

	// Get program message.
	const char * (*program_message)(const LIB3270_MESSAGE id);

	// Convert linedraw chars
	const char * (*ebc2ld)(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc);

	// FIXME: Is this really necessary?
	const char * (*ebc2uc)(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc);
	
	void (*finalize)(H3270 *session, LIB3270_CHARSET_CONTEXT * context);

} lib3270_charset;

/// @brief Display what's in the buffer.
/// @param session The session handle.
/// @param bstart The starting buffer address.
/// @param bend The ending buffer address.
LIB3270_INTERNAL void screen_update(H3270 *session, int bstart, int bend);

LIB3270_INTERNAL void status_connecting(H3270 *session);
LIB3270_INTERNAL void status_resolving(H3270 *session);

/// @brief Enumerate buffer contents.
/// @param session The session handle.
/// @param charset The charset definitions.
/// @param bstart The starting buffer address.
/// @param bend The ending buffer address.
/// @param callback The callback to receive the contents (non-zero abort enumeration).
/// @param userdata User data for the callback.
/// @return 0 if ok, non-zero if error or aborted.
/// @retval EINVAL Invalid arguments.
LIB3270_INTERNAL int screen_enumerate_contents(H3270 *hSession, const lib3270_charset *charset, int bstart, int bend, int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata);

/// @brief Enumerate buffer characters.
/// @param session The session handle.
/// @param charset The charset definitions.
/// @param bstart The starting buffer address.
/// @param bend The ending buffer address.
/// @param callback The callback to receive the contents (non-zero abort enumeration).
/// @param userdata User data for the callback.
/// @return 0 if ok, non-zero if error or aborted.
/// @retval EINVAL Invalid arguments.
LIB3270_INTERNAL int screen_enumerate_chars(H3270 *hSession, const lib3270_charset *charset, int bstart, int bend, int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata);

/// @brief Find the buffer address of the field attribute for a given buffer address without checking for terminal state.
/// @param hSession	Session handle.
/// @param addr		Buffer address of the field.
/// @return field address (can be -1)
LIB3270_INTERNAL int field_addr(const H3270 *hSession, int baddr);

/// Initialize the screen.
/// @return 0 if ok, non zero if not
LIB3270_INTERNAL int screen_init(H3270 *session);
LIB3270_INTERNAL void set_viewsize(H3270 *session, unsigned int rows, unsigned int cols);

/// @brief Notify UI about changed region.
/// @param hSession The TN3270 Session.
/// @param from First modified address.
/// @param to Last modified address.
LIB3270_INTERNAL void screen_changed(H3270 *hSession, int from, int to);

