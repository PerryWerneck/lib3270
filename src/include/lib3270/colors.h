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

typedef enum {

	// Standard colors
	lib3270_color_neutral_black					= 0,
	lib3270_color_blue							= 1,
	lib3270_color_red							= 2,
	lib3270_color_pink							= 3,
	lib3270_color_green							= 4,
	lib3270_color_turquoise						= 5,
	lib3270_color_yellow						= 6,
	lib3270_color_neutral_white					= 7,
	lib3270_color_black							= 8,
	lib3270_color_deep_blue						= 9,
	lib3270_color_orange						= 10,
	lib3270_color_purple						= 11,
	lib3270_color_dark_green					= 12,
	lib3270_color_dark_turquoise				= 13,
	lib3270_color_grey							= 14,
	lib3270_color_white							= 15,

	// Intensity colors
	lib3270_color_intensity_neutral_black		= 16,
	lib3270_color_intensity_blue				= 17,
	lib3270_color_intensity_red					= 18,
	lib3270_color_intensity_pink				= 19,
	lib3270_color_intensity_green				= 20,
	lib3270_color_intensity_turquoise			= 21,
	lib3270_color_intensity_yellow				= 22,
	lib3270_color_intensity_neutral_white		= 23,
	lib3270_color_intensity_black				= 24,
	lib3270_color_intensity_deep_blue			= 25,
	lib3270_color_intensity_orange				= 26,
	lib3270_color_intensity_purple				= 27,
	lib3270_color_intensity_pale_green			= 28,
	lib3270_color_intensity_pale_turquoise		= 29,
	lib3270_color_intensity_grey				= 30,
	lib3270_color_intensity_white				= 31,

	// Misc
	lib3270_color_selected_background			= 32,
	lib3270_color_field_default					= 33,
	lib3270_color_field_intensified				= 34,
	lib3270_color_field_protected				= 35,
	lib3270_color_field_protected_intensified	= 36,

	/// @brief Length of the color table.
	lib3270_color_count							= 37

} lib3270_color;

__attribute__((always_inline)) inline lib3270_color lib3270_color_foreground(unsigned int attr) {
	// TODO: Check field, protected & intensified
	return (lib3270_color)	(attr & 0x0F);
}

__attribute__((always_inline)) inline lib3270_color lib3270_color_background(unsigned int attr) {
	// if(attr & LIB3270_ATTR_BACKGROUND_INTENSITY) {
	// 	return ((size_t) ((attr & 0xF0) >> 4)) + lib3270_color_intensity_neutral_black;
	// }
	return (lib3270_color) ((attr & 0xF0) >> 4);
}

