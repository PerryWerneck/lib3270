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

/// @file script_action.c
/// @brief Implement the action based script handler.
///
/// Implement the methods for the internal script handler,
/// it just reads a text file calling the defined actions.
///
/// @author Perry Werneck <perry.werneck@gmail.com>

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
#include <ctype.h>
#include <sys/stat.h>
#include <private/trace.h>
#include <lib3270/actions.h>
#include <private/network.h>
#include <lib3270/input.h>

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif // HAVE_UNISTD_H

#ifdef HAVE_MMAP
#include <sys/mman.h>
#endif // HAVE_MMAP

struct action_script_context
{
	lib3270_script parent;
	int fd;
	char *text;
	char *txtptr;
	char *arg;

	struct
	{
		const void *action_group;
		const void *lock;
	} listener;

	struct
	{
		char *text;
		char *ptr;
	} input;

	/// @brief The pending action.
	const LIB3270_ACTION *pending;
};

static int initialize(struct action_script_context *context)
{

	// if(context->text) {
	// 	return errno = EBUSY;
	// }

	// Check script file
	size_t length;
	{
		struct stat st;

		if (stat(context->parent.filename, &st) < 0)
		{

			int rc = errno;
			LIB3270_POPUP popup = {
				.name = "script-failed",
				.type = LIB3270_NOTIFY_ERROR,
				.title = _("Error loading script"),
				.summary = _("Unable load script file"),
				.body = strerror(rc),
				.label = _("OK")};
			lib3270_popup_async(context->parent.hSession, &popup);
			return rc;
		}

		length = st.st_size;
	}

	context->fd = open(context->parent.filename, O_RDONLY);
	if (context->fd < 0)
	{

		int rc = errno;
		LIB3270_POPUP popup = {
			.name = "script-failed",
			.type = LIB3270_NOTIFY_ERROR,
			.title = _("Error loading script"),
			.summary = _("Unable to load script file"),
			.body = strerror(rc),
			.label = _("OK")};
		lib3270_popup_async(context->parent.hSession, &popup);
		return rc;
	}

#ifdef HAVE_MMAP

	// Map file contents.
	char *contents = (char *)mmap(NULL, length, PROT_READ, MAP_SHARED, context->fd, 0);
	if (contents == MAP_FAILED)
	{
		int rc = errno;
		LIB3270_POPUP popup = {
			.name = "script-failed",
			.type = LIB3270_NOTIFY_ERROR,
			.title = _("Error loading script"),
			.summary = _("Unable to load script file"),
			.body = strerror(rc),
			.label = _("OK")};
		lib3270_popup_async(context->parent.hSession, &popup);
		return rc;
	}

#else

#error incomplete

#endif // HAVE_MMAP

	// Load file removing comments and unnecessary spaces
	{
		char *buffer = lib3270_malloc(length + 1);
		char *dst = buffer;
		enum
		{
			SEARCHING_FOR_START,
			SKIPPING,
			COPYING
		} mode = SEARCHING_FOR_START;

		char *eol = NULL;
		for (size_t src = 0; src < length; src++)
		{
			if (contents[src] == '\n')
			{

				// Line-break, restart search
				mode = SEARCHING_FOR_START;
				if (eol)
				{
					dst = eol;
					*(dst++) = 0;
				}
			}
			else if (mode == SEARCHING_FOR_START)
			{

				// If the line starts with an alphanumeric char, start copying
				if (contents[src] == '#' || contents[src] == ';')
				{

					// It's a comment, ignore it.
					mode = SKIPPING;
				}
				else if (isalpha(contents[src]))
				{

					// Found a character, start copy.
					*(dst++) = contents[src];
					eol = dst;
					mode = COPYING;
				}
			}
			else if (mode == COPYING)
			{
				if (contents[src] == '\\' && (contents[src + 1] == '(' || contents[src + 1] == ')'))
				{
					src++;
					*dst++ = contents[src];
				}
				else if (contents[src] == '(')
				{
					*dst++ = '(';
				}
				else if (contents[src] == ')')
				{
					*dst++ = ')';
					mode = SKIPPING;
				}
				else if (contents[src] == '#')
				{
					mode = SKIPPING;
				}
				else
				{
					*dst++ = contents[src];
				}
				eol = dst;
			}
		}
		*(dst++) = 0;
		debug("Text length will be set to %u bytes", (unsigned int)(dst - buffer));
		context->text = lib3270_realloc(buffer, dst - buffer);
		debug("Text stored at %p on context %p", context->text, context);

#ifdef DEBUG
		{
			size_t line = 1;
			const char *ptr = context->text;
			while (ptr && *ptr)
			{
				debug("%03d '%s'", (int)line++, ptr);
				ptr = strchr(ptr, '\0');
				if (ptr)
				{
					ptr++;
				}
			}
		}
#endif
	}

#ifdef HAVE_MMAP
	munmap(contents, length);
#endif // HAVE_MMAP

	return 0;
}

