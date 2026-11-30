/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright (C) 2025 Perry Werneck <perry.werneck@gmail.com>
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

#include <config.h>
#include <string.h>

#include <internals.h>
#include <private/charset.h>
#include <lib3270/charset.h>
#include <lib3270/log.h>
#include <lib3270/trace.h>
#include <lib3270/memory.h>
#include <private/trace.h>

/// @brief Update charset tables.
/// @param hSession Session handle
/// @param display The display charset (NULL for default).
/// @param host_charset The host charset (NULL for keeping the current on).
/// @return 0 if ok, non zero if not.
/// @retval ENOENT Cant find display charset.
/// @retval EINVAL Invalid host charset.
LIB3270_INTERNAL int reload_charset_tables(H3270 *hSession, const char *display, const char *host_charset) {

	// Finalize previous charset
	if(hSession->charset.context && hSession->charset.finalize) {
		hSession->charset.finalize(hSession, hSession->charset.context);
		hSession->charset.context = NULL;
	}

	if(!host_charset) {
		host_charset = hSession->charset.host;
	}

	if(!host_charset) {
		host_charset = "us";
	}

	if(!display) {
#ifdef _WIN32
		display = "ISO-8859-1";
#else
		display = "UTF-8";
#endif
		debug("Setting default display charset to '%s'",display);
	}

	debug("%s: host=%s name=%s",__FUNCTION__,hSession->charset.host,display);

	static const struct {
		const char *name;
		int (*set)(H3270 *, const char *);
	} display_charsets[] = {
		{ "ISO-8859-1",	set_iso_8859_1_charset	},
		{ "latin-1",	set_iso_8859_1_charset	},
		{ "UTF-8",		set_utf_8_charset		}
	};

	for(size_t ix = 0; ix < (sizeof(display_charsets)/sizeof(display_charsets[0])); ix++) {

		if(!strcasecmp(display,display_charsets[ix].name)) {
			
			int rc = display_charsets[ix].set(hSession,host_charset);
			if(rc) {
				return rc;
			}

			trace_ds(hSession,
				"Host charset=%s display charset=%s", 
					hSession->charset.host, 
					hSession->charset.display
			);

			return 0;
		}

	}

	return ENOENT;

 }
