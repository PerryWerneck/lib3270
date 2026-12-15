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
	lib3270_script parent;
	char running;
	char *script_ptr;
	const void *listener;
	const char *txtptr;
	size_t length;
	int fd;
};

static void finalize(H3270 *hSession, struct active_script *script) {

	script->parent.name = NULL;

	if(script->listener) {
		lib3270_unregister_state_change(hSession,LIB3270_MESSAGE_NONE,script->listener);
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

	lib3270_free(script);

}

LIB3270_EXPORT int lib3270_script_finalize(H3270 *hSession, int status) {
	if(!hSession->script) {
		return errno = ENODATA;
	}
	debug("%s: %s",__FUNCTION__,hSession->script->name);
	lib3270_log_write(hSession,"script","Finalizing script '%s' with rc=%d",hSession->script->name,status);
	hSession->script->finalize(hSession,hSession->script);
	hSession->script = NULL;
	hSession->cbk.script_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_BLANK]);
	return 0;
}

LIB3270_EXPORT int lib3270_script_is_running(const H3270 *hSession) {
 	return (hSession->script != NULL);
}

static int run(H3270 *hSession, struct active_script *script) {

	debug("Message changes to '%s'",lib3270_get_program_message_as_string(hSession));

	if(script->running) {
		debug("%s: Ignoring change, script is running",__FUNCTION__);
		return 0;
	}

	if(*script->txtptr) {

#ifdef DEBUG
		{
			lib3270_autoptr(char) text = lib3270_get_string_at_address(hSession,0,-1,"\n");
			debug("Before input:\n%s\n",text);
		}
#endif

		script->running = 1;
		const char *new_txtptr = lib3270_emulate_input(hSession,script->txtptr,0);
		if(!new_txtptr) {
			int err = errno;
			LIB3270_POPUP popup = {
				.name		= "script-failed",
				.type		= LIB3270_NOTIFY_ERROR,
				.title		= _("Script failed"),
				.summary	= _("Unexpected error processing script input"),
				.body		= strerror(err),
				.label		= _("OK")
			};
			lib3270_popup_async(hSession, &popup);
			return err;
		}

		if(new_txtptr == script->txtptr) {
			// Something wrong
			debug("%s: Something wrong --------------------\n%s\n",__FUNCTION__,script->txtptr);
			return -1;
		}

		script->txtptr = new_txtptr;
		script->running = 0;
		debug("Pending: (%d bytes)\n%s\n",strlen(script->txtptr),script->txtptr);

		if(!*script->txtptr) {
			debug("%s:----- Finalizing",__FUNCTION__);
			lib3270_script_finalize(hSession,0);
		}
	}

	return 0;

} 

static lib3270_script * simple_script_new(H3270 *hSession, const char *script_name) {

	struct active_script *script;
	{
		size_t namelen = strlen(script_name);
		script = lib3270_malloc(sizeof(struct active_script)+namelen+1);
		strncpy((char *) (script+1),script_name,namelen+1);
	}
	memset(script,0,sizeof(struct active_script));
	script->parent.name = (char *) (script+1);
	script->parent.finalize = (int (*)(H3270 *, lib3270_script *)) finalize;
	script->parent.run = (int (*)(H3270 *, lib3270_script *)) run;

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
			lib3270_script_finalize(hSession,rc);
			lib3270_popup_async(hSession, &popup);
			return NULL;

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
		lib3270_script_finalize(hSession,rc);
		lib3270_popup_async(hSession, &popup);
		return NULL;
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
		lib3270_script_finalize(hSession,rc);
		lib3270_popup_async(hSession, &popup);
		return NULL;
    }

#else

	lib3270_script_finalize(hSession,ENOTSUP);
	return ENOTSUP;

#endif // HAVE_MMAP

	script->txtptr = script->script_ptr;


	return (lib3270_script *) script;

}

LIB3270_EXPORT int lib3270_script_run(H3270 *hSession, const char *script_name) {

	if(hSession->script) {
		return errno = EBUSY;
	}

	if(!hSession->cbk.check_policy(hSession, "allow_script", 1)) {
		return errno = EPERM;
	}

	// TODO: Probe registered runners


	// No registered runners, use the internal one.
	lib3270_script *script = simple_script_new(hSession,script_name);

	// Initialize
	if(!script->finalize) {
		lib3270_log_write(hSession,"script","Script '%s' rejected by missing 'finalize' pointer",script_name);
		return EINVAL;
	}

	if(hSession->script) {
		lib3270_log_write(hSession,"script","Cant run '%s', script engine is busy",script_name);
		script->finalize(hSession,script);
		return errno = EBUSY;
	}

	if(!script->name) {
		lib3270_log_write(hSession,"script","Unnamed script '%s' rejected",script_name);
		script->finalize(hSession,script);
		return EINVAL;
	}

	hSession->script = script;
	hSession->cbk.script_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_SCRIPT]);

	if(lib3270_get_lock_status(hSession) == LIB3270_MESSAGE_NONE) {
		int rc = script->run(hSession,script);
		debug("Script finished with rc=%d",rc);
		if(rc) {
			lib3270_script_finalize(hSession,rc);
		}
	}

	return 0;

}