static int finalize(struct action_script_context *context) {

	debug("%s: Finalizing %s", __FUNCTION__, context->parent.filename);

	if (context->arg) {
		lib3270_free(context->arg);
		context->arg = NULL;
	}

	if (context->input.text) {
		lib3270_free(context->input.text);
		context->input.text = context->input.ptr = NULL;
	}

	if (context->listener.action_group) {
		lib3270_unregister_action_group_listener(
			context->parent.hSession,
			context->pending->group,
			context->listener.action_group);
	}

	if (context->listener.lock) {
		lib3270_unregister_lock_change(
			context->parent.hSession,
			context->listener.lock);
	}

	if (context->fd > 0) {
		close(context->fd);
	}

	if (context->text){
		debug("Releasing text stored at %p", context->text);
		lib3270_free(context->text);
	}

	debug("-----    Releasing script %p %s", context, context->parent.filename);

	lib3270_free(context);
	return 0;
}

static void action_group_state_changed(H3270 *, struct action_script_context *context) {

	debug("%s ----------------------------------------------------", __FUNCTION__);
	if (context->pending->activatable(context->parent.hSession)) {

		debug("%s: Action '%s' is now activatable", __FUNCTION__, context->pending->name);

		trace_script(context->parent.hSession, "Action '%s' is now activatable\n", context->pending->name);

		debug("Action '%s' is now activatable\nScript content:\n%s",
			  context->pending->name,
			  context->txtptr);

		// Action is now activatable, continue script.
		lib3270_unregister_action_group_listener(
			context->parent.hSession,
			context->pending->group,
			context->listener.action_group
		);

		context->listener.action_group = NULL;
		context->pending = NULL;

		if (context->listener.lock) {
			lib3270_unregister_lock_change(
				context->parent.hSession,
				context->listener.lock
			);
			context->listener.lock = NULL;
		}

		lib3270_script_resume((lib3270_script *)context);
	}
#ifdef DEBUG
	else
	{
		debug("%s: Action '%s' still not activatable", __FUNCTION__, context->pending->name);
	}
#endif // DEBUG
}

static void lock_changed(H3270 *hSession, LIB3270_KEYBOARD_LOCK_STATE state, struct action_script_context *context)
{

	debug("%s ----------------------------------------------------", __FUNCTION__);
	if (context->listener.action_group && state == LIB3270_KL_NOT_CONNECTED)
	{
		trace_script(
			context->parent.hSession,
			"Disconnected while waiting for '%s'\n",
			context->pending->name);
		lib3270_script_free((lib3270_script *)context);
	}
}

static void check_screen_contents(H3270 *, LIB3270_KEYBOARD_LOCK_STATE, struct action_script_context *context) {

#ifdef DEBUG
	{
		lib3270_autoptr(char) text = lib3270_get_string_at_address(context->parent.hSession, 0, -1, "\n");
		debug("Searching '%s' on:\n%s\n", context->arg, text);
	}
#endif

	int rc = lib3270_screen_find_string(context->parent.hSession, -1, -1, context->arg);
	debug("%s: rc=%d -----------------------------------",__FUNCTION__,rc)

	if(rc == -ENOENT) {
		debug("%s: Not found",__FUNCTION__);
		return;

	} else if(rc < 0) {

		debug("%s: %s",__FUNCTION__,strerror(-rc));
		lib3270_autoptr(char) msg = lib3270_strdup_printf(
			_("The result from the operation was '%s' (rc=%d)"),
			strerror(-rc),
			-rc);

		LIB3270_POPUP popup = {
			.name = "script-failed",
			.type = LIB3270_NOTIFY_ERROR,
			.title = _("Script failed"),
			.summary = _("Unable to search on screen contents"),
			.body = msg,
			.label = _("OK")};
		lib3270_popup_async(context->parent.hSession, &popup);
		lib3270_script_free((lib3270_script *)context);
	}

	// Found
	debug("%s: Found '%s'",__FUNCTION__,context->arg);
	lib3270_free(context->arg);
	context->arg = NULL;

	lib3270_unregister_lock_change(
		context->parent.hSession,
		context->listener.lock
	);

	lib3270_script_resume((lib3270_script *) context);

}

static int action_connect(H3270 *hSession, const char *url) {
	if (url && *url)
	{
		lib3270_host_set_url(hSession, url);
	}
	hSession->autologin = 0;
	return session_connect(hSession, hSession->connection.timeout);
}
	
/// @brief Skip to next line.
/// @param context The context to skip.
static void next(struct action_script_context *context) {
	context->txtptr = strchr(context->txtptr, '\0');
	if (context->txtptr)
	{
		context->txtptr++;
	}
}

