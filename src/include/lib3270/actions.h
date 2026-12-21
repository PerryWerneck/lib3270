/*
 * Software pw3270, desenvolvido com base nos códigos fontes do WC3270  e X3270
 * (Paul Mattes Paul.Mattes@usa.net), de emulação de terminal 3270 para acesso a
 * aplicativos mainframe. Registro no INPI sob o nome G3270. Registro no INPI sob o nome G3270.
 *
 * Copyright (C) <2008> <Banco do Brasil S.A.>
 *
 * Este programa é software livre. Você pode redistribuí-lo e/ou modificá-lo sob
 * os termos da GPL v.2 - Licença Pública Geral  GNU,  conforme  publicado  pela
 * Free Software Foundation.
 *
 * Este programa é distribuído na expectativa de  ser  útil,  mas  SEM  QUALQUER
 * GARANTIA; sem mesmo a garantia implícita de COMERCIALIZAÇÃO ou  de  ADEQUAÇÃO
 * A QUALQUER PROPÓSITO EM PARTICULAR. Consulte a Licença Pública Geral GNU para
 * obter mais detalhes.
 *
 * Você deve ter recebido uma cópia da Licença Pública Geral GNU junto com este
 * programa; se não, escreva para a Free Software Foundation, Inc., 51 Franklin
 * St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Contatos:
 *
 * perry.werneck@gmail.com	(Alexandre Perry de Souza Werneck)
 * erico.mendonca@gmail.com	(Erico Mascarenhas Mendonça)
 *
 */

#pragma once
#include <lib3270/properties.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum _lib3270_action_type {
	LIB3270_ACTION_TYPE_GENERIC,				///< @brief Generic action.
	LIB3270_ACTION_TYPE_NAVIGATION,				///< @brief Cursor and field navigation.
	LIB3270_ACTION_TYPE_NETWORK,				///< @brief Connection action.
	LIB3270_ACTION_TYPE_SELECTION,				///< @brief Clipboard action.
	LIB3270_ACTION_TYPE_FILE,					///< @brief File load/save.
	LIB3270_ACTION_TYPE_PRINTER,				///< @brief Printer actions.

	LIB3270_ACTION_CUSTOM						///< @brief Custom action/Number of actions.
} LIB3270_ACTION_TYPE;

/// @brief Action groups.
typedef enum _lib3270_action_group {
	LIB3270_ACTION_GROUP_NONE,					///< @brief Simple action, no signals os special treatment.
	LIB3270_ACTION_GROUP_ONLINE,				///< @brief Action requires online state.
	LIB3270_ACTION_GROUP_OFFLINE,				///< @brief Action requires offline state.
	LIB3270_ACTION_GROUP_SELECTION,				///< @brief Action depends on selection.
	LIB3270_ACTION_GROUP_LOCK_STATE,			///< @brief Action depends on keyboard lock state.
	LIB3270_ACTION_GROUP_FORMATTED,				///< @brief Action depends on a formatted screen.
	LIB3270_ACTION_GROUP_COPY,					///< @brief Action depends on stored string.

	LIB3270_ACTION_GROUP_CUSTOM					///< @brief Custom group/Number of groups.
} LIB3270_ACTION_GROUP;

typedef struct _lib3270_action {
	const char * name;									///< @brief The action name.
	const char * label;									///< @brief The action label.
	const char * icon;									///< @brief The action icon.
	const char * summary;								///< @brief Action summary.
	const char * description;							///< @brief Action description.

	LIB3270_ACTION_GROUP group;							///< @brief Action group.
	LIB3270_ACTION_TYPE type;							///< @brief Action type.

	int (*activate)(H3270 *hSession, const char *arg);	///< @brief lib3270 associated method.
	int (*activatable)(const H3270 *);					///< @brief Is the action activatable?

	const char *keys;									///< @brief Default accelerators (or NULL if no default).
} LIB3270_ACTION;

/**
 * @brief Query if the action group can be activated.
 *
 * @param hSession	TN3270 Session handle.
 * @param group		The group to listen.
 *
 * @return The current state of the group.
 *
 */
LIB3270_EXPORT int lib3270_action_group_get_activatable(const H3270 *hSession, const LIB3270_ACTION_GROUP group);

///
/// @brief Notify action group.
///
LIB3270_EXPORT void lib3270_action_group_notify(H3270 *hSession, LIB3270_ACTION_GROUP group);

/**
 * @brief Register an action group listener.
 *
 * @param hSession	TN3270 Session handle.
 * @param group		The group to listen.
 * @param func		Callback for group events.
 * @param data		Argument data for callback.
 *
 * @return Listener ID (for removal) or NULL if error.
 *
 */
