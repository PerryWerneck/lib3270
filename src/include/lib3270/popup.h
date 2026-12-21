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

#pragma once
#include <lib3270/defs.h>
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Notification message types.
typedef enum _LIB3270_POPUP_TYPE {

	// Standard dialog types
	LIB3270_POPUP_TYPE_INFO				= 0x0001,	///< @brief Simple information dialog (dialog-information).
	LIB3270_POPUP_TYPE_WARNING			= 0x0002,	///< @brief Warning message (dialog-warning).
	LIB3270_POPUP_TYPE_ERROR			= 0x0003,	///< @brief Error message (dialog-error).
	LIB3270_POPUP_TYPE_NETWORK			= 0x0010,	///< @brief Network related messages
	LIB3270_POPUP_TYPE_CONNECTION		= 0x0020,	///< @brief Connection related messages (network-server).
	LIB3270_POPUP_TYPE_NETWORK_ERROR	= 0x0013,	///< @brief Network related messages (network-error)

	// SSL message types
	LIB3270_POPUP_TYPE_SECURITY_NONE	= 0x0100,	///< @brief No TLS/SSL.
	LIB3270_POPUP_TYPE_SECURITY_LOW		= 0x0200,	///< @brief Low security level (security-low).
	LIB3270_POPUP_TYPE_SECURITY_MEDIUM	= 0x0300,	///< @brief Medium security level (security-medium).
	LIB3270_POPUP_TYPE_SECURITY_HIGH	= 0x0400,	///< @brief High security level (security-high).

	// Dialog buttons.
	LIB3270_POPUP_TYPE_ALLOW_RECONNECT	= 0x1000,	///< @brief Connection related messages (allow 'Reconnect' button).
	LIB3270_POPUP_TYPE_CRITICAL			= 0x2000,	///< @brief Critical error, user can abort application.

	// Network related messages.
	LIB3270_POPUP_TYPE_CONNECTION_ERROR	= 0x3023,	///< @brief Connection error (icon 'network-server', button 'reconnect').
	LIB3270_POPUP_TYPE_NETWORK_IO_ERROR	= 0x3013,	///< @brief Network I/O error (icon 'network-error', button 'reconnect').
	LIB3270_POPUP_TYPE_DISCONNECTED		= 0x3013,	///< @brief Network disconnected (icon 'network-error', button 'reconnect').

	// TLS/SSL related messages.
	LIB3270_POPUP_TYPE_TLS_ERROR		= 0x3123,	///< @brief TLS/SSL connection error (icon 'network-server', button 'reconnect').
	LIB3270_POPUP_TYPE_NO_TLS			= 0x8103,	///< @brief No TLS/SSL support (security-low).

} LIB3270_POPUP_TYPE;

/// @brief Popup descriptor
typedef struct _LIB3270_POPUP {
	LIB3270_POPUP_TYPE type;
	const char * name;		///< @brief popup name.
	const char * icon;		///< @brief Icon name from https://specifications.freedesktop.org/icon-naming-spec/icon-naming-spec-latest.html
	const char * title;		///< @brief popup title.
	const char * summary;	///< @brief Summary.
	const char * body;		///< @brief More detailed description, can be NULL
} LIB3270_POPUP;

///
/// @brief Pop up an error dialog, based on an error number.
///
/// @param hSession	Session handle
/// @param errn		Error number (errno).
/// @param fmt		Message format
/// @param ...		Arguments for message
LIB3270_EXPORT void lib3270_popup_an_errno(H3270 *hSession, int errn, const char *fmt, ...);

LIB3270_EXPORT void lib3270_popup_dialog(H3270 *session, LIB3270_POPUP_TYPE id, const char *title, const char *message, const char *fmt, ...);

LIB3270_EXPORT void lib3270_popup_va(H3270 *session, LIB3270_POPUP_TYPE id, const char *title, const char *message, const char *fmt, va_list);

///
/// @brief Clone popup object.
///
/// @param origin	Original popup definition.
///
/// @return New popup object (release it with lib3270_free).
LIB3270_EXPORT LIB3270_POPUP * lib3270_popup_clone(const LIB3270_POPUP *origin);

///
/// @brief Clone popup object replacing the body contents.
///
/// @param origin	Original popup definition.
/// @param fmt		Printf formatting string.
///
/// @return New popup object with the body replaced (release it with free).
LIB3270_EXPORT LIB3270_POPUP * lib3270_popup_clone_printf(const LIB3270_POPUP *origin, const char *fmt, ...);

///
/// @brief Show popup.
///
/// @param hSession	TN3270 Session handle.
/// @param popup Popup descriptor.
/// @return 0 if ok, non zero if failed.
/// @retval ENOTSUP no popup suppor on backend.
LIB3270_EXPORT int lib3270_popup_present(H3270 *hSession, const LIB3270_POPUP *popup);

///
/// @brief Emit popup message.
///
/// @param hSession	TN3270 Session handle.
/// @param popup Popup descriptor.
LIB3270_EXPORT void lib3270_popup_async(H3270 *hSession, const LIB3270_POPUP *popup);

/// @brief Auto cleanup method (for use with lib3270_autoptr).
LIB3270_EXPORT void lib3270_autoptr_cleanup_LIB3270_POPUP(LIB3270_POPUP **ptr);

#ifdef __cplusplus
}
#endif
