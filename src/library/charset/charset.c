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

LIB3270_EXPORT int lib3270_set_charsets(H3270 *hSession, const char *display_charset, const char *host_charset) {

	if(!(display_charset && *display_charset)) {
#ifdef _WIN32
		if(gui) {
			display_charset = "utf-8";
		} else {
			display_charset = "iso-8859-1";
		}
#else
		display_charset = "utf-8";
#endif
	}

	if(!(host_charset && *host_charset)) {
		host_charset = "bracket";
	}

	// Finalize previous charset
	if(hSession->charset.context && hSession->charset.finalize) {
		hSession->charset.finalize(hSession, hSession->charset.context);
		hSession->charset.context = NULL;
	}

	debug("%s: host=%s display=%s",__FUNCTION__,host_charset,display_charset);

	static const struct {
		const char *name;
		int (*set)(H3270 *, const char *);
	} display_charsets[] = {
		{ "ISO-8859-1",	set_iso_8859_1_charset	},
		{ "latin-1",	set_iso_8859_1_charset	},
		{ "UTF-8",		set_utf_8_charset		}
	};

	for(size_t ix = 0; ix < (sizeof(display_charsets)/sizeof(display_charsets[0])); ix++) {

		if(!strcasecmp(display_charset,display_charsets[ix].name)) {
			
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

	// TODO: Use iso-8859-1 as base to build a custom charset converter with iconv.


	return ENOENT;

 }
