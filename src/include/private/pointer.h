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

  /**
  * @brief Pointer modes.
  *
  * Pointer modes set by library; an application can use it
  * as a hint to change the mouse pointer based on connection status.
  *
  */
 typedef enum _LIB3270_POINTER {

	// Cursor state
	LIB3270_POINTER_UNLOCKED,				///< @brief Ready for user actions
	LIB3270_POINTER_WAITING,				///< @brief Waiting for host
	LIB3270_POINTER_LOCKED,					///< @brief Locked, can't receive user actions

	// Other cursor states
	LIB3270_POINTER_PROTECTED,
	LIB3270_POINTER_MOVE_SELECTION,
	LIB3270_POINTER_SELECTION_TOP_LEFT,
	LIB3270_POINTER_SELECTION_TOP_RIGHT,
	LIB3270_POINTER_SELECTION_TOP,
	LIB3270_POINTER_SELECTION_BOTTOM_LEFT,
	LIB3270_POINTER_SELECTION_BOTTOM_RIGHT,
	LIB3270_POINTER_SELECTION_BOTTOM,
	LIB3270_POINTER_SELECTION_LEFT,
	LIB3270_POINTER_SELECTION_RIGHT,
	LIB3270_POINTER_QUESTION,

	LIB3270_POINTER_COUNT

 } LIB3270_POINTER;



  __attribute__((always_inline)) inline void pointer_locked(H3270 *hSession) {
	hSession->cbk.pointer_mode(hSession,LIB3270_POINTER_LOCKED);
 }

 __attribute__((always_inline)) inline void pointer_waiting(H3270 *hSession) {
	hSession->cbk.pointer_mode(hSession,LIB3270_POINTER_WAITING);
 }

 __attribute__((always_inline)) inline void pointer_unlocked(H3270 *hSession) {
 	hSession->cbk.pointer_mode(hSession,LIB3270_POINTER_UNLOCKED);
 }
 
