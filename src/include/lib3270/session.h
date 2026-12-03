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

typedef struct _lib3270_log_context {
	const char *filename;
	int (*write)(const H3270 *session, struct _lib3270_log_context *context, const char *domain, const char *fmt, va_list args);
	void (*finalize)(const H3270 *session, struct _lib3270_log_context *context);
} lib3270_log_context;

typedef struct _lib3270_trace_context {
	const char *filename;
	int (*write)(const H3270 *session, struct _lib3270_trace_context *context, const char *fmt, va_list args);
	void (*finalize)(const H3270 *session, struct _lib3270_trace_context *context);
} lib3270_trace_context;

/// @brief Creates an empty TN3270 session.
/// @param model			Terminal model (NULL for default).
/// @param gui				If non zero use defaults for graphical interfaces.
/// @param display_charset	The display charset (NULL for default).
/// @param host_charset		The host charset (NULL for bracket).
/// @return Handle of the new session (release it with lib3270_session_free to avoid memory leaks).
LIB3270_EXPORT H3270 * lib3270_session_new(const char *model, int gui, const char *display_charset, const char *host_charset);

LIB3270_EXPORT void lib3270_autoptr_cleanup_H3270(H3270 **ptr);

/**
 * @brief Closes a TN3270 session releasing resources.
 *
 * @param h handle of the session to close.
 *
 */
LIB3270_EXPORT void lib3270_session_free(H3270 *h);

#ifdef __cplusplus
}
#endif