/// @brief Pause script until 'runner' is activatable.
/// @param context The script context.
/// @param runner The pending action.
static int wait_for_activatable(struct action_script_context *context, const LIB3270_ACTION *runner) {

	debug("%s: Waiting for action %s", __FUNCTION__, runner->name);

	lib3270_script_pause((lib3270_script *)context);
	trace_script(context->parent.hSession, "Waiting for required state for '%s'\n", runner->name);

	context->pending = runner;
	context->listener.action_group = lib3270_register_action_group_listener(
		context->parent.hSession,
		runner->group,
		(void (*)(H3270 *, void *))action_group_state_changed,
		context);

	if (runner->group != LIB3270_ACTION_GROUP_OFFLINE) {
		// The group is not waiting for system offline, stop script on connection lost.
		context->listener.lock = lib3270_register_lock_change(
			context->parent.hSession,
			(void (*)(H3270 *, LIB3270_KEYBOARD_LOCK_STATE, void *))lock_changed,
			context
		);
	}

	switch (runner->group) {
	case LIB3270_ACTION_GROUP_NONE:
	case LIB3270_ACTION_GROUP_SELECTION:
	case LIB3270_ACTION_GROUP_LOCK_STATE:
	case LIB3270_ACTION_GROUP_FORMATTED:
	case LIB3270_ACTION_GROUP_COPY:
	case LIB3270_ACTION_GROUP_CUSTOM:
		break;

	case LIB3270_ACTION_GROUP_OFFLINE:
		if (lib3270_session_disconnect(context->parent.hSession)) {
			// Disconnect failed
			int err = errno;
			LIB3270_POPUP popup = {
				.name = "script-failed-action",
				.type = LIB3270_NOTIFY_ERROR,
				.title = _("Invalid action"),
				.summary = _("Unable to disconnect from host"),
				.body = strerror(err),
				.label = _("OK")};
			lib3270_popup_async(context->parent.hSession, &popup);
			return err;
		}
		break;

	case LIB3270_ACTION_GROUP_ONLINE:
		if (lib3270_session_connect(context->parent.hSession, 120)) {
			// Reconnect failed
			int err = errno;
			LIB3270_POPUP popup = {
				.name = "script-failed-action",
				.type = LIB3270_NOTIFY_ERROR,
				.title = _("Invalid action"),
				.summary = _("Unable to reconnect"),
				.body = strerror(err),
				.label = _("OK")
			};
			lib3270_popup_async(context->parent.hSession, &popup);
			return err;
		}
		break;
	}

	return 0;
}

static int action_dummy(H3270 *hSession, const char *text) {
	return 0;
}

static const LIB3270_ACTION *get_action(const char *name) {

	// Script actions.
	static const LIB3270_ACTION actions[] = {
		{.name = "connect",
		 .activate = action_connect,
		 .group = LIB3270_ACTION_GROUP_OFFLINE,
		 .activatable = lib3270_allow_connect},
	};

	for (size_t ix = 0; ix < (sizeof(actions) / sizeof(actions[0])); ix++)
	{
		if (!strcasecmp(actions[ix].name, name))
		{
			return &actions[ix];
		}
	}

	// No script action, get the standard
	return lib3270_action_get_by_name(name);
}

