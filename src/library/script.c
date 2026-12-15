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

#include <config.h>
#include <lib3270/defs.h>
#include <lib3270/script.h>
#include <lib3270/popup.h>
#include <lib3270/oia.h>
#include <private/session.h>
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#include <private/intl.h>
#include <lib3270/memory.h>
#include <lib3270/input.h>
#include <string.h>
#include <private/log.h>
#include <private/charset.h>

#ifdef HAVE_MMAP
	#include <sys/mman.h>
#endif // HAVE_MMAP

#ifdef HAVE_UNISTD_H
	#include <unistd.h>
#endif // HAVE_UNISTD_H

struct active_script {
	char running;
	char *script_ptr;
	const char *txtptr;
	size_t length;
	int fd;
	const void *listener;
};

static void finalize(H3270 *hSession, struct active_script *script) {

	hSession->script.name = NULL;

	if(script->listener) {
		lib3270_unregister_lock_change(hSession,script->listener);
	}

#ifdef HAVE_MMAP

	if(script->script_ptr) {
		munmap(script->script_ptr,script->length);
	}

#else

#endif

	if(script->fd > 0) {
		close(script->fd);
	}

	hSession->cbk.script_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_BLANK]);

}

LIB3270_EXPORT int lib3270_script_is_running(const H3270 *hSession) {
 	return (hSession->script.name != NULL);
}

static void run_script(H3270 *hSession, LIB3270_KEYBOARD_LOCK_STATE state, struct active_script *script) {

	if(script->running) {
		return;
	}

	if(state & LIB3270_KL_NOT_CONNECTED) {
		debug("%s: Connection lost",__FUNCTION__);
		finalize(hSession,script);
	}

	if(state != LIB3270_KL_UNLOCKED) {
		debug("%s: Ignoring state %02x",__FUNCTION__,(int) state);
		return;
	}

	if(*script->txtptr) {
		script->running = 1;
		script->txtptr = lib3270_emulate_input(hSession,script->txtptr,0);
		script->running = 0;
	}

	if(!*script->txtptr) {
		debug("%s: Script complete",__FUNCTION__);
		finalize(hSession,script);
	}
	
} 

LIB3270_EXPORT int lib3270_script_run(H3270 *hSession, const char *script_name) {

	if(hSession->script.name) {
		return errno = EBUSY;
	}

	if(!hSession->cbk.check_policy(hSession, "allow_script", 1)) {
		return errno = EPERM;
	}

	struct active_script *script;
	{
		size_t namelen = strlen(script_name);
		script = lib3270_malloc(sizeof(struct active_script)+namelen+1);
		strncpy((char *) (script+1),script_name,namelen+1);
	}
	memset(script,0,sizeof(struct active_script));
	hSession->script.name = (char *) (script+1);

	hSession->cbk.script_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_SCRIPT]);

	// Check script file
	{
		struct stat st;

		if(stat(script_name,&st) < 0) {

			int rc = errno;
			LIB3270_POPUP popup = {
				.name		= "script-failed",
				.type		= LIB3270_NOTIFY_ERROR,
				.title		= _("Error loading script"),
				.summary	= _("Unable load script file"),
				.body		= strerror(rc),
				.label		= _("OK")
			};
			lib3270_popup_async(hSession, &popup);
			finalize(hSession,script);
			return rc;

		}

		script->length = st.st_size;

	}

	script->fd = open(script_name,O_RDONLY);
	if(script->fd < 0) {

		int rc = errno;
		LIB3270_POPUP popup = {
			.name		= "script-failed",
			.type		= LIB3270_NOTIFY_ERROR,
			.title		= _("Error loading script"),
			.summary	= _("Unable to load script file"),
			.body		= strerror(rc),
			.label		= _("OK")
		};
		lib3270_popup_async(hSession, &popup);
		finalize(hSession,script);
		return rc;
	}

#ifdef HAVE_MMAP

	script->script_ptr = (char *) mmap(NULL, script->length, PROT_READ, MAP_SHARED, script->fd, 0);

	if(script->script_ptr == MAP_FAILED) {
		int rc = errno;
		script->script_ptr = NULL;
		LIB3270_POPUP popup = {
			.name		= "script-failed",
			.type		= LIB3270_NOTIFY_ERROR,
			.title		= _("Error loading script"),
			.summary	= _("Unable to open script file"),
			.body		= strerror(rc),
			.label		= _("OK")
		};
		lib3270_popup_async(hSession, &popup);
		finalize(hSession,script);
		return rc;
    }

#else

	finalize(script);
	return ENOTSUP;

#endif // HAVE_MMAP

	script->txtptr = script->script_ptr;

	script->listener = lib3270_register_lock_change(
		hSession,
		(void (*)(H3270 *, LIB3270_KEYBOARD_LOCK_STATE, void *)) run_script,
		script
	);

	if(lib3270_keyboard_is_unlocked(hSession)) {
		run_script(hSession,LIB3270_KL_UNLOCKED,script);
	}

	return 0;

}