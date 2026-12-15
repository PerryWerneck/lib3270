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

		H3270 *hSession;
		const char *filename;

		/// @brief Initialize script.
		/// @return 0 if ok, error code if not.
		int (*initialize)(struct _lib3270_script *script);

		/// @brief Terminal is ready for inputs.
		/// @return 0 if ok, error code if not.
		int (*ready)(struct _lib3270_script *script);

		/// @brief Release script resources.
		/// @return 0 if ok, error code if not.
		int (*finalize)(struct _lib3270_script *script);

	} lib3270_script;

	LIB3270_EXPORT lib3270_script * lib3270_script_new(H3270 *hSession, const char *filename);
	LIB3270_EXPORT int lib3270_script_free(lib3270_script *script);

	LIB3270_EXPORT int lib3270_session_run_script(H3270 *hSession, const char *filename);

#ifdef __cplusplus
}
#endif
