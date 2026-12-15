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
#include <lib3270/memory.h>
#include <lib3270/popup.h>
#include <errno.h>
#include <fcntl.h>
#include <private/intl.h>
#include <private/session.h>
#include <private/log.h>
#include <private/charset.h>

#ifdef HAVE_UNISTD_H
	#include <unistd.h>
#endif // HAVE_UNISTD_H

struct action_script_context {
	lib3270_script parent;
	int fd;
};

static int action_initialize(struct action_script_context *context) {

	context->fd = open(context->parent.filename,O_RDONLY);
	if(context->fd < 0) {

		int rc = errno;
		LIB3270_POPUP popup = {
			.name		= "script-failed",
			.type		= LIB3270_NOTIFY_ERROR,
			.title		= _("Error loading script"),
			.summary	= _("Unable to load script file"),
			.body		= strerror(rc),
			.label		= _("OK")
		};
		lib3270_popup_async(context->parent.hSession, &popup);
		return rc;
	}

	return 0;
}

static int action_finalize(struct action_script_context *context) {

	if(context->fd > 0) {
		close(context->fd);
	}

	lib3270_free(context);
	return 0;
}

static int action_ready(struct action_script_context *context) {

#ifdef DEBUG
	{
		lib3270_autoptr(char) text = lib3270_get_string_at_address(context->parent.hSession,0,-1,"\n");
		debug("Current screen:\n%s\n",text);
	}
#endif


	return 0;
}

static lib3270_script * action_script(H3270 *hSession, const char *filename) {

	size_t szFilename = strlen(filename);
	struct action_script_context *context = lib3270_malloc(sizeof(struct action_script_context)+szFilename+1);
	context->parent.hSession = hSession;
	context->parent.initialize = (int (*)(lib3270_script *)) action_initialize;
	context->parent.ready = (int (*)(lib3270_script *)) action_ready;
	context->parent.finalize = (int (*)(lib3270_script *)) action_finalize;
	context->parent.filename = (const char *) (context+1);
	strncpy((char *)(context+1),filename,szFilename);

	return (lib3270_script *) context;
}

LIB3270_EXPORT int lib3270_script_free(lib3270_script *script) {

	H3270 *hSession = script->hSession;

	if(hSession->script != script) {
		return EINVAL;
	}

	int rc = script->finalize(script);
	hSession->cbk.script_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_BLANK]);
	hSession->script = NULL;

	return rc;
}

LIB3270_EXPORT lib3270_script * lib3270_script_new(H3270 *hSession, const char *filename) {

	if(!hSession->cbk.check_policy(hSession, "allow_script", 1)) {
		errno = EPERM;
		return NULL;
	}

	// TODO: Check script runners.

	return action_script(hSession,filename);
}

LIB3270_EXPORT int lib3270_session_run_script(H3270 *hSession, const char *filename) {

	if(!hSession->cbk.check_policy(hSession, "allow_script", 1)) {
		return EPERM;
	}

	if(hSession->script) {
		return EBUSY;
	}

	hSession->script = lib3270_script_new(hSession,filename);
	if(!hSession->script) {
		return -1;
	}

	int rc = hSession->script->initialize(hSession->script);
	if(rc) {
		lib3270_log_write(
			hSession,
			"script",
			"Unable to initialize %s (rc=%d)",
			hSession->script->filename,
			rc
		);
		return rc;
	}

	
	if(lib3270_get_lock_status(hSession) == LIB3270_MESSAGE_NONE) {
		hSession->cbk.script_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_SCRIPT_RUNNING]);
		int rc = hSession->script->ready(hSession->script);
		debug("Script block returned rc=%d",rc);
		if(rc) {
			lib3270_script_free(hSession->script);
			return rc;
		}
	} else {
		hSession->cbk.script_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_SCRIPT_WAITING]);
	}

	return 0;
}

