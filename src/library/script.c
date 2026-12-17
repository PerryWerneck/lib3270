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
#include <errno.h>
#include <private/intl.h>
#include <private/session.h>
#include <private/log.h>
#include <private/charset.h>
#include <private/script.h>
#include <private/trace.h>

LIB3270_EXPORT lib3270_script * lib3270_script_new(H3270 *hSession, const char *filename) {

	if(!hSession->cbk.check_policy(hSession, "allow_script", 1)) {
		errno = EPERM;
		return NULL;
	}

	// TODO: Check for other script runners.

	// Use internal runners.
	lib3270_script *script = script_action_new(hSession,filename);
	if(!script) {
		return script;
	}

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

	if(hSession->script == script) {
		hSession->cbk.script_state(
			script->hSession,
			0,
			script->hSession->charset.symbols[LIB3270_SYMBOL_BLANK]
		);
		hSession->script = NULL;
	}

	trace_script(hSession,"Finalizing %s\n",script->filename);

	if(script->iterator) {
		debug("Removing iterator %p",script->iterator);
		hSession->task.remove(hSession,script->iterator);
		script->iterator = NULL;
	}

	int rc = script->finalize(script);
	hSession->cbk.script_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_BLANK]);

	return rc;
}

static void iterate(H3270 *hSession, lib3270_script *script) {

	debug("%s(%p)",__FUNCTION__,script);
	int rc = script->iterate(script);
	if(rc) {
		trace_script(hSession,"Script %s failed with rc=%d\n",script->filename,rc);
		lib3270_script_free(script);	
	}

}

LIB3270_EXPORT int lib3270_script_pause(lib3270_script *script) {
	if(!script->iterator) {
		return EINVAL;
	}

	trace_script(script->hSession,"Pausing %s\n",script->filename);
	script->hSession->task.remove(script->hSession,script->iterator);
	script->iterator = NULL;

	if(script->hSession->script == script) {
		script->hSession->cbk.script_state(
			script->hSession,
			2,
			script->hSession->charset.symbols[LIB3270_SYMBOL_SCRIPT_WAITING]
		);
	}
	return 0;
}

LIB3270_EXPORT int lib3270_script_resume(lib3270_script *script) {

	if(!script->iterate) {
		return errno = EINVAL;
	}

	if(script->iterator) {
		return errno = EBUSY;
	}

	trace_script(script->hSession,"Resuming %s\n",script->filename);
	if(script->hSession->script == script) {
		script->hSession->cbk.script_state(
			script->hSession,
			1,
			script->hSession->charset.symbols[LIB3270_SYMBOL_SCRIPT_RUNNING]
		);
	}

	script->iterator = script->hSession->task.add(
		script->hSession,
		(void (*)(H3270 *, void *)) iterate,
		script
	);

	return 0;
}

LIB3270_EXPORT int lib3270_script_run(lib3270_script *script) {

	trace_script(
		script->hSession,
		"Initializing %s\n",
		script->filename
	);

	int rc;

	rc = script->initialize(script);
	if(rc) {
		lib3270_log_write(
			script->hSession,
			"script",
			"Unable to initialize %s (rc=%d)",
			script->filename,
			rc
		);
		return rc;
	}

	rc = script->start(script);
	if(rc) {
		lib3270_log_write(
			script->hSession,
			"script",
			"Unable to start %s (rc=%d)",
			script->filename,
			rc
		);
		return rc;
	}

	if(script->iterate) {
		lib3270_script_resume(script);
	}

	return 0;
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

	return lib3270_script_run(hSession->script);

}

