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

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Character attributes.
enum lib3270_attr {
	LIB3270_ATTR_COLOR_BACKGROUND		= 0x00000,

	LIB3270_ATTR_COLOR_BLUE				= 0x00001,
	LIB3270_ATTR_COLOR_RED				= 0x00002,
	LIB3270_ATTR_COLOR_PINK				= 0x00003,
	LIB3270_ATTR_COLOR_GREEN			= 0x00004,
	LIB3270_ATTR_COLOR_TURQUOISE		= 0x00005,
	LIB3270_ATTR_COLOR_YELLOW			= 0x00006,
	LIB3270_ATTR_COLOR_WHITE			= 0x00007,
	LIB3270_ATTR_COLOR_BLACK			= 0x00008,
	LIB3270_ATTR_COLOR_DARK_BLUE		= 0x00009,
	LIB3270_ATTR_COLOR_ORANGE			= 0x0000A,
	LIB3270_ATTR_COLOR_PURPLE			= 0x0000B,
	LIB3270_ATTR_COLOR_DARK_GREEN		= 0x0000C,
	LIB3270_ATTR_COLOR_DARK_TURQUOISE	= 0x0000D,
	LIB3270_ATTR_COLOR_MUSTARD			= 0x0000E,
	LIB3270_ATTR_COLOR_GRAY				= 0x0000F,

	LIB3270_ATTR_COLORS					= 0x000FF,

	LIB3270_ATTR_INVERT					= 0x00100,
	LIB3270_ATTR_SELECTED				= 0x00200,
	LIB3270_ATTR_MARKER					= 0x00400,
	LIB3270_ATTR_BACKGROUND_INTENSITY	= 0x00800,

	LIB3270_ATTR_FIELD					= 0x01000,
	LIB3270_ATTR_BLINK					= 0x02000,
	LIB3270_ATTR_UNDERLINE				= 0x04000,
	LIB3270_ATTR_INTENSIFY				= 0x08000,

	LIB3270_ATTR_MODIFIED				= 0x10000,
	LIB3270_ATTR_NUMERIC				= 0x20000,
	LIB3270_ATTR_PROTECTED				= 0x40000,

};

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
/// @brief Get attribute at the requested ADDR.
///
/// @param h		Session Handle.
/// @param baddr	Element address ((element_row*cols)+element_col)
///
/// @return Attribute of the required address or -1 if failed.
///
// LIB3270_EXPORT LIB3270_ATTR lib3270_get_attribute_at_address(H3270 *hSession, unsigned int baddr);

///
/// @brief Load test pattern.
///
/// @param hSession	TN3270 Session handle.
///
/// @return 0 if Ok, non zero if not (sets errno)
/// @retval EINVAL Invalid session handle
/// @retval EISCONN Session is online
LIB3270_EXPORT int lib3270_screen_display_pattern(H3270 *hSession);

///
/// @brief Show the host charset table.
///
/// Replace the screen contents with hexadecimal row and column labels,
/// the EBCDIC glyphs from 0x40 through 0xFF, and the host charset name.
///
/// @param hSession	TN3270 Session handle.
///
/// @return 0 if Ok, non zero if not (sets errno)
/// @retval EINVAL Invalid session handle
/// @retval EISCONN Session is online
LIB3270_EXPORT int lib3270_screen_display_charset(H3270 *hSession);

/// @brief Find string inside the screen
/// @param hSession The TN3270 session.
/// @param text The text to search.
/// @return Address of text in the screen, negative value if not found or failed.
/// @retval -ENOENT String not found.
/// @retval -ENOTCONN Session is not connected.
LIB3270_EXPORT int lib3270_screen_find_string(H3270 *hSession, int bstart, int bend, const char *text);