LIB3270_EXPORT const void * lib3270_register_action_group_listener(H3270 *hSession, LIB3270_ACTION_GROUP group, void (*func)(H3270 *, void *),void *data);

/**
 * @brief Unregister an action group listener.
 *
 * @param hSession	TN3270 Session handle.
 * @param group		The group to listen.
 * @param id		ID of the listener to remove.
 *
 */
LIB3270_EXPORT void lib3270_unregister_action_group_listener(H3270 *hSession, LIB3270_ACTION_GROUP group, const void *id);

/**
 *
 * @brief Call lib3270 action by name.
 *
 * @param hSession	TN3270 Session handle.
 * @param name	Name of the action to call.
 * @param arg	Optional argument for the action, or NULL.
 *
 * @return The action return code.
 *
 * @retval ENOENT	Can't find action with the supplied name.
 * @retval EPERM	Action is disabled.
 * @retval ENOTSUP	Action name is invalid.
 *
 */
LIB3270_EXPORT int lib3270_activate_by_name(H3270 *hSession, const char *name, const char *arg);

/**
 * @brief activate an action.
 *
 * @param action	Pointer to the action descriptor
 * @param hSession	TN3270 Session handle.
 * @param arg	Optional argument for the action, or NULL.
 *
 * @return The action return code.
 *
 * @retval EPERM	Action is disabled.
 *
 */
LIB3270_EXPORT int lib3270_action_activate(const LIB3270_ACTION *action, H3270 *hSession, const char *arg);

/**
 * @brief Check if the action is activatable
 *
 * @param action	Pointer to the action descriptor
 * @param hSession	TN3270 Session handle.
 *
 * @return Non zero if action is activatable.
 *
 */
LIB3270_EXPORT int lib3270_action_is_activatable(const LIB3270_ACTION *action, H3270 *hSession);

/**
 *
 * @brief Send an "Enter" action.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_enter(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 * @param keycode	Number of the pfkey to activate.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_pfkey(H3270 *hSession, int keycode);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 * @param keycode	Number of the pakey to activate.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_pakey(H3270 *hSession, int keycode);

/**
 *
 * @brief Cursor up 1 position.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_cursor_up(H3270 *hSession);

/**
 *
 * @brief Cursor down 1 position.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_cursor_down(H3270 *hSession);

/**
 *
 * @brief Cursor left 1 position.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_cursor_left(H3270 *hSession);

/**
 *
 * @brief Cursor right 1 position.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_cursor_right(H3270 *hSession);

/**
 *
 * @brief Cursor to first field on next line or any lines after that.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_newline(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_kybdreset(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_eraseinput(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_select_field(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_select_all(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_unselect(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_reselect(H3270 *hSession);

/**
 *
 * @brief Erase End Of Field Key.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_eraseeof(H3270 *hSession);

/**
 *
 * @brief Erase End Of Line Key.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_eraseeol(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_erase(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_delete(H3270 *hSession);

/**
 *
 * @brief DUP key
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_dup(H3270 *hSession);

/**
 *
 * @brief FM key
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_fieldmark(H3270 *hSession);

/**
 *
 * @brief 3270-style backspace.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_backspace(H3270 *hSession);

/**
 *
 * @brief Cursor to previous word.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_previousword(H3270 *hSession);

/**
 *
 * @brief Cursor to next unprotected word.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_nextword(H3270 *hSession);

/**
 *
 * @brief Move the cursor to the first blank after the last nonblank in the field.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_fieldend(H3270 *hSession);

/**
 *
 * @brief Move to first unprotected field on screen.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_firstfield(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_nextfield(H3270 *hSession);

/**
 *
 * @brief Tab backward to previous field.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_previousfield(H3270 *hSession);

/**
 *
 * @brief ATTN key, per RFC 2355.  Sends IP, regardless.
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_attn(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_break(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_paste_next(H3270 *hSession);

/**
 *
 * @brief Backspaces the cursor until it hits the front of a word (does a ^W).
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_deleteword(H3270 *hSession);

/**
 *
 * @brief Delete field key (does a ^U).
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_deletefield(H3270 *hSession);

/**
 *
 * @brief
 *
 * @param hSession	TN3270 Session handle.
 *
 * @return 0 if Ok, non zero if not (sets errno)
 *
 */
LIB3270_EXPORT int lib3270_sysreq(H3270 *hSession);

/**
 * @brief Get lib3270 action by name.
 *
 * @return Action descriptor or NULL if failed (sets errno).
 *
 */
LIB3270_EXPORT const LIB3270_ACTION * lib3270_action_get_by_name(const char *name);

/**
 *
 * @brief Get lib3270 action table.
 *
 * @return Array with all the supported actions.
 */
LIB3270_EXPORT const LIB3270_ACTION * lib3270_get_actions();

#ifdef __cplusplus
}
#endif
