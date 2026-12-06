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

#include <lib3270/defs.h>
#include <lib3270/colors.h>
#include <lib3270.h>
#include <private/log.h>

LIB3270_EXPORT lib3270_color lib3270_color_foreground(unsigned int attr) {

	if(attr & LIB3270_ATTR_INVERT) {
		return (lib3270_color) ((attr & 0xF0) >> 4);
	}

	if( (attr & (LIB3270_ATTR_FIELD|LIB3270_ATTR_PROTECTED|LIB3270_ATTR_INTENSIFY)) == (LIB3270_ATTR_FIELD|LIB3270_ATTR_PROTECTED|LIB3270_ATTR_INTENSIFY) ) {
		return lib3270_color_field_protected_intensified;
	}

	if( (attr & (LIB3270_ATTR_FIELD|LIB3270_ATTR_PROTECTED)) == (LIB3270_ATTR_FIELD|LIB3270_ATTR_PROTECTED) ) {
		return lib3270_color_field_protected;
	}

	if(attr & (LIB3270_ATTR_FIELD)) {
		return lib3270_color_field_default;
	}

	return (lib3270_color) (attr & 0x0F);
}

LIB3270_EXPORT lib3270_color lib3270_color_background(unsigned int attr) {

	if(attr & (LIB3270_ATTR_SELECTED)) {
		return lib3270_color_selected_background;
	}

	if(attr & LIB3270_ATTR_INVERT) {
		return (lib3270_color) (attr & 0x0F);
	}

	size_t color = (size_t) ((attr & 0xF0) >> 4); 

	if(attr & LIB3270_ATTR_BACKGROUND_INTENSITY) {
		debug("%s","aaaaaaaaaaaaa");
		return color + lib3270_color_intensity_neutral_black;
	}

	return color;
}
