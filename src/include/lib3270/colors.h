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

typedef enum {

	// Standard colors
	lib3270_color_neutral_black,
	lib3270_color_blue,
	lib3270_color_red,
	lib3270_color_pink,
	lib3270_color_green,
	lib3270_color_turquoise,
	lib3270_color_yellow,
	lib3270_color_neutral_white,
	lib3270_color_black,
	lib3270_color_deep_blue,
	lib3270_color_orange,
	lib3270_color_purple,
	lib3270_color_dark_green,
	lib3270_color_dark_turquoise,
	lib3270_color_grey,
	lib3270_color_white,

	// Intensity colors
	lib3270_color_intensity_neutral_black,
	lib3270_color_intensity_blue,
	lib3270_color_intensity_red,
	lib3270_color_intensity_pink,
	lib3270_color_intensity_green,
	lib3270_color_intensity_turquoise,
	lib3270_color_intensity_yellow,
	lib3270_color_intensity_neutral_white,
	lib3270_color_intensity_black,
	lib3270_color_intensity_deep_blue,
	lib3270_color_intensity_orange,
	lib3270_color_intensity_purple,
	lib3270_color_intensity_pale_green,
	lib3270_color_intensity_pale_turquoise,
	lib3270_color_intensity_grey,
	lib3270_color_intensity_white,

	// Fields
	lib3270_color_field_default,
	lib3270_color_field_intensified,
	lib3270_color_field_protected,
	lib3270_color_field_protected_intensified,

	// OIA
	lib3270_color_program_message,

	// Selection
	lib3270_color_selected_background,

	/// @brief Length of the color table.
	lib3270_color_count

} lib3270_color;

LIB3270_EXPORT lib3270_color lib3270_color_foreground(unsigned int attr);
LIB3270_EXPORT lib3270_color lib3270_color_background(unsigned int attr);

#ifdef __cplusplus
}
#endif
