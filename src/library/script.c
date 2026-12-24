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

/// @file script.c
/// @brief Implement the script object.
///
/// Implement the public script handler. 
///
/// @author Perry Werneck <perry.werneck@gmail.com>

#include <config.h>
#include <lib3270/defs.h>
#include <lib3270/script.h>
#include <lib3270/memory.h>
#include <lib3270/keyboard.h>
#include <errno.h>
#include <private/intl.h>
#include <private/session.h>
#include <private/log.h>
#include <private/charset.h>
#include <private/script.h>
#include <private/trace.h>
#include <private/intl.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stddef.h>
// #include <ctype.h>

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif // HAVE_UNISTD_H

#ifdef HAVE_MMAP
#include <sys/mman.h>
#endif // HAVE_MMAP

typedef struct _wait_context {
	lib3270_script *script;
	const void *listener;
} wait_context;

LIB3270_EXPORT lib3270_script * lib3270_script_new_from_text(H3270 *hSession, const char *name, const char *text, size_t length) {

	if(!hSession->cbk.check_policy(hSession, "allow_script", 1)) {
		LIB3270_POPUP popup = {
			.name = "script-not-allowed",
			.type = LIB3270_POPUP_TYPE_ERROR,
			.title = _("Error initializing script"),
			.summary = _("Unable to initialize script engine"),
			.body = strerror(EPERM)
		};
		lib3270_popup_async(hSession, &popup);
		errno = EPERM;
		return NULL;
	}

	// TODO: Identify runners and call the correct factory
	lib3270_script *script = script_action_new(hSession,name);
	if(!script) {
		return NULL;
	}

	if(script->set_text(script,text,length)) {
		lib3270_script_free(script);
		return NULL;
	}

	return script;

}

LIB3270_EXPORT lib3270_script * lib3270_script_new(H3270 *hSession, const char *filename) {

	// Load file contents.
	size_t length;
	{
		struct stat st;

		if (stat(filename, &st) < 0) {

			int rc = errno;
			LIB3270_POPUP popup = {
				.name = "script-failed",
				.type = LIB3270_POPUP_TYPE_ERROR,
				.title = _("Error loading script"),
				.summary = _("Unable load script file"),
				.body = strerror(rc)
			};
			lib3270_popup_async(hSession, &popup);
			errno = rc;
			return NULL;
		}

		length = st.st_size;
	}

	int fd = open(filename, O_RDONLY);
	if (fd < 0) {

		int rc = errno;
		LIB3270_POPUP popup = {
			.name = "script-failed",
			.type = LIB3270_POPUP_TYPE_ERROR,
			.title = _("Error loading script"),
			.summary = _("Unable to load script file"),
			.body = strerror(rc)
		};
		lib3270_popup_async(hSession, &popup);
		errno = rc;
		return NULL;
	}

#ifdef HAVE_MMAP

	// Map file contents.
	char *contents = (char *)mmap(NULL, length, PROT_READ, MAP_SHARED, fd, 0);
	if (contents == MAP_FAILED) {
		int rc = errno;
		LIB3270_POPUP popup = {
			.name = "script-failed",
			.type = LIB3270_POPUP_TYPE_ERROR,
			.title = _("Error loading script"),
			.summary = _("Unable to map script file"),
			.body = strerror(rc)
		};
		lib3270_popup_async(hSession, &popup);
		errno = rc;
		return NULL;
	}

	lib3270_script *script = lib3270_script_new_from_text(hSession,filename,contents,length);

	munmap(contents, length);

#else

#error incomplete

#endif // HAVE_MMAP

	close(fd);

	return script;
}

LIB3270_EXPORT int lib3270_script_cancel(lib3270_script *script) {
	if(!script->cancel) {
		return ENOTSUP;
	}
	return script->cancel(script);
}

LIB3270_EXPORT int lib3270_script_free(lib3270_script *script) {

	H3270 *hSession = script->hSession;

	debug("%s: Finalizing %s",__FUNCTION__,script->name);

	if(script->triggers.str) {
		for(unsigned int ix = 0; ix < script->triggers.len; ix++) {
			debug("ix=%d",ix);
			debug("Cleaning '%s'",script->triggers.str[ix]);
			lib3270_free(script->triggers.str[ix]);
		}
		lib3270_free(script->triggers.str);
		script->triggers.str = NULL;
	}

	if(script->waiting) {
		wait_context *wait = (wait_context *) script->waiting;
		if(wait->listener) {
			lib3270_unregister_lock_change(
				script->hSession,
				wait->listener
			);
		}
		lib3270_free(wait);
		script->waiting = NULL;
	}

	if(script->iterator) {
		debug("Removing iterator %p",script->iterator);
		hSession->task.remove(hSession,script->iterator);
		script->iterator = NULL;
	}

	if(hSession->script == script) {
		hSession->cbk.script_state(
			script->hSession,
			0,
			script->hSession->charset.symbols[LIB3270_SYMBOL_BLANK],
			""
		);
		hSession->script = NULL;
	}

	trace_script(hSession,"Finalizing %s\n",script->name);

	int rc = script->finalize(script);

	return rc;
}

