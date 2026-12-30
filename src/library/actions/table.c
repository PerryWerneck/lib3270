/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright 1995, 1999, 2000, 2001, 2002, 2003, 2004, 2005, 2006 by Paul Mattes.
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

///
/// @brief Implements the action table.
///

#include <internals.h>
#include <lib3270/trace.h>
#include <lib3270/actions.h>
#include <lib3270/toggle.h>
#include <private/log.h>
#include <lib3270/selection.h>
#include <lib3270/screen.h>
#include <lib3270/cursor.h>
#include <lib3270/screen.h>
#include <lib3270/keyboard.h>
#include <lib3270/script.h>
#include <stdlib.h>

static int default_activatable_state(const H3270 *hSession) {
	return 1;
}


static int paste_file(H3270 *hSession, const char *arg) {
	return lib3270_load(hSession,arg);
}

static int connect_host(H3270 *hSession, const char *arg) {
	return lib3270_session_connect_url(hSession,arg,hSession->connection.timeout);
}

static int select_up(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_cursor_move(hSession,-1,0,1);
}

static int select_down(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_cursor_move(hSession,1,0,1);
}

static int select_left(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_cursor_move(hSession,0,-1,1);
}

static int select_right(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_cursor_move(hSession,0,1,1);
}

static int selection_up(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_move_selection(hSession,LIB3270_DIR_UP);
}

static int selection_down(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_move_selection(hSession,LIB3270_DIR_DOWN);
}

static int selection_left(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_move_selection(hSession,LIB3270_DIR_LEFT);
}

static int selection_right(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_move_selection(hSession,LIB3270_DIR_RIGHT);
}

static int pa1(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_pakey(hSession,1);
}

static int pa2(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_pakey(hSession,2);
}

static int pa3(H3270 *hSession, const char GNUC_UNUSED(*arg)) {
	return lib3270_pakey(hSession,3);
}

static int pfkey(H3270 *hSession, const char *arg) {

	if(!(arg && *arg)) {
		return errno = EINVAL;
	}
	return lib3270_pfkey(hSession,atoi(arg));

}

static int pakey(H3270 *hSession, const char *arg) {

	if(!(arg && *arg)) {
		return errno = EINVAL;
	}
	return lib3270_pakey(hSession,atoi(arg));

}

#define DEFINE_ACTION_ADAPTER(fn) \
	static int fn##_action(H3270 *hSession, const char GNUC_UNUSED(*arg)) { \
		return fn(hSession); \
	}

DEFINE_ACTION_ADAPTER(lib3270_session_disconnect)
DEFINE_ACTION_ADAPTER(lib3270_cursor_up)
DEFINE_ACTION_ADAPTER(lib3270_cursor_down)
DEFINE_ACTION_ADAPTER(lib3270_cursor_left)
DEFINE_ACTION_ADAPTER(lib3270_cursor_right)
DEFINE_ACTION_ADAPTER(lib3270_newline)
DEFINE_ACTION_ADAPTER(lib3270_previousword)
DEFINE_ACTION_ADAPTER(lib3270_nextword)
DEFINE_ACTION_ADAPTER(lib3270_select_all)
DEFINE_ACTION_ADAPTER(lib3270_unselect)
DEFINE_ACTION_ADAPTER(lib3270_reselect)
DEFINE_ACTION_ADAPTER(lib3270_select_word)
DEFINE_ACTION_ADAPTER(lib3270_select_field)
DEFINE_ACTION_ADAPTER(lib3270_fieldend)
DEFINE_ACTION_ADAPTER(lib3270_firstfield)
DEFINE_ACTION_ADAPTER(lib3270_nextfield)
DEFINE_ACTION_ADAPTER(lib3270_previousfield)
DEFINE_ACTION_ADAPTER(lib3270_deleteword)
DEFINE_ACTION_ADAPTER(lib3270_deletefield)
DEFINE_ACTION_ADAPTER(lib3270_eraseinput)
DEFINE_ACTION_ADAPTER(lib3270_eraseeof)
DEFINE_ACTION_ADAPTER(lib3270_eraseeol)
DEFINE_ACTION_ADAPTER(lib3270_erase)
DEFINE_ACTION_ADAPTER(lib3270_keyboard_clear_aid_key)
DEFINE_ACTION_ADAPTER(lib3270_enter)
DEFINE_ACTION_ADAPTER(lib3270_kybdreset)
DEFINE_ACTION_ADAPTER(lib3270_delete)
DEFINE_ACTION_ADAPTER(lib3270_dup)
DEFINE_ACTION_ADAPTER(lib3270_fieldmark)
DEFINE_ACTION_ADAPTER(lib3270_backspace)
DEFINE_ACTION_ADAPTER(lib3270_attn)
DEFINE_ACTION_ADAPTER(lib3270_break)
DEFINE_ACTION_ADAPTER(lib3270_paste_next)
DEFINE_ACTION_ADAPTER(lib3270_sysreq)
DEFINE_ACTION_ADAPTER(lib3270_screen_display_pattern)
DEFINE_ACTION_ADAPTER(lib3270_screen_display_charset)

