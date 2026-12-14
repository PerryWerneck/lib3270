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
#include <lib3270/defs.h>

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Pretend that a sequence of keys was entered at the keyboard.
///
/// "Pasting" means that the sequence came from the clipboard.  Returns are
/// ignored; newlines mean "move to beginning of next line"; tabs and formfeeds
/// become spaces.  Backslashes are not special, but ASCII ESC characters are
/// used to signify 3270 Graphic Escapes.
///
/// "Not pasting" means that the sequence is a login string specified in the
/// hosts file, or a parameter to the String action.  Returns are "move to
/// beginning of next line"; newlines mean "Enter AID" and the termination of
/// processing the string.  Backslashes are processed as in C.
///
/// @param input	String to input.
/// @param pasting	Non zero for pasting (See comments).
///
/// @return Pointer to the first unprocessed character or NULL if failed (set errno).
LIB3270_EXPORT const char * lib3270_emulate_input(H3270 *hSession, const char *input, int pasting);

#ifdef __cplusplus
}
#endif