static void process(H3270 *hSession, lib3270_script *script) {

	debug("%s(%p)",__FUNCTION__,script);
	int rc = script->process(script);
	if(rc) {
		trace_script(hSession,"Script %s failed with rc=%d\n",script->name,rc);
		lib3270_script_free(script);	
	}

}

LIB3270_EXPORT int lib3270_script_pause(lib3270_script *script) {
	if(!script->iterator) {
		return EINVAL;
	}

	trace_script(script->hSession,"Pausing %s\n",script->name);
	script->hSession->task.remove(script->hSession,script->iterator);
	script->iterator = NULL;

	if(script->hSession->script == script) {
		script->hSession->cbk.script_state(
			script->hSession,
			2,
			script->hSession->charset.symbols[LIB3270_SYMBOL_SCRIPT_WAITING],
			script->name
		);
	}
	return 0;
}

LIB3270_EXPORT int lib3270_script_resume(lib3270_script *script) {

	if(!script->process) {
		return errno = EINVAL;
	}

	if(script->iterator) {
		return errno = EBUSY;
	}

	trace_script(script->hSession,"Resuming %s\n",script->name);
	if(script->hSession->script == script) {
		script->hSession->cbk.script_state(
			script->hSession,
			1,
			script->hSession->charset.symbols[LIB3270_SYMBOL_SCRIPT_RUNNING],
			script->name
		);
	}

	if(script->waiting) {
		wait_context *wait = (wait_context *) script->waiting;
		if(wait->listener) {
			lib3270_unregister_lock_change(
				script->hSession,
				wait->listener
			);
		}
		lib3270_free(wait);
		script->waiting = NULL;
	}

	script->iterator = script->hSession->task.add(
		script->hSession,
		(void (*)(H3270 *, void *)) process,
		script
	);

	return 0;
}

LIB3270_EXPORT int lib3270_script_run(lib3270_script *script) {

	trace_script(
		script->hSession,
		"Initializing %s\n",
		script->name
	);

	int rc;

	rc = script->start(script);
	if(rc) {
		lib3270_log_write(
			script->hSession,
			"script",
			"Unable to start %s (rc=%d)",
			script->name,
			rc
		);
		return rc;
	}

	if(script->process) {
		lib3270_script_resume(script);
	}

	return 0;
}


LIB3270_EXPORT int lib3270_session_run_script_file(H3270 *hSession, const char *filename) {

	if(hSession->script) {
		return EBUSY;
	}

	hSession->script = lib3270_script_new(hSession,filename);
	if(!hSession->script) {
		return -1;
	}

	return lib3270_script_run(hSession->script);

}

LIB3270_EXPORT int lib3270_session_run_script_text(H3270 *hSession, const char *filename, const char *text) {

	if(hSession->script) {
		return EBUSY;
	}

	hSession->script = lib3270_script_new_from_text(hSession,filename,text,strlen(text));
	if(!hSession->script) {
		return -1;
	}

	return lib3270_script_run(hSession->script);

}

LIB3270_EXPORT int lib3270_script_check_for_trigger(lib3270_script *script) {

	if(script->triggers.str) {
		for(unsigned int ix = 0; ix < script->triggers.len; ix++) {
			int rc = lib3270_screen_find_string(
				script->hSession,
				-1,-1,
				script->triggers.str[ix]
			);
			if(rc < 0) {
				break;
			} else if(rc == 0) {

				lib3270_autoptr(char) msg = lib3270_strdup_printf(
					_("The message '%s' was detected on screen"),
					script->triggers.str[ix]
				);

				LIB3270_POPUP popup = {
					.name = "script-stopped-by-trigger",
					.type = LIB3270_POPUP_TYPE_ERROR,
					.title = _("Script stopped"),
					.summary = _("Abnormal ending of script due to trigger message"),
					.body = msg
				};

				lib3270_popup_async(script->hSession, &popup);
				lib3270_script_free(script);
				return -1;

			}
		}
	}

	return 0;
}

static void wait_for_kybd_unlock(H3270 *hSession, LIB3270_KEYBOARD_LOCK_STATE state, wait_context *context) {

	debug("%s -------------------> state=%d",__FUNCTION__,state);

	if (state == LIB3270_KL_NOT_CONNECTED) {
		trace_script(
			context->script->hSession,
			"Disconnected while waiting keyboard unlock\n"
		);

		LIB3270_POPUP popup = {
			.name = "script-disconnected",
			.type = LIB3270_POPUP_TYPE_ERROR,
			.title = _("Disconnected from host"),
			.summary = _("Connection lost while waiting for unlock")
		};
		lib3270_popup_async(context->script->hSession, &popup);
		lib3270_script_free(context->script);
		return;
	}

	if(lib3270_script_check_for_trigger(context->script)) {
		return;
	}

	if(lib3270_keyboard_is_unlocked(context->script->hSession)) {
		debug("%s: Ready",__FUNCTION__);
		lib3270_script_resume(context->script);
	}
#ifdef DEBUG
	else {
		debug("%s: Not ready",__FUNCTION__);
	}
#endif

}

