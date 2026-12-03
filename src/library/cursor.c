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

/*
 * Contatos:
 *
 * perry.werneck@gmail.com	(Alexandre Perry de Souza Werneck)
 * erico.mendonca@gmail.com	(Erico Mascarenhas Mendonça)
 *
 */

/**
 *	@brief This module handles cursor moves.
 */

#include <internals.h>
#include <lib3270/trace.h>
#include <private/log.h>
#include <lib3270/selection.h>
#include <lib3270/toggle.h>

#include "kybdc.h"
#include <private/ctlr.h>
#include <private/ansi.h>
#include <private/status.h>
#include <private/3270ds.h>
#include <private/screen.h>

/*---[ Prototipes ]---------------------------------------------------------------------------------*/

static int cursor_left(H3270 *hSession);
static int cursor_right(H3270 *hSession);
static int cursor_up(H3270 *hSession);
static int cursor_down(H3270 *hSession);
// static int cursor_end(H3270 *hSession);

/*---[ Implement ]----------------------------------------------------------------------------------*/

LIB3270_EXPORT int lib3270_cursor_move(H3270 *hSession, short rows, short cols, unsigned char selecting) {

	FAIL_IF_NOT_ONLINE(hSession);

	if(!(rows && cols)) {
		return errno = EINVAL;
	}
		
	if (hSession->kybdlock) {
		if (KYBDLOCK_IS_OERR(hSession)) {
			lib3270_kybdlock_clear(hSession,KL_OERR_MASK);
			status_reset(hSession);
		} else {
			struct ta *ta = new_ta(hSession, TA_TYPE_CURSOR_MOVE);
			if(!ta)
				return -1;
			ta->args.move.rows = rows;
			ta->args.move.cols = cols;
			ta->args.move.selecting = selecting;
			ta->args.move.fn = lib3270_cursor_move;
			return 0;
		}
	}

	// Save last cursor position
	int saved_cursor = hSession->cursor_addr;

	while(rows && cols) {

		int rc;

		if(rows > 0) {
			rc = cursor_down(hSession);
			rows--;
		} else if(rows < 0) {
			rc = cursor_up(hSession);
			rows++;
		}

		if(cols > 0) {
			rc = cursor_right(hSession);
			cols--;
		} else if(cols < 0) {
			rc = cursor_left(hSession);
			cols++;
		}
		if(rc)
			return rc;

	}

	if(selecting) {
		if(hSession->cursor_addr < saved_cursor) {
			// Moved back
			lib3270_select_region(
				hSession,
				hSession->cursor_addr,
				((hSession->selected ? hSession->select.end : saved_cursor))
			);

		} else {
			// Moved forward
			lib3270_select_region(
				hSession,
				((hSession->selected ? hSession->select.start : saved_cursor)),
				hSession->cursor_addr
			);
		}

	} else if(hSession->selected && !lib3270_get_toggle(hSession,LIB3270_TOGGLE_KEEP_SELECTED)) {

		lib3270_unselect(hSession);

	}

	if(saved_cursor != hSession->cursor_addr) {

		hSession->cbk.cursor_move(
		    hSession,
		    (unsigned short) (hSession->cursor_addr/hSession->view.cols),
		    (unsigned short) (hSession->cursor_addr%hSession->view.cols)
		);
	}

	return 0;
}

LIB3270_EXPORT int lib3270_cursor_up(H3270 *hSession) {
	return lib3270_cursor_move(hSession,-1,0,0);
}

LIB3270_EXPORT int lib3270_cursor_down(H3270 *hSession) {
	return lib3270_cursor_move(hSession,1,0,0);
}

LIB3270_EXPORT int lib3270_cursor_left(H3270 *hSession) {
	return lib3270_cursor_move(hSession,0,-1,0);
}

LIB3270_EXPORT int lib3270_cursor_right(H3270 *hSession) {
	return lib3270_cursor_move(hSession,0,1,0);
}

int cursor_move(H3270 *hSession, int baddr) {
	if(baddr < 0 || baddr == hSession->cursor_addr) {
		return hSession->cursor_addr;
	}
	int ret = hSession->cursor_addr; 
	hSession->cursor_addr = baddr;
	hSession->cbk.cursor_move(
		hSession,
		(unsigned short) (baddr/hSession->view.cols),
		(unsigned short) (baddr%hSession->view.cols)
	);
	return ret;
}

