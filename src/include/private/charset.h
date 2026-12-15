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
 
 #include <config.h>
 #include <lib3270/defs.h>

typedef enum {
	LIB3270_SYMBOL_BLANK,		///< @brief Character for blank attr.
	LIB3270_SYMBOL_FIELD_MARK,	///< @brief Character for field mark;
	LIB3270_SYMBOL_CONNECTED,
	LIB3270_SYMBOL_TN3270,	
	LIB3270_SYMBOL_TN3270E,
	LIB3270_SYMBOL_LU_LU,
	LIB3270_SYMBOL_SSCP_LU,
	LIB3270_SYMBOL_NVT,
	LIB3270_SYMBOL_UNBOUND,
	LIB3270_SYMBOL_ANSI,
	LIB3270_SYMBOL_TYPEAHEAD,
	LIB3270_SYMBOL_PRINTER,
	LIB3270_SYMBOL_SCRIPT_RUNNING,
	LIB3270_SYMBOL_SCRIPT_WAITING,

	LIB3270_SYMBOL_CUSTOM
} LIB3270_SYMBOL;


 /// @brief Set the ISO-8859-1 character set for the given session.
 /// @param hSession The session handle.
 /// @return 0 on success, error code on failure (sets errno).
 /// @retval EINVAL Unable to set iso-8859-1 charset.
 /// @retval EINVAL Invalid host charset.
LIB3270_INTERNAL int set_iso_8859_1_charset(H3270 *hSession, const char *host_charset);

 /// @brief Set the UTF-8 character set for the given session.
 /// @param hSession The session handle.
 /// @return 0 on success, error code on failure (sets errno).
 /// @retval EINVAL Unable to set iso-8859-1 charset.
 /// @retval EINVAL Invalid host charset.
 LIB3270_INTERNAL int set_utf_8_charset(H3270 *hSession, const char *host_charset);

 /// @brief Update charset tables.
/// @param hSession Session handle
/// @param display_charset The display charset (NULL for default).
/// @param host_charset The host charset (NULL for default).
/// @return 0 if ok, non zero if not.
/// @retval ENOENT Cant find display charset.
/// @retval EINVAL Invalid host charset.
 LIB3270_EXPORT int lib3270_set_charsets(H3270 *hSession, const char *display_charset, const char *host_charset);

