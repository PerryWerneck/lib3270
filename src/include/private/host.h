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

#pragma once

#include <config.h>
#include <lib3270/defs.h>

#include <lib3270.h>

/// @brief Set the session connection state.
///
/// Updates @p hSession's LIB3270_CSTATE and invokes the session callbacks for
/// the new state. When the overall connected or disconnected status changes,
/// the corresponding online or offline action group is notified.
///
/// @param hSession Session handle.
/// @param cstate New connection state.
///
/// @return Non-zero if the connection state changed.
/// @retval 0 The connection state was already @p cstate.
/// @retval 1 The connection state changed.
LIB3270_INTERNAL int set_cstate(H3270 *hSession, LIB3270_CSTATE cstate);

/// @brief Notify registered listeners of a state change.
///
/// Calls all callbacks registered for @p tx with @p mode and the listener's
/// userdata.
///
/// @param hSession Session handle.
/// @param tx State identifier.
/// @param mode State-specific value passed to the listeners.
LIB3270_INTERNAL void notify_new_state(H3270 *hSession, LIB3270_STATE tx, int mode);

LIB3270_INTERNAL void host_in3270(H3270 *session, LIB3270_CSTATE);


