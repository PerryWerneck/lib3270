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

#ifdef __cplusplus
extern "C"
{
#endif

	typedef struct _lib3270_script {

		const char *name;

		/// @brief Terminal is ready for inputs.
		int (*run)(H3270 *hSession, struct _lib3270_script *script);

		/// @brief Release script resources.
		int (*finalize)(H3270 *hSession, struct _lib3270_script *script);


	} lib3270_script;

	LIB3270_EXPORT int lib3270_script_run(H3270 *hSession, const char *script_name);

	LIB3270_EXPORT int lib3270_script_finalize(H3270 *hSession, int status);

	LIB3270_EXPORT int lib3270_script_is_running(const H3270 *hSession);

#ifdef __cplusplus
}
#endif
