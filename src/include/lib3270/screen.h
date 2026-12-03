/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright (C) 2026 Perry Werneck <perry.werneck@gmail.com>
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
#include <lib3270.h>	// for LIB3270_DIRECTION

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _lib3270_screen_contents {
	unsigned short baddr;
	unsigned short row;
	unsigned short col;
	unsigned short length;
	unsigned char fa;
	unsigned int attr;
	const char *asc;
} lib3270_screen_contents;

/// Display screen contents.
/// @param hSession The TN3270 Session.
LIB3270_EXPORT int lib3270_screen_display(H3270 *hSession);

/// Get current screen size.
///
/// Get the size of the terminal in rows/cols; this value can differ from
/// the model if there's an active "altscreen" with diferent size.
///
/// @param h	Handle of the desired session.
/// @param r Pointer to screen rows.
/// @param c Pointer to screen columns.
LIB3270_EXPORT void lib3270_screen_get_size(const H3270 *h, unsigned int *r, unsigned int *c);

/// Get current screen width in columns.
///
/// @param h	Handle of the desired session.
///
/// @return screen width.
LIB3270_EXPORT unsigned int lib3270_screen_get_width(const H3270 *h);

LIB3270_EXPORT unsigned int lib3270_screen_get_max_width(const H3270 *h);

///
/// Get current screen width in rows.
///
/// @param h	Handle of the desired session.
///
/// @return screen rows.
LIB3270_EXPORT unsigned int lib3270_screen_get_height(const H3270 *h);

LIB3270_EXPORT unsigned int lib3270_screen_get_max_height(const H3270 *h);

LIB3270_EXPORT unsigned int lib3270_screen_get_length(const H3270 *h);

///
/// @brief Load test pattern.
///
/// @param hSession	TN3270 Session handle.
///
/// @return 0 if Ok, non zero if not (sets errno)
/// @retval EINVAL Invalid session handle
/// @retval EISCONN Session is online
LIB3270_EXPORT int lib3270_screen_load_pattern(H3270 *hSession);

#ifdef __cplusplus
}
#endif