/// @brief Enumerate buffer contents.
/// @param session The session handle.
/// @param charset The charset definitions.
/// @param bstart The starting buffer address.
/// @param bend The ending buffer address.
/// @param callback The callback to receive the contents (non-zero abort enumeration).
/// @param userdata User data for the callback.
/// @return 0 if ok, non-zero if error or aborted.
/// @retval EINVAL Invalid arguments.
LIB3270_EXPORT int lib3270_screen_enumerate_contents(H3270 *hSession, int bstart, int bend, int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata);

LIB3270_EXPORT int lib3270_screen_enumerate_char(H3270 *hSession, int bstart, int bend, int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata);

///
/// @brief Set field contents, jump to the next one.
///
/// Set the string inside the corrent field, jump to the next one.
///
/// @param hSession	Session handle.
/// @param text		String to input.
/// @param length	Length of the string (-1 for auto-detect).
///
/// @return address of the cursor, negative if failed.
///
/// @retval 0			No next field.
/// @retval -EPERM		The keyboard is locked.
/// @retval -ENOTCONN	Disconnected from host.
/// @retval -ENODATA		No field at the current cursor position.
/// @retval -ENOTSUP		The screen is not formatted.
///
LIB3270_EXPORT int lib3270_screen_set_field(H3270 *hSession, const char *text, int length);

/// @brief Converts row/col in a buffer address.
/// @param hSession	Session handle.
/// @param row Row inside the screen.
/// @param col Col inside the screen.
/// @return Current address or negative if invalid (sets errno).
/// @retval -EOVERFLOW	The coordinates are out of the screen.
LIB3270_EXPORT int lib3270_translate_to_address(const H3270 *hSession, unsigned int row, unsigned int col);

///
/// @brief Convert a buffer address to a screen row.
///
/// @a baddr counts cells from 0 at the top left of the current screen.
/// The returned row is counted from 0, so address 0 is row 0. Each row
/// holds as many cells as the screen is wide.
///
/// lib3270_cursor_get_position and lib3270_translate_to_address count that
/// same first row as 1. Add 1 before passing this result to them.
///
/// A negative address, or an address past the last cell, returns
/// -EOVERFLOW and sets @c errno to @c EOVERFLOW. The session does not
/// have to be connected.
///
/// @param hSession	Session handle.
/// @param baddr	Buffer address, from 0 through one less than the number of cells.
///
/// @return The row counted from 0, or a negative error code. 0 is the first row.
///
/// @retval -EOVERFLOW	@a baddr is outside the current screen.
///
/// @see lib3270_screen_addr_to_column
/// @see lib3270_translate_to_address
LIB3270_EXPORT int lib3270_screen_addr_to_row(const H3270 *hSession, int baddr);

///
/// @brief Convert a buffer address to a screen column.
///
/// @a baddr counts cells from 0 at the top left of the current screen.
/// The returned column is counted from 0, so address 0 is column 0.
/// The column goes back to 0 at the start of each row.
///
/// lib3270_cursor_get_position and lib3270_translate_to_address count that
/// same first column as 1. Add 1 before passing this result to them.
///
/// A negative address, or an address past the last cell, returns
/// -EOVERFLOW and sets @c errno to @c EOVERFLOW. The session does not
/// have to be connected.
///
/// @param hSession	Session handle.
/// @param baddr	Buffer address, from 0 through one less than the number of cells.
///
/// @return The column counted from 0, or a negative error code. 0 is the first column.
///
/// @retval -EOVERFLOW	@a baddr is outside the current screen.
///
/// @see lib3270_screen_addr_to_row
/// @see lib3270_translate_to_address
LIB3270_EXPORT int lib3270_screen_addr_to_column(const H3270 *hSession, int baddr);

///
/// @brief Check if the screen is formatted.
///
/// @param hSession	Session handle.
///
/// @return -1 when failed 1 if the session is formatted and 0 if not.
///
/// @retval -1	Failed (check errno for error code).
/// @retval  0	Screen is not formatted.
/// @retval  1	Screen is formatted.
LIB3270_EXPORT int lib3270_screen_is_formatted(const H3270 *hSession);


#ifdef __cplusplus
}
#endif
