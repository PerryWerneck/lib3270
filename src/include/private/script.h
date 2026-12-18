/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright (C) 2026 Banco do Brasil S.A.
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
#include <lib3270/script.h>

#ifdef __cplusplus
extern "C"
{
#endif

	/// @brief Build runner for internal script runner.
	/// @param hSession The associated session
	/// @param name The script name
	/// @return Script runner, NULL if failed (set errno).
	LIB3270_INTERNAL lib3270_script * script_action_new(H3270 *hSession, const char *name);


#ifdef __cplusplus
}
#endif
