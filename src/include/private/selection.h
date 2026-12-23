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
extern "C"
{
#endif

#define SELECTION_LEFT			0x01
#define SELECTION_TOP			0x02
#define SELECTION_RIGHT			0x04
#define SELECTION_BOTTOM		0x08

#define SELECTION_SINGLE_COL	0x10
#define SELECTION_SINGLE_ROW	0x20

#define SELECTION_ACTIVE		0x80

/// @brief Mark a selected region on the screen as selected.
///
/// @p start and @p end are screen addresses counted from 0. The screen
/// length is @c view.rows times @c view.cols. An address greater than that
/// length is rejected. An address equal to the length is accepted.
///
/// When @c selected is set and @p start and @p end match the stored pair,
/// the call returns 0 and leaves @c rectsel unchanged. A swapped pair is a
/// different selection. While @c selected is clear, matching stored
/// addresses are applied again.
///
/// The addresses are stored as passed. A non-zero @p rect sets @c rectsel
/// and marks each cell in the rectangle formed by the two addresses. The
/// rows and the columns are ordered separately, so the box runs from the
/// lower corner to the higher one. A zero @p rect clears @c rectsel and
/// marks the linear range from the lower address through the higher
/// address, including both. Cells outside the new range lose
/// @c LIB3270_ATTR_SELECTED.
///
/// On the transition into a selection, @c selected is set, @c set_selection
/// is called with 1, and @c LIB3270_ACTION_GROUP_SELECTION is notified.
///
/// Updating the attributes calls @c selection_changed with the first and
/// last address that changed, when any selected attribute changed.
/// @c do_select then calls @c selection_changed with the original @p start
/// and @p end.
///
/// @param h Session handle.
/// @param start Start of the selection, as a screen address.
/// @param end End of the selection, as a screen address.
/// @param rect Non-zero marks a rectangle. Zero marks a linear region.
///
/// @return 0 when the selection is stored, or when the same addresses are already selected.
/// @retval EINVAL @p start or @p end is greater than the screen length. @c errno is set to @c EINVAL.
LIB3270_INTERNAL int do_select(H3270 *h, unsigned int start, unsigned int end, unsigned int rect);

#ifdef __cplusplus
}
#endif
