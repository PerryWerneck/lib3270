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

#pragma once
#include <lib3270/defs.h>

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Host types.
typedef enum lib3270_host_type {
	LIB3270_HOST_OTHER		= 0x0000,	///< @brief Other.
	LIB3270_HOST_AS400		= 0x0001,	///< @brief AS400 host - Prefix every PF with PA1
	LIB3270_HOST_TSO		= 0x0002,	///< @brief Host is TSO
	LIB3270_HOST_S390		= 0x0006,	///< @brief Host is S390 (TSO included)
} LIB3270_HOST_TYPE;

#define LIB3270_HOSTTYPE_DEFAULT LIB3270_HOST_S390

typedef struct _LIB3270_HOST_TYPE_entry {
	LIB3270_HOST_TYPE	  type;
	const char			* name;
	const char			* description;
	const char			* tooltip;
} LIB3270_HOST_TYPE_ENTRY;

/// @brief Get host type.
/// @param hSession	Session handle.
LIB3270_EXPORT LIB3270_HOST_TYPE lib3270_host_get_type(const H3270 *hSession);

/// @brief Get host type name.
/// @param hSession Session handle.
LIB3270_EXPORT const char * lib3270_host_get_type_name(const H3270 *hSession);

/// @brief Set URL for the connect/reconnect operations.
/// @param hSession Session handle.
/// @param url URL of host to set in the format tn3270://hostname:port or tn3270s://hostname:port (NULL for the default one).
/// @return 0 if ok, error code if not.
LIB3270_EXPORT int lib3270_host_set_url(H3270 *hSession, const char *url);

/// @brief Get HOST URL.
/// @return TN3270 Connection URL.
LIB3270_EXPORT const char * lib3270_host_get_url(const H3270 *hSession);

LIB3270_EXPORT int lib3270_host_set_type(H3270 *hSession, LIB3270_HOST_TYPE opt);

LIB3270_EXPORT LIB3270_HOST_TYPE lib3270_host_parse_type(const char *name);

LIB3270_EXPORT const LIB3270_HOST_TYPE_ENTRY * lib3270_host_get_options(void);

/// @brief The host is TSO?
/// @param hSession	Session Handle
/// @return Non zero if the host is TSO.
LIB3270_EXPORT int lib3270_host_is_tso(const H3270 *hSession);

LIB3270_EXPORT int lib3270_host_set_tso(H3270 *hSession, int on);

/// @brief Host is AS400 (Prefix every PF with PA1).
/// @param hSession	Session Handle
/// @return Non zero if the host is AS400.
LIB3270_EXPORT int lib3270_host_is_as400(const H3270 *hSession);

LIB3270_EXPORT int lib3270_host_set_as400(H3270 *hSession, int on);

#ifdef __cplusplus
}
#endif
