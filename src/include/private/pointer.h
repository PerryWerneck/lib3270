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
 #include <private/session.h>
 #include <lib3270/pointer.h>
 #include <lib3270/callbacks.h>
 
  __attribute__((always_inline)) inline void pointer_locked(H3270 *hSession) {
	hSession->cbk.pointer_mode(hSession,LIB3270_POINTER_LOCKED);
 }

 __attribute__((always_inline)) inline void pointer_waiting(H3270 *hSession) {
	hSession->cbk.pointer_mode(hSession,LIB3270_POINTER_WAITING);
 }

 __attribute__((always_inline)) inline void pointer_unlocked(H3270 *hSession) {
 	hSession->cbk.pointer_mode(hSession,LIB3270_POINTER_UNLOCKED);
 }
 
