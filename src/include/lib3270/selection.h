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

///
/// @brief LIB3270 calls for managing selected area.
///
/// @author perry.werneck@gmail.com
///

#pragma once

typedef enum _lib3270_direction {
	LIB3270_DIR_UP,
	LIB3270_DIR_DOWN,
	LIB3270_DIR_LEFT,
	LIB3270_DIR_RIGHT,
	LIB3270_DIR_END,

	LIB3270_DIR_COUNT

} LIB3270_DIRECTION;


///
/// @brief Selection element
///
typedef struct _lib3270_selection_element {
	unsigned char chr;			///< @brief Element character.

	struct {
		unsigned short	visual;	///< @brief Element colors & visual state. @see LIB3270_ATTR
		unsigned char	field;	///< @brief Field attribute. @see LIB3270_FIELD_ATTRIBUTE
	} attribute;

} lib3270_selection_element;

///
/// @brief A rectangle with informations about the selected area.
///
typedef struct _lib3270_selection {
	/// @brief Cursor address.
	unsigned int cursor_address;

	/// @brief Clipboard rectangle.
	struct {
		unsigned int row;
		unsigned int col;
		unsigned int width;
		unsigned int height;
	} bounds;

	/// @brief Selection contents.
	lib3270_selection_element contents[1];

} lib3270_selection;

LIB3270_EXPORT int	  lib3270_unselect(H3270 *session);
LIB3270_EXPORT void	  lib3270_select_to(H3270 *session, int baddr);

///
/// @brief Select word at position.
///
/// @param hSession	Session handle.
/// @param baddr		position.
///
/// @return 0 if ok, non zero if failed
///
/// @retval 0		The word was selected.
/// @retval EINVAL	baddr is out of the screen.
/// @retval ENOTCONN	The terminal is offline.
///
 LIB3270_EXPORT int	  lib3270_select_word_at(H3270 *session, int baddr);

 LIB3270_EXPORT int	  lib3270_select_word(H3270 *session);
 LIB3270_EXPORT int	  lib3270_select_field_at(H3270 *session, int baddr);
 LIB3270_EXPORT int	  lib3270_select_field(H3270 *session);
 LIB3270_EXPORT int	  lib3270_select_all(H3270 *session);

///
/// @brief Get selection options.
///
/// @see lib3270_get_selection_as_text
///
typedef enum _LIB3270_SELECTION_OPTIONS {

	LIB3270_SELECTION_CUT				= 0x0001,		///< @brief Cut selected data (if available).
	LIB3270_SELECTION_ALL				= 0x0002,		///< @brief Get all data (the default is get only selected data).
//		LIB3270_SELECTION_UNPROTECTED_ONLY	= 0x0004,		///< @brief Get only unprotected contents.

} LIB3270_SELECTION_OPTIONS;

///
/// @brief "Paste" supplied string.
///
/// @param h		Session handle.
/// @param str	String to paste.
///
/// @see lib3270_paste_next.
///
/// @return 0 if suceeded, negative if fails, > 0 if there's more data.
///
/// @retval 0		The entire string was pasted.
/// @retval -EINVAL	Invalid argument.
/// @retval -EPERM	Keyboard is locked.
///
LIB3270_EXPORT int lib3270_paste_text(H3270 *hSession, const unsigned char *str);

///
/// @brief Paste remaining string.
///
/// @param hSession	Session handle.
///
/// @see lib3270_paste_text.
///
/// @return Non 0 if there's more to paste.
///
LIB3270_EXPORT int lib3270_paste_next(H3270 *hSession);

///
/// @brief Check if can paste next.
///
/// @param hSession	Session handle.
///
/// @see lib3270_paste_next.
///
/// @return Non 0 if there's more to paste.
///
LIB3270_EXPORT int lib3270_can_paste_next(const H3270 *hSession);

///
/// @brief Move selected box 1 char in the selected direction.
///
/// @param h		Session handle.
/// @param dir	Direction to move
///
/// @return 0 if the movement can be done, non zero if failed.
LIB3270_EXPORT int lib3270_move_selection(H3270 *h, LIB3270_DIRECTION dir);

///
/// @brief Move selected box.
///
/// @param h		Session handle.
/// @param from	Address of origin position inside the selected buffer.
/// @param to	Address of the new origin position.
///
/// @return The new origin position.
///
LIB3270_EXPORT int lib3270_move_selected_area(H3270 *h, int from, int to);

///
/// @brief Drag selected region.
///
/// Move or resize selected box according to the selection flags.
///
/// @param h			Session handle.
/// @param flag		Selection flag.
/// @param origin	Reference position (got from mouse button down or other move action).
/// @param baddr		New position.
///
/// @return The new reference position.
///
LIB3270_EXPORT int lib3270_drag_selection(H3270 *h, unsigned char flag, int origin, int baddr);

///
/// @brief Gets the selected range of characters in the screen
///
/// @param h		Session handle.
/// @param start	return location for start of selection, as a character offset.
/// @param end	return location for end of selection, as a character offset.
///
/// @return Non 0 if selection is non-empty
///
LIB3270_EXPORT int lib3270_get_selection_bounds(H3270 *hSession, int *start, int *end);

///
/// @brief Get the coordinates of a rectangle containing the selected region.
///
/// @param hSession	Session handle.
/// @param col		Pointer to last row.
/// @param row		Pointer to first row.
/// @param width		Pointer to first col.
/// @param height	Pointer to last col.
///
/// @return 0 if suceeds, error code if not (sets errno).
///
LIB3270_EXPORT int lib3270_get_selection_rectangle(H3270 *hSession, unsigned int *row, unsigned int *col, unsigned int *width, unsigned int *height);

///
/// @brief Create a new selection block.
///
/// @param hSession	Session handle.
/// @param cut		Non zero to clear selected contents.
/// @param all		Non zero to get entire terminal, zero to get only the selected rectangle.
///
/// @return NULL on error (sets errno), pointer to a rectangle containing the selected area (release it with lib3270_free).
///
LIB3270_EXPORT lib3270_selection * lib3270_selection_new(H3270 *hSession, int cut, int all);

LIB3270_EXPORT lib3270_selection * LIB3270_DEPRECATED(lib3270_get_selection(H3270 *hSession, int cut, int all));

///
/// @brief Get the length of the selection block.
///
/// @param selection	Selection block.
///
/// @return The length of the selection block.
///
LIB3270_EXPORT size_t lib3270_selection_get_length(const lib3270_selection *selection);

///
/// @brief Get bitmasked flag for the current selection.
///
/// Calculate flags to help drawing of the correct mouse pointer over a selection.
///
/// @param h		Session handle.
/// @param baddr	Position.
///
/// @return bitmask for mouse pointer.
LIB3270_EXPORT unsigned char lib3270_get_selection_flags(H3270 *h, int baddr);

///
/// @brief Get a string from required region.
///
/// @param h			Session handle.
/// @param start_pos	First char to get.
/// @param end_pos	Last char to get.
/// @param all		zero to get only selected chars.
///
/// @return String with selected region (release it with free()
///
LIB3270_EXPORT char * lib3270_get_region(H3270 *h, int start_pos, int end_pos, unsigned char all);


///
/// @brief Selects a range of characters in the screen.
///
/// @param h				Session handle.
/// @param start_offset	Start offset.
/// @param end_offset :	End offset.
///
LIB3270_EXPORT int lib3270_select_region(H3270 *h, int start, int end);

///
/// @brief Erase selected inputs.
///
/// @param hSession	Session handle.
///
LIB3270_EXPORT int lib3270_erase_selected(H3270 *hSession);