static int iterate(struct action_script_context *context) {

	debug("%s(%p)", __FUNCTION__, context);

	if (!*context->txtptr)
	{
		debug("%s: Script complete", __FUNCTION__);
		lib3270_script_free((lib3270_script *)context);
		return 0;
	}

#ifdef DEBUG
	{
		lib3270_autoptr(char) text = lib3270_get_string_at_address(context->parent.hSession, 0, -1, "\n");
		debug("Current screen:\n%s\n", text);
	}
#endif

	// Run command in context->txtptr

	size_t szLine = strlen(context->txtptr);
	char line[szLine + 1];
	strncpy(line, context->txtptr, szLine);
	line[szLine] = 0;
	char *action = line;
	char *arg = strchr(action, '(');
	if (arg) {
		*(arg++) = 0;
		char *ptr = strrchr(arg, ')');
		if (ptr)
		{
			*ptr = 0;
		}
	} else {
		arg = "";
	}

	trace_script(context->parent.hSession, "Running %s('%s')\n", action, arg);

	if (context->input.text) {

		debug("Context->text----> '%s'",context->input.text);
		if (lib3270_keyboard_is_unlocked(context->parent.hSession)) {

			// Keyboard is available, do input
			context->input.ptr = (char *)lib3270_emulate_input(
				context->parent.hSession,
				context->input.ptr,
				0);

			if (!context->input.ptr) {

				lib3270_autoptr(char) msg = lib3270_strdup_printf(
					"Unable to insert string '%s', the error code was %d (%s)",
					context->input.text,
					errno,
					strerror(errno));

				LIB3270_POPUP popup = {
					.name = "script-input-failed",
					.type = LIB3270_NOTIFY_ERROR,
					.title = _("Cant input"),
					.summary = _("Unable to input text"),
					.body = msg,
					.label = _("OK")};
				lib3270_popup_async(context->parent.hSession, &popup);

				return -1;
			}

			if (!*context->input.ptr) {
				// Input complete.
				context->input.ptr = 0;
				lib3270_free(context->input.text);
				context->input.text = NULL;
			}

		} else {

			// Keyboard is unavailable, wait.
			static const LIB3270_ACTION action = {
				.name = "input",
				.type = LIB3270_ACTION_TYPE_GENERIC,
				.activate = action_dummy,
				.group = LIB3270_ACTION_GROUP_LOCK_STATE,
				.activatable = lib3270_keyboard_is_unlocked};

			return wait_for_activatable(context, &action);
		}

		return 0;

	} else if (!strcasecmp(action, "input")) {

		debug("Running %s('%s')", action, arg);

		// It's an input, copy 'arg' to input.buffer, reset ptr.
		if (context->input.text) {
			return EINVAL;
		}

		context->input.text = lib3270_strdup(arg);
		context->input.ptr = context->input.text;

		next(context);
		return 0; // Run input in next iteration

	} else if (!strcasecmp(action, "wait")) {

		debug("Running %s('%s')", action, arg);

		int rc = lib3270_screen_find_string(context->parent.hSession, -1, -1, arg);
		if (rc == -ENOENT) {

			// Not found, skip line...
			next(context);

			// .. pause script ...
			lib3270_script_pause((lib3270_script *) context);

			// ... and register listener
			context->arg = lib3270_strdup(arg);
			context->listener.lock = lib3270_register_lock_change(
				context->parent.hSession,
				(void (*)(H3270 *, LIB3270_KEYBOARD_LOCK_STATE, void *)) check_screen_contents,
				context);

			return 0;
		} else if (rc < 0) {

			lib3270_autoptr(char) msg = lib3270_strdup_printf(
				_("The result from the operation was '%s' (rc=%d)"),
				strerror(-rc),
				-rc);

			LIB3270_POPUP popup = {
				.name = "script-failed",
				.type = LIB3270_NOTIFY_ERROR,
				.title = _("Script failed"),
				.summary = _("Unable to search on screen contents"),
				.body = msg,
				.label = _("OK")};
			lib3270_popup_async(context->parent.hSession, &popup);
			return -rc;

		}

		return 0;
	}

	debug("Running %s('%s')", action, arg);

	const LIB3270_ACTION *runner = get_action(action);

	if (!runner) {
		int rc = errno;
		lib3270_autoptr(char) msg = lib3270_strdup_printf(
			_("The action '%s' is not available"),
			action);

		LIB3270_POPUP popup = {
			.name = "script-invalid-action",
			.type = LIB3270_NOTIFY_ERROR,
			.title = _("Invalid action"),
			.summary = _("Unable to handle script action"),
			.body = msg,
			.label = _("OK")};
		lib3270_popup_async(context->parent.hSession, &popup);
		return rc;
	}

	if (!lib3270_action_is_activatable(runner, context->parent.hSession)) {

		// Action is not activatable, pause script.
		debug("Action '%s' is not activatable", action);
		return wait_for_activatable(context, runner);
	}

	// Execute action
	int rc = runner->activate(
		context->parent.hSession,
		arg);

	if (rc) {

		lib3270_autoptr(char) msg = lib3270_strdup_printf(
			_("The action '%s(%s)' failed"),
			action,
			arg);

		LIB3270_POPUP popup = {
			.name = "script-failed-action",
			.type = LIB3270_NOTIFY_ERROR,
			.title = _("Requested action has failed"),
			.summary = msg,
			.body = strerror(rc),
			.label = _("OK")};
		lib3270_popup_async(context->parent.hSession, &popup);
		return rc;
	}

	// Get next line.
	next(context);
	return 0;
}

static int start(struct action_script_context *context)
{
	context->txtptr = context->text;
	return 0;
}

LIB3270_INTERNAL lib3270_script *script_action_new(H3270 *hSession, const char *filename)
{

	size_t szFilename = strlen(filename);
	struct action_script_context *context = lib3270_malloc(sizeof(struct action_script_context) + szFilename + 1);
	context->parent.hSession = hSession;
	context->parent.initialize = (int (*)(lib3270_script *))initialize;
	context->parent.start = (int (*)(lib3270_script *))start;
	context->parent.iterate = (int (*)(lib3270_script *))iterate;
	context->parent.finalize = (int (*)(lib3270_script *))finalize;
	context->parent.filename = (const char *)(context + 1);
	strncpy((char *)(context + 1), filename, szFilename);

	debug("-----    Creating script %p %s", context, filename);
	return (lib3270_script *)context;
}