LIB3270_EXPORT int lib3270_script_wait_for_kybd_unlock(lib3270_script *script) {

	if(!script->process) {
		return EINVAL;
	}

	if(lib3270_is_ready(script->hSession)) {
		return 0;
	}

	if(script->waiting) {
		return EBUSY;
	}

	lib3270_script_pause(script);

	wait_context *context = lib3270_new(wait_context);
	context->script = script;
	script->waiting = context;

	context->listener = lib3270_register_lock_change(
		context->script->hSession,
		(void (*)(H3270 *, LIB3270_KEYBOARD_LOCK_STATE, void *)) wait_for_kybd_unlock,
		context
	);

	return EINPROGRESS;
}

static void wait_for_text(H3270 *hSession, LIB3270_KEYBOARD_LOCK_STATE state, wait_context *context) {

	if (state == LIB3270_KL_NOT_CONNECTED) {
		trace_script(
			context->script->hSession,
			"Disconnected while waiting for '%s'\n",
			(const char *) (context+1)
		);

		LIB3270_POPUP popup = {
			.name = "script-disconnected",
			.type = LIB3270_POPUP_TYPE_ERROR,
			.title = _("Disconnected from host"),
			.summary = _("Connection lost while waiting")
		};

		lib3270_popup_async(context->script->hSession, &popup);
		lib3270_script_free(context->script);
		return;
	}

// #ifdef DEBUG
// 	{
// 		lib3270_autoptr(char) text = lib3270_get_string_at_address(context->script->hSession, 0, -1, "\n");
// 		debug("Searching '%s' on:\n%s\n", (const char *)(context+1), text);
// 	}
// #endif

	if(lib3270_script_check_for_trigger(context->script)) {
		return;
	}

	int rc = lib3270_screen_find_string(context->script->hSession,-1,-1,(const char *)(context+1));
	if(rc == -ENOENT) {

		debug("%s: Not found",__FUNCTION__);
		return;

	} else if(rc < 0) {

		debug("%s: %s",__FUNCTION__,strerror(-rc));
		lib3270_autoptr(char) msg = lib3270_strdup_printf(
			_("The result from the operation was '%s' (rc=%d)"),
			strerror(-rc),
			-rc
		);

		LIB3270_POPUP popup = {
			.name = "script-failed",
			.type = LIB3270_POPUP_TYPE_ERROR,
			.title = _("Script failed"),
			.summary = _("Unable to search on screen contents"),
			.body = msg
		};

		lib3270_popup_async(context->script->hSession, &popup);
		lib3270_script_free(context->script);

	} else {

		debug("%s: Found '%s' Starting=%s formatted = %s kybdlock=%s in_3270=%s",
			__FUNCTION__,
			(const char *)(context+1),
			(hSession->starting ? "yes" : "no"),
			(hSession->formatted ? "yes" : "no"), 
			(hSession->kybdlock ? "yes" : "no"), 
			(lib3270_in_3270(hSession) ? "yes" : "no")
		);

		lib3270_script_resume(context->script);

	}

}

LIB3270_EXPORT int lib3270_script_wait_for_text(lib3270_script *script, const char *text) {

	debug("%s(%s)",__FUNCTION__,text);

	if(!script->process) {
		return EINVAL;
	}

	if(lib3270_is_ready(script->hSession) && lib3270_screen_find_string(script->hSession,-1,-1,text) >= 0) {
		debug("%s: found '%s'",__FUNCTION__,text);
		return 0;
	}

	if(script->waiting) {
		return EBUSY;
	}

	lib3270_script_pause(script);

	size_t szText = strlen(text);
	wait_context *context = lib3270_malloc(sizeof(wait_context)+szText+2);
	context->script = script;
	strncpy((char *)(context+1),text,szText+1);
	script->waiting = context;

	context->listener = lib3270_register_lock_change(
		context->script->hSession,
		(void (*)(H3270 *, LIB3270_KEYBOARD_LOCK_STATE, void *)) wait_for_text,
		context
	);

	return EINPROGRESS;
}

LIB3270_EXPORT int lib3270_script_add_trigger(lib3270_script *script, const char *trigger) {

	if(!script->triggers.str) {
		script->triggers.str = lib3270_malloc(sizeof(char *));
		script->triggers.str[0] = lib3270_strdup(trigger);
		script->triggers.len = 1;
	} else {
		script->triggers.str = lib3270_realloc(script->triggers.str,(script->triggers.len+1)*sizeof(char *));
		script->triggers.str[script->triggers.len++] = lib3270_strdup(trigger);
	}

	return script->triggers.len;
}