static void do_move(H3270 *hSession, int baddr) {
	if(baddr < 0 || baddr == hSession->cursor_addr) {
		hSession->cursor_addr = baddr;
	}
}

/// @brief Cursor left 1 position.
static void do_left(H3270 *hSession) {
	register int	baddr;

	baddr = hSession->cursor_addr;
	DEC_BA(baddr);
#ifdef X3270_DBCS
	enum dbcs_state d = ctlr_dbcs_state(baddr);
	if (IS_LEFT(d))
		DEC_BA(baddr);
#endif 
	do_move(hSession,baddr);
}

static int cursor_left(H3270 *hSession) {
	if (hSession->kybdlock) {
		if(KYBDLOCK_IS_OERR(hSession)) {
			lib3270_kybdlock_clear(hSession,KL_OERR_MASK);
			status_reset(hSession);
		} else {
			enq_action(hSession, cursor_left);
			return 0;
		}
	}
#if defined(X3270_ANSI) /*[*/
	if (IN_ANSI) {
		ansi_send_left(hSession);
		return 0;
	}
#endif /*]*/

	if (!hSession->flipped) {
		do_left(hSession);
	} else {
		register int	baddr;

		baddr = hSession->cursor_addr;
		INC_BA(baddr);
		/* XXX: DBCS? */
		do_move(hSession,baddr);
	}
	return 0;
}

static int cursor_right(H3270 *hSession) {
	register int	baddr;

	if (hSession->kybdlock) {
		if (KYBDLOCK_IS_OERR(hSession)) {
			lib3270_kybdlock_clear(hSession,KL_OERR_MASK);
			status_reset(hSession);
		} else {
			enq_action(hSession, cursor_right);
			return 0;
		}
	}
#if defined(X3270_ANSI) /*[*/
	if (IN_ANSI) {
		ansi_send_right(hSession);
		return 0;
	}
#endif /*]*/
	if (!hSession->flipped) {
		baddr = hSession->cursor_addr;
		INC_BA(baddr);
#ifdef X3270_DBCS
		enum dbcs_state d = ctlr_dbcs_state(baddr);
		if (IS_RIGHT(d))
			INC_BA(baddr);
#endif // X3270_DBCS
		do_move(hSession,baddr);
	} else {
		do_left(hSession);
	}
	return 0;
}

static int cursor_up(H3270 *hSession) {
	register int	baddr;

	debug("kybdlock=%d OERR=%s",(int) hSession->kybdlock, (KYBDLOCK_IS_OERR(hSession) ? "yes" : "no"));
	if (hSession->kybdlock) {
		if (KYBDLOCK_IS_OERR(hSession)) {
			lib3270_kybdlock_clear(hSession,KL_OERR_MASK);
			status_reset(hSession);
		} else {
			enq_action(hSession, cursor_up);
			return 0;
		}
	}

#if defined(X3270_ANSI) /*[*/
	if (IN_ANSI) {
		ansi_send_up(hSession);
		return 0;
	}
#endif /*]*/

	baddr = hSession->cursor_addr - hSession->view.cols;
	if (baddr < 0)
		baddr = (hSession->cursor_addr + (hSession->view.rows * hSession->view.cols)) - hSession->view.cols;
	do_move(hSession,baddr);
	return 0;
}

static int cursor_down(H3270 *hSession) {
	register int baddr;

	if (hSession->kybdlock) {
		if (KYBDLOCK_IS_OERR(hSession)) {
			lib3270_kybdlock_clear(hSession,KL_OERR_MASK);
			status_reset(hSession);
		} else {
			enq_action(hSession, cursor_down);
//			enq_ta(Down_action, CN, CN);
			return 0;
		}
	}
#if defined(X3270_ANSI) /*[*/
	if (IN_ANSI) {
		ansi_send_down(hSession);
		return 0;
	}
#endif /*]*/
	baddr = (hSession->cursor_addr + hSession->view.cols) % (hSession->view.cols * hSession->view.rows);
	do_move(hSession,baddr);
	return 0;
}

// static int cursor_end(H3270 *hSession) {
// 	do_move(hSession,lib3270_get_field_end(hSession,hSession->cursor_addr));
// 	return 0;
// }