#undef DEFINE_ACTION_ADAPTER

///
/// @brief Get LIB3270 action table;
///
const LIB3270_ACTION * lib3270_get_actions() {

	static const LIB3270_ACTION actions[] = {
		//
		// Network actions
		//
		{
			.name = "connect",
			.type = LIB3270_ACTION_TYPE_NETWORK,

			.icon = "connect",
			.label = N_( "_Reconnect" ),
			.summary = N_( "Connect again to the same host" ),
			.description = N_( "Open the connection again using the address you used last time." ),
			.activate = connect_host,

			.group = LIB3270_ACTION_GROUP_OFFLINE,
			.activatable = lib3270_allow_connect
		},

		{
			.name = "disconnect",
			.type = LIB3270_ACTION_TYPE_NETWORK,

			.icon = "disconnect",
			.label = N_( "_Disconnect" ),
			.summary = N_( "Disconnect from the host" ),
			.description = N_( "End the current connection. You can reconnect later with the same address." ),
			.activate = lib3270_session_disconnect_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		//
		// Navigation actions
		//
		{
			.name = "ArrowUp",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "Up,KP_Up",
			.icon = "go-up",
			.label = N_("Up"),
			.summary = N_( "Move the cursor up" ),
			.description = N_( "Move the cursor up one row. From the top row it continues at the bottom." ),
			.activate = lib3270_cursor_up_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "ArrowDown",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "Down,KP_Down",
			.icon = "go-down",
			.label = N_("Down"),
			.summary = N_( "Move the cursor down" ),
			.description = N_( "Move the cursor down one row. From the bottom row it continues at the top." ),
			.activate = lib3270_cursor_down_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "ArrowLeft",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "Left,KP_Left",
			.icon = "go-previous",
			.label = N_("Left"),
			.summary = N_( "Move the cursor left" ),
			.description = N_( "Move the cursor one position to the left. At the start of a line it continues at the end of the line above." ),
			.activate = lib3270_cursor_left_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "ArrowRight",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "Right,KP_Right",
			.icon = "go-next",
			.label = N_("Right"),
			.summary = N_( "Move the cursor right" ),
			.description = N_( "Move the cursor one position to the right. At the end of a line it continues at the start of the line below." ),
			.activate = lib3270_cursor_right_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "newline",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "Control_R",
			.icon = NULL,
			.label = N_("New line"),
			.summary = N_( "Move to the next line" ),
			.description = N_( "Move the cursor to the beginning of the next line, or to the next place you can type if that spot is locked." ),
			.activate = lib3270_newline_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "previous-word",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "<Primary>Left",
			.label = N_("Previous word"),
			.summary = N_( "Move to the previous word" ),
			.description = N_( "Move the cursor to the beginning of the previous word you can type in." ),
			.activate = lib3270_previousword_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "next-word",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "<Primary>Right",
			.icon = NULL,
			.label = N_("Next word"),
			.summary = N_( "Move to the next word" ),
			.description = N_( "Move the cursor to the beginning of the next word you can type in." ),
			.activate = lib3270_nextword_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "paste-from-file",
			.type = LIB3270_ACTION_TYPE_FILE,

			.icon = "document-load",
			.label = N_("Paste from file"),
			.summary = N_( "Type the contents of a text file" ),
			.description = N_( "Choose a text file and enter its contents on the screen, starting at the cursor." ),
			.activate = paste_file,

			.group = LIB3270_ACTION_GROUP_LOCK_STATE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		//
		// Selection actions
		//
		{
			.name = "select-all",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Primary>a",
			.icon = "edit-select-all",
			.label = N_( "Select all" ),
			.summary = N_( "Select the whole screen" ),
			.description = N_( "Highlight every character on the screen so you can copy it." ),
			.activate = lib3270_select_all_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "unselect",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Primary>u",
			.icon = NULL,
			.label = N_( "Remove selection" ),
			.summary = N_( "Clear the highlight" ),
			.description = N_( "Remove the highlight from the text you selected." ),
			.activate = lib3270_unselect_action,

			.group = LIB3270_ACTION_GROUP_SELECTION,
			.activatable = lib3270_get_has_selection
		},

		{
			.name = "reselect",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Primary>r",
			.icon = NULL,
			.label = N_( "Reselect" ),
			.summary = N_( "Bring back the last selection" ),
			.description = N_( "Highlight the same area again after the selection was cleared." ),
			.activate = lib3270_reselect_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "select-word",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.label = N_( "Select word" ),
			.summary = N_( "Select the word at the cursor" ),
			.description = N_( "Highlight the word under the cursor." ),
			.activate = lib3270_select_word_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "select-up",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Shift>Up",
			.icon = NULL,
			.label = N_( "Select up" ),
			.summary = N_( "Extend the selection upward" ),
			.description = N_( "Move the cursor up one row and add that position to the highlight." ),
			.activate = select_up,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "select-down",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Shift>Down",
			.icon = NULL,
			.label = N_( "Select down" ),
			.summary = N_( "Extend the selection downward" ),
			.description = N_( "Move the cursor down one row and add that position to the highlight." ),
			.activate = select_down,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "select-left",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Shift>Left",
			.icon = NULL,
			.label = N_( "Select left" ),
			.summary = N_( "Extend the selection to the left" ),
			.description = N_( "Move the cursor one position left and add that position to the highlight." ),
			.activate = select_left,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "select-right",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Shift>Right",
			.icon = NULL,
			.label = N_( "Select right" ),
			.summary = N_( "Extend the selection to the right" ),
			.description = N_( "Move the cursor one position right and add that position to the highlight." ),
			.activate = select_right,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "selection-up",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Alt>Up",
			.icon = NULL,
			.label = N_( "Move selection up" ),
			.summary = N_( "Slide the highlight up" ),
			.description = N_( "Move the highlighted area up one row. The text on the screen stays where it is." ),
			.activate = selection_up,

			.group = LIB3270_ACTION_GROUP_SELECTION,
			.activatable = lib3270_get_has_selection
		},

		{
			.name = "selection-down",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Alt>Down",
			.icon = NULL,
			.label = N_( "Move selection down" ),
			.summary = N_( "Slide the highlight down" ),
			.description = N_( "Move the highlighted area down one row. The text on the screen stays where it is." ),
			.activate = selection_down,

			.group = LIB3270_ACTION_GROUP_SELECTION,
			.activatable = lib3270_get_has_selection
		},

		{
			.name = "selection-left",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Alt>Left",
			.icon = NULL,
			.label = N_( "Move selection left" ),
			.summary = N_( "Slide the highlight left" ),
			.description = N_( "Move the highlighted area one position to the left. The text on the screen stays where it is." ),
			.activate = selection_left,

			.group = LIB3270_ACTION_GROUP_SELECTION,
			.activatable = lib3270_get_has_selection
		},

		{
			.name = "selection-right",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Alt>Right",
			.icon = NULL,
			.label = N_( "Move selection right" ),
			.summary = N_( "Slide the highlight right" ),
			.description = N_( "Move the highlighted area one position to the right. The text on the screen stays where it is." ),
			.activate = selection_right,
			.activatable = lib3270_get_has_selection

		},

		//
		// Field actions.
		//
		{
			.name = "select-field",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<Primary>f",
			.icon = NULL,
			.label = N_( "Select field" ),
			.summary = N_( "Select the current field" ),
			.description = N_( "Highlight the field that contains the cursor." ),
			.activate = lib3270_select_field_action,

			.group = LIB3270_ACTION_GROUP_FORMATTED,
			.activatable = lib3270_screen_is_formatted
		},


		{
			.name = "field-end",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.label = N_("End of field"),
			.summary = N_( "Move to the end of what you typed" ),
			.description = N_( "Move the cursor to the first blank after the last character in this field. If the field is full, the cursor stays on the last character." ),
			.activate = lib3270_fieldend_action,

			.group = LIB3270_ACTION_GROUP_FORMATTED,
			.activatable = lib3270_screen_is_formatted
		},

		{
			.name = "first-field",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "Home",
			.icon = "go-first",
			.label = N_("First field"),
			.summary = N_( "Move to the first field you can type in" ),
			.description = N_( "Move the cursor to the first place on the screen where typing is allowed." ),
			.activate = lib3270_firstfield_action,

			.group = LIB3270_ACTION_GROUP_FORMATTED,
			.activatable = lib3270_screen_is_formatted
		},

		{
			.name = "next-field",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "Tab",
			.icon = "go-next",
			.label = N_("Next field"),
			.summary = N_( "Move to the next field you can type in" ),
			.description = N_( "Move the cursor to the next place on the screen where typing is allowed." ),
			.activate = lib3270_nextfield_action,

			.group = LIB3270_ACTION_GROUP_FORMATTED,
			.activatable = lib3270_screen_is_formatted
		},

		{
			.name = "previous-field",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "<Shift>ISO_Left_Tab",
			.icon = "go-previous",
			.label = N_("Previous field"),
			.summary = N_( "Move to the previous field you can type in" ),
			.description = N_( "Move the cursor back to the previous place on the screen where typing is allowed." ),
			.activate = lib3270_previousfield_action,

			.group = LIB3270_ACTION_GROUP_FORMATTED,
			.activatable = lib3270_screen_is_formatted
		},


		//
		// Erase actions.
		//
		{
			.name = "delete-word",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.keys = "<Primary>w",
			.icon = NULL,
			.label = N_("Delete word"),
			.summary = N_( "Delete the word before the cursor" ),
			.description = N_( "Erase the word to the left of the cursor, including the blank space in front of it." ),
			.activate = lib3270_deleteword_action,

			.group = LIB3270_ACTION_GROUP_LOCK_STATE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "delete-field",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.label = N_( "Delete field" ),
			.summary = N_( "Clear the current field" ),
			.description = N_( "Erase everything in the field and leave the cursor at the start of it." ),
			.activate = lib3270_deletefield_action,

			.group = LIB3270_ACTION_GROUP_FORMATTED,
			.activatable = lib3270_screen_is_formatted
		},


		{
			.name = "erase-input",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.icon = "edit-clear",
			.label = N_("Erase input"),
			.summary = N_( "Clear everything you can type" ),
			.description = N_( "Erase every field you are allowed to change, and move the cursor to the first of them. Text you cannot change is left as it is." ),
			.activate = lib3270_eraseinput_action,

			.group = LIB3270_ACTION_GROUP_FORMATTED,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "erase-eof",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "End",
			.icon = NULL,
			.label = N_( "Erase to end of field" ),
			.summary = N_( "Erase from the cursor to the end of the field" ),
			.description = N_( "Clear the rest of this field, starting at the cursor. The cursor stays where it is." ),
			.activate = lib3270_eraseeof_action,

			.group = LIB3270_ACTION_GROUP_FORMATTED,
			.activatable = lib3270_screen_is_formatted
		},

		{
			.name = "erase-eol",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.label = N_( "Erase to end of line" ),
			.summary = N_( "Erase from the cursor to the end of the line" ),
			.description = N_( "Clear the rest of this line, starting at the cursor. The cursor stays where it is." ),
			.activate = lib3270_eraseeol_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "erase",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "BackSpace",
			.icon = NULL,
			.label = N_("Erase"),
			.summary = N_( "Erase the previous character" ),
			.description = N_( "Move the cursor back one position and delete the character that was there." ),
			.activate = lib3270_erase_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "clear",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "<Alt>F1",
			.icon = "edit-clear-all",
			.label = N_("Clear"),
			.summary = N_( "Clear the screen" ),
			.description = N_( "Erase the whole screen and tell the host that you pressed Clear." ),
			.activate = lib3270_keyboard_clear_aid_key_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		//
		// Keyboard actions
		//
		{
			.name = "enter",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "enter",
			.icon = "ok",
			.label = N_("Enter"),
			.summary = N_( "Send the screen to the host" ),
			.description = N_( "Send what you have typed and wait for the host to answer." ),
			.activate = lib3270_enter_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},


		{
			.name = "kybdreset",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "Escape",
			.icon = NULL,
			.label = N_("Reset keyboard"),
			.summary = N_( "Unlock the keyboard" ),
			.description = N_( "Clear a stuck keyboard and remove the current selection so you can type again." ),
			.activate = lib3270_kybdreset_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},


		{
			.name = "delete",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "Delete",
			.icon = NULL,
			.label = N_("Delete"),
			.summary = N_( "Delete the character at the cursor" ),
			.description = N_( "Remove the character under the cursor and shift the rest of the field to the left." ),
			.activate = lib3270_delete_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "dup",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "<Shift>KP_Multiply",
			.icon = NULL,
			.label = N_("Duplicate"),
			.summary = N_( "Copy the rest of the field from the previous record" ),
			.description = N_( "Mark the remainder of this field as a copy of the same field in the previous record, then move to the next field." ),
			.activate = lib3270_dup_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "fieldmark",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "<Shift>Home",
			.icon = NULL,
			.label = N_("Field mark"),
			.summary = N_( "Insert a field mark" ),
			.description = N_( "Type a field-mark character at the cursor. The host uses it to separate values inside a field." ),
			.activate = lib3270_fieldmark_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "backspace",
			.type = LIB3270_ACTION_TYPE_NAVIGATION,

			.label = N_("Backspace"),
			.summary = N_( "Move back one character" ),
			.description = N_( "Move the cursor one position to the left. The character stays on the screen." ),
			.activate = lib3270_backspace_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "attn",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "<shift>Escape",
			.icon = NULL,
			.label = N_("Attention"),
			.summary = N_( "Ask the host to interrupt" ),
			.description = N_( "Signal the host to stop what it is doing and pay attention to the terminal." ),
			.activate = lib3270_attn_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "break",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.label = N_("Break"),
			.summary = N_( "Send a break to the host" ),
			.description = N_( "Interrupt the host with a break signal." ),
			.activate = lib3270_break_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_is_connected
		},

		{
			.name = "paste-next",
			.type = LIB3270_ACTION_TYPE_SELECTION,

			.keys = "<shift><alt>v",
			.icon = "edit-paste",
			.label = N_( "Paste remainder" ),
			.summary = N_( "Paste the text that did not fit" ),
			.description = N_( "Continue a paste that ran out of room, typing the leftover text at the cursor." ),
			.activate = lib3270_paste_next_action,

			.group = LIB3270_ACTION_GROUP_LOCK_STATE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "sysreq",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "<shift>Print",
			.icon = NULL,
			.label = N_( "System request" ),
			.summary = N_( "Ask the system for attention" ),
			.description = N_( "Send a system request, for example to switch between the application and the system screen." ),
			.activate = lib3270_sysreq_action,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		//
		// Test actions
		//

		{
			.name = "testpattern",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.label = N_("Test pattern"),
			.summary = N_( "Fill the screen with a sample pattern" ),
			.description = N_( "Show letters, lines, and colors so you can check that the display looks right. Available only while disconnected." ),
			.activate = lib3270_screen_display_pattern_action,

			.group = LIB3270_ACTION_GROUP_OFFLINE,
			.activatable = lib3270_is_disconnected
		},

		{
			.name = "charsettable",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.label = N_( "Character set" ),
			.summary = N_( "Show the current character set" ),
			.description = N_( "Fill the screen with the letters, numbers, and symbols of the character set in use. Available only while disconnected." ),
			.activate = lib3270_screen_display_charset_action,

			.group = LIB3270_ACTION_GROUP_OFFLINE,
			.activatable = lib3270_is_disconnected
		},

		//
		// PFKey actions
		//
		{
			.name = "pf",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.icon = NULL,
			.label = N_("PFKey"),
			.summary = N_( "Send a program function key" ),
			.description = N_( "Tell the host you pressed one of PF1 through PF24. Give the key number. What happens next depends on the application." ),
			.activate = pfkey,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		//
		// PAKey Actions
		//
		{
			.name = "pa",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.icon = NULL,
			.label = N_("PAKey"),
			.summary = N_( "Send a program attention key" ),
			.description = N_( "Tell the host you pressed one of PA1 through PA3. Give the key number. What happens next depends on the application." ),
			.activate = pakey,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "PA1",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "<Alt>1",
			.icon = NULL,
			.label = N_("PA1"),
			.summary = N_( "Send program attention 1" ),
			.description = N_( "Tell the host you pressed PA1. What happens next depends on the application." ),
			.activate = pa1,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "PA2",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "<Alt>2",
			.icon = NULL,
			.label = N_("PA2"),
			.summary = N_( "Send program attention 2" ),
			.description = N_( "Tell the host you pressed PA2. What happens next depends on the application." ),
			.activate = pa2,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		{
			.name = "PA3",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.keys = "<Alt>3",
			.icon = NULL,
			.label = N_("PA3"),
			.summary = N_( "Send program attention 3" ),
			.description = N_( "Tell the host you pressed PA3. What happens next depends on the application." ),
			.activate = pa3,

			.group = LIB3270_ACTION_GROUP_ONLINE,
			.activatable = lib3270_keyboard_is_unlocked
		},

		//
		// Misc Actions
		//
		{
			.name = "script",
			.type = LIB3270_ACTION_TYPE_GENERIC,

			.label = N_("Script"),
			.summary = N_( "Run a script file" ),
			.description = N_( "Run the steps in a plain text file from the top to the bottom. Give the file name. If a script is already running, this one does not start." ),
			.activate = lib3270_session_run_script_file,

			.group = LIB3270_ACTION_GROUP_NONE,
			.activatable = default_activatable_state
		},

		//
		// End of list
		//
		{
			.name = NULL,
		}
	};

	return actions;
}

LIB3270_EXPORT int lib3270_action_group_get_activatable(const H3270 *hSession, const LIB3270_ACTION_GROUP group) {

	static const struct {
		int (*get)(const H3270 *);
	} activatable[LIB3270_ACTION_GROUP_CUSTOM] = {
		{ default_activatable_state		},	// LIB3270_ACTION_GROUP_NONE
		{ lib3270_is_connected			},	// LIB3270_ACTION_GROUP_ONLINE
		{ lib3270_is_disconnected		},	// LIB3270_ACTION_GROUP_OFFLINE
		{ lib3270_get_has_selection		},	// LIB3270_ACTION_GROUP_SELECTION
		{ lib3270_keyboard_is_unlocked	},	// LIB3270_ACTION_GROUP_LOCK_STATE
		{ lib3270_screen_is_formatted			},	// LIB3270_ACTION_GROUP_FORMATTED
		{ lib3270_get_has_copy			},	// LIB3270_ACTION_GROUP_COPY
	};

	if(hSession && group < (sizeof(activatable)/sizeof(activatable[0]))) {
		return activatable[group].get(hSession);
	}

	return 0;

}
