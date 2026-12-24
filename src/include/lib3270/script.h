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
#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

	typedef struct _lib3270_script {

		H3270 *hSession;
		const char *name;
		void *iterator;
		void *waiting;

		struct {
			unsigned int len;
			char **str;
		} triggers;

		/// @brief Set script text.
		/// @param script The script handler.
		/// @param text The script text.
		/// @param length The length of text.
		/// @return 0 if ok, error code if not.
		int (*set_text)(struct _lib3270_script *script, const char *text, unsigned int length);

		/// @brief Reset script, set command pointer to first line of text.
		/// @return 0 if ok, error code if not.
		int (*start)(struct _lib3270_script *script);

		/// @brief Execute one line of the script.
		/// @return 0 if ok, error code if not.
		int (*process)(struct _lib3270_script *script);

		/// @brief Cancel script by user request (null if the script cant be cancelled)
		/// @return 0 if ok, error code if not.
		/// @retval EAGAIN Cant cancel now, try again later.
		int (*cancel)(struct _lib3270_script *script);

		/// @brief Release script resources.
		/// @return 0 if ok, error code if not.
		int (*finalize)(struct _lib3270_script *script);

	} lib3270_script;

	LIB3270_EXPORT lib3270_script * lib3270_script_new(H3270 *hSession, const char *filename);
	LIB3270_EXPORT lib3270_script * lib3270_script_new_from_text(H3270 *hSession, const char *name, const char *text, size_t len);

	/// @brief Pause script, stop calling 'iterate'
	LIB3270_EXPORT int lib3270_script_pause(lib3270_script *script);

	/// @brief Resume script, restart calls to 'iterate'
	LIB3270_EXPORT int lib3270_script_resume(lib3270_script *script);

	/// @brief Pause script until the screen is ready for inputs.
	/// @return status code.
	/// @retval 0 The screen is already ready.
	/// @retval EINPROGRESS Script was paused, waiting.
	LIB3270_EXPORT int lib3270_script_wait_for_kybd_unlock(lib3270_script *script);

	/// @brief Pause script until the screen has text.
	/// @return status code.
	/// @retval 0 The screen already has the text.
	/// @retval EINPROGRESS Script was paused, waiting for text
	LIB3270_EXPORT int lib3270_script_wait_for_text(lib3270_script *script, const char *text);

	/// @brief Cancel script.
	/// @param script the script to cancel.
	/// @return 0 if ok, error code if not.
	/// @retval EAGAIN Cant cancel now, try again later.
	/// @retval ENOTAVAIL Cant cancel this script.
	/// @retval ENOTSUP This script doesnt support cancelling
	LIB3270_EXPORT int lib3270_script_cancel(lib3270_script *script);

	/// @brief Add string to auto-abend
	/// @param script the script.
	/// @param trigger The string who triggers script abend.
	LIB3270_EXPORT int lib3270_script_add_trigger(lib3270_script *script, const char *trigger);

	/// @brief Check for keyword triggers
	/// @param script The script to check
	/// @return 0 if the script can keep running, non zero if it was cancelled.
	LIB3270_EXPORT int lib3270_script_check_for_trigger(lib3270_script *script);

	LIB3270_EXPORT int lib3270_script_free(lib3270_script *script);

	LIB3270_EXPORT int lib3270_script_run(lib3270_script *script);

	/// @brief Run script.
	/// @param hSession The associated session.
	/// @param filename The script filename.
	/// @return 0 if ok, non zero if failed.
	LIB3270_EXPORT int lib3270_session_run_script_file(H3270 *hSession, const char *filename);

	LIB3270_EXPORT int lib3270_session_run_script_text(H3270 *hSession, const char *filename, const char *text);

#ifdef __cplusplus
}
#endif
