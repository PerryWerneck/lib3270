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
/// @file screen.c
///
/// @brief A callback based 3270 Terminal Emulator Screen drawing
///

#include <internals.h>
#include <signal.h>
#include <private/3270ds.h>
#include <private/ctlr.h>
#include <private/host.h>
#include <private/keyboard.h>
#include <private/trace.h>
#include <private/screen.h>
#include <private/status.h>
#include "errno.h"
#include <lib3270.h>
#include <private/toggle.h>
#include <lib3270/actions.h>
#include <private/log.h>
#include <lib3270/toggle.h>
#include <lib3270/memory.h>
#include <lib3270/contents.h>
#include <private/session.h>
#include <private/charset.h>
#include <lib3270/screen.h>
#include <lib3270/colors.h>
#include <lib3270/oia.h>
#include <private/pointer.h>
#include <lib3270/script.h>
#include <lib3270/callbacks.h>

#if defined(_WIN32)
#include <windows.h>
#include <wincon.h>
#include "winversc.h"
#endif

#define LINE_BUFFER_LEN 4096

#define get_color_pair(fg,bg) (((bg&0x0F) << 4) | (fg&0x0F))
#define DEFCOLOR_MAP(f) ((((f) & FA_PROTECT) >> 4) | (((f) & FA_INT_HIGH_SEL) >> 3))

/*--[ Implement ]------------------------------------------------------------------------------------*/

static void status_connect(H3270 *session, int ignored, void *dunno);
// static void status_3270_mode(H3270 *session, int ignored, void *dunno);
static unsigned short color_from_fa(H3270 *hSession, unsigned char fa);

LIB3270_EXPORT int lib3270_is_selected(H3270 *hSession, unsigned int baddr) {
	FAIL_IF_NOT_ONLINE(hSession);

	if(baddr > (hSession->view.rows * hSession->view.cols)) {
		errno = EOVERFLOW;
		return -1;
	}

	return (hSession->ea_buf[baddr].selected) != 0;
}

int screen_init(H3270 *session) {

	debug("%s",__FUNCTION__);

	// Set up callbacks for state changes.
	lib3270_register_state_change(session,LIB3270_STATE_CONNECT, status_connect,0);
//	lib3270_register_state_change(session,LIB3270_STATE_3270_MODE, status_3270_mode,0);
//	lib3270_register_state_change(session,LIB3270_STATE_PRINTER, status_printer,0);

	// Set up the controller.
	ctlr_init(session,-1);
	ctlr_model_changed(session);

	// Finish screen initialization.
	session_suspend(session);

	return 0;
}

/// @brief Map a field attribute to its default colors.
static unsigned short color_from_fa(H3270 *hSession, unsigned char fa) {
	if (hSession->m3279)
		return get_color_pair(DEFCOLOR_MAP(fa),0) | LIB3270_ATTR_FIELD;

	// Green on black
	return get_color_pair(0,0) | LIB3270_ATTR_FIELD | ((FA_IS_HIGH(fa)) ? LIB3270_ATTR_INTENSIFY : 0);
}

/// @brief Find the display attributes for a baddr, fa_addr and fa.
static unsigned int calc_attrs(H3270 *session, int baddr, int fa_addr, int fa) {
	unsigned short fg=0, bg=0;
	unsigned int a = 0;
	int gr = 0;

	// Compute the color.

	// Monochrome is easy, and so is color if nothing is specified. 
	if (!session->m3279 ||
	        (!session->ea_buf[baddr].fg &&
	         !session->ea_buf[fa_addr].fg &&
	         !session->ea_buf[baddr].bg &&
	         !session->ea_buf[fa_addr].bg)) {
		a = color_from_fa(session,fa);
	} else {

		// The current location or the fa specifies the fg or bg.
		if (session->ea_buf[baddr].fg) {
			fg = session->ea_buf[baddr].fg & 0x0f;
		} else if (session->ea_buf[fa_addr].fg) {
			fg = session->ea_buf[fa_addr].fg & 0x0f;
		} else {
			fg = DEFCOLOR_MAP(fa);
		}

		if (session->ea_buf[baddr].bg)
			bg = session->ea_buf[baddr].bg & 0x0f;
		else if (session->ea_buf[fa_addr].bg)
			bg = session->ea_buf[fa_addr].bg & 0x0f;
		else
			bg = 0;

		a = get_color_pair(fg, bg);
	}

	// Compute the display attributes.
	if (session->ea_buf[baddr].gr)
		gr = session->ea_buf[baddr].gr;
	else if (session->ea_buf[fa_addr].gr)
		gr = session->ea_buf[fa_addr].gr;
	else
		gr = 0;

	if(gr & GR_BLINK)
		a |= LIB3270_ATTR_BLINK;

	if( (gr & GR_UNDERLINE) && lib3270_get_toggle(session,LIB3270_TOGGLE_UNDERLINE))
		a |= LIB3270_ATTR_UNDERLINE;

	if(session->m3279 && (gr & (GR_BLINK | GR_UNDERLINE)) && !(gr & GR_REVERSE))
		a |= LIB3270_ATTR_BACKGROUND_INTENSITY;

	if(!session->m3279 && ((gr & GR_INTENSIFY) || FA_IS_HIGH(fa)))
		a |= LIB3270_ATTR_INTENSIFY;

	if(FA_IS_MODIFIED(fa))
		a |= LIB3270_ATTR_MODIFIED;

	if(FA_IS_NUMERIC(fa))
		a |= LIB3270_ATTR_NUMERIC;

	if(FA_IS_PROTECTED(fa))
		a |= LIB3270_ATTR_PROTECTED;

	if (gr & GR_REVERSE)
		a = get_color_pair(((a & 0xF0) >> 4),(a & 0x0F)) | (a&0xFF00); // a = reverse_colors(a);

	return a;
}

LIB3270_EXPORT unsigned int lib3270_screen_get_length(const H3270 *h) {
	return h->view.rows * h->view.cols;
}

LIB3270_EXPORT void lib3270_screen_get_size(const H3270 *h, unsigned int *r, unsigned int *c) {
	*r = h->view.rows;
	*c = h->view.cols;
}

LIB3270_EXPORT unsigned int lib3270_screen_get_width(const H3270 *h) {
	return h->view.cols;
}

LIB3270_EXPORT unsigned int lib3270_screen_get_height(const H3270 *h) {
	return h->view.rows;
}

LIB3270_EXPORT unsigned int lib3270_screen_get_max_width(const H3270 *h) {
	return h->max.cols;
}

LIB3270_EXPORT unsigned int lib3270_screen_get_max_height(const H3270 *h) {
	return h->max.rows;
}

void update_model_info(H3270 *hSession, unsigned int model, unsigned int cols, unsigned int rows) {
	if(model == hSession->model_num && hSession->max.rows == rows && hSession->max.cols == cols)
		return;

	hSession->max.cols  	= cols;
	hSession->max.rows  	= rows;
	hSession->model_num	= model;

	// Update the model name. 
	(void) sprintf(hSession->model_name, "327%c-%d%s",hSession->m3279 ? '9' : '8',hSession->model_num,hSession->extended ? "-E" : "");

	if (hSession->termname != CN)
		hSession->termtype = hSession->termname;
	else if(hSession->oversize.rows || hSession->oversize.cols)
		hSession->termtype = "IBM-DYNAMIC";
	else
		hSession->termtype = hSession->full_model_name;

	debug("Termtype: %s",hSession->termtype);

	hSession->cbk.update_model(hSession, hSession->model_name,hSession->model_num,rows,cols);
}

static int send_char(H3270 *hSession, lib3270_screen_contents *out,int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata) {
	out->row = (out->baddr / ((unsigned short) hSession->view.cols));
	out->col = (out->baddr % ((unsigned short) hSession->view.cols));
	out->length = 1;
	return callback(hSession,out,userdata);
}

LIB3270_EXPORT int lib3270_screen_enumerate_char(H3270 *hSession, int bstart, int bend, int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata) {
	return screen_enumerate_chars(
		hSession,
		&hSession->charset,
		bstart,
		bend,
		callback,
		userdata
	);
}

int screen_enumerate_chars(H3270 *hSession, const lib3270_charset *charset, int bstart, int bend, int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata) {

	int		baddr;
	int		rc = 0;
	size_t	last_char = (hSession->view.rows * hSession->view.cols) -1;

	if(bstart < 0) {
		bstart = 0;
	}

	if(bend < 0 || bend > last_char) {
		bend = last_char;
	}

	if(bstart > bend) {
		return errno = EINVAL;
	}

	lib3270_screen_contents out;
	memset(&out,0,sizeof(out));

	out.fa = get_field_attribute(hSession,bstart);
	out.attr = calc_attrs(hSession, bstart, bstart, out.fa);

	for(baddr = bstart; baddr <= bend && !rc; baddr++) {

		out.baddr = baddr;

		if(hSession->ea_buf[baddr].fa) {

			out.asc = charset->symbols[(lib3270_get_toggle(hSession,LIB3270_TOGGLE_VIEW_FIELD) ? LIB3270_SYMBOL_FIELD_MARK : LIB3270_SYMBOL_BLANK)];

			// Field attribute.
			out.fa = hSession->ea_buf[baddr].fa;
			out.attr = calc_attrs(hSession, baddr, baddr, out.fa);

		} else if (FA_IS_ZERO(out.fa)) {

			// Blank.
			out.asc = charset->symbols[LIB3270_SYMBOL_BLANK];

		} else if (hSession->ea_buf[baddr].cs == CS_LINEDRAW) {

			// Line draw
			out.asc = charset->ebc2ld(
								charset->context,
								hSession->ea_buf[baddr].cc
							);

		} else if (hSession->ea_buf[baddr].cs == CS_APL || (hSession->ea_buf[baddr].cs & CS_GE)) {

			// Graphics
			out.asc = charset->ebc2cg(
								charset->context,
								hSession->ea_buf[baddr].cc
							);

		} else if(lib3270_get_toggle(hSession,LIB3270_TOGGLE_MONOCASE)) {

			// Monocase.
			out.asc = charset->ebc2uc(
									charset->context,
									hSession->ea_buf[baddr].cc
								);
		} else {

			// Normal char.
			out.asc = ebc2asc(hSession,hSession->ea_buf[baddr].cc);

		}

		rc = send_char(hSession,&out,callback,userdata);

	}

	return rc;

}

static int send_buffer(H3270 *hSession, lib3270_screen_contents *out,int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata) {
	int rc = 0;
	if(out->length) {
		out->row = (out->baddr / ((unsigned short) hSession->view.cols));
		out->col = (out->baddr % ((unsigned short) hSession->view.cols));
		rc = callback(hSession,out,userdata);
	}
	out->length = 0;
	memset((char *) out->asc,0,LINE_BUFFER_LEN);
	return rc;
}

static void add_to_buffer(H3270 *hSession, lib3270_screen_contents *out, int baddr, const char *value, void *userdata) {

	size_t len = strlen(value);

	// TODO: Check for buffer overflow
	
	// Add to buffer
	memcpy((void *) (out->asc+out->length),(void *) value,len);
	out->length += len;

}

LIB3270_EXPORT int lib3270_screen_enumerate_contents(H3270 *hSession, int bstart, int bend, int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata) {
	return screen_enumerate_contents(
		hSession,
		&hSession->charset,
		bstart,
		bend,
		callback,
		userdata
	);
}

int screen_enumerate_contents(H3270 *hSession, const lib3270_charset *charset, int bstart, int bend, int(*callback)(H3270 *, const lib3270_screen_contents *, void *), void *userdata) {

	int		baddr;
	char 	buffer[LINE_BUFFER_LEN];
	int		fa_addr;
	int		rc = 0;
	size_t	last_char = (hSession->view.rows * hSession->view.cols) -1;

	if(bstart < 0) {
		bstart = 0;
	}

	if(bend < 0 || bend > last_char) {
		bend = last_char;
	}

	if(bstart > bend) {
		return errno = EINVAL;
	}

	lib3270_screen_contents out;
	memset(&out,0,sizeof(out));
	memset(buffer,0,LINE_BUFFER_LEN);

	out.asc = buffer;

	out.fa = get_field_attribute(hSession,bstart);
	out.attr = calc_attrs(hSession, bstart, bstart, out.fa);
	out.baddr = bstart;

	fa_addr = field_addr(hSession,bstart); // may be -1, that's okay

	for(baddr = bstart; baddr <= bend; baddr++) {

		if(out.length && (baddr % ((unsigned short) hSession->view.cols)) == 0 ) {
			rc = send_buffer(hSession,&out,callback,userdata);
			if(rc) {
				return rc;
			}
			out.baddr = baddr;
		}

		if(hSession->ea_buf[baddr].fa) {

			rc = send_buffer(hSession,&out,callback,userdata);
			if(rc) {
				return rc;
			}
			
			// Field attribute.
			fa_addr = baddr;
			out.fa = hSession->ea_buf[baddr].fa;
			out.attr = calc_attrs(hSession, baddr, baddr, out.fa);
			out.baddr = baddr;

			add_to_buffer(
				hSession,
				&out,
				baddr,
				charset->symbols[(lib3270_get_toggle(hSession,LIB3270_TOGGLE_VIEW_FIELD) ? LIB3270_SYMBOL_FIELD_MARK : LIB3270_SYMBOL_BLANK)],
				userdata
			);

		} else if (FA_IS_ZERO(out.fa)) {
			// Blank.
			add_to_buffer(
				hSession,
				&out,
				baddr,
				charset->symbols[LIB3270_SYMBOL_BLANK],
				userdata
			);

		} else {
			// Normal text.
			if (hSession->ea_buf[baddr].gr || hSession->ea_buf[baddr].fg || hSession->ea_buf[baddr].bg) {
				unsigned int attr = calc_attrs(hSession, baddr, fa_addr, out.fa);
				if(attr != out.attr) {
					// attr has changed, send buffer and start a new one.
					rc = send_buffer(hSession,&out,callback,userdata);
					if(rc) {
						return rc;
					}
					out.baddr = baddr;
					out.attr = attr;
				}
			}

			if (hSession->ea_buf[baddr].cs == CS_LINEDRAW) {

				add_to_buffer(
					hSession,
					&out,
					baddr,
					charset->ebc2ld(
						charset->context,
						hSession->ea_buf[baddr].cc
					),
					userdata
				);

			} else if (hSession->ea_buf[baddr].cs == CS_APL || (hSession->ea_buf[baddr].cs & CS_GE)) {

				add_to_buffer(
					hSession,
					&out,
					baddr,
					charset->ebc2cg(
						charset->context,
						hSession->ea_buf[baddr].cc
					),
					userdata
				);

			} else {

				if(lib3270_get_toggle(hSession,LIB3270_TOGGLE_MONOCASE))
					add_to_buffer(
						hSession,
						&out,
						baddr,
						charset->ebc2uc(
							charset->context,
							hSession->ea_buf[baddr].cc
						),
						userdata
					);
				else
					add_to_buffer(
						hSession,
						&out,
						baddr,
						ebc2asc(hSession,hSession->ea_buf[baddr].cc),
						userdata
					);

			}
		}
	}

	return send_buffer(hSession,&out,callback,userdata);
}


void screen_update(H3270 *hSession, int bstart, int bend) {

	debug("%s",__FUNCTION__);
	screen_changed(hSession,bstart,bend);

	debug("Starting=%s formatted = %s kybdlock=%s in_3270=%s",
		(hSession->starting ? "yes" : "no"),
		(hSession->formatted ? "yes" : "no"), 
		(hSession->kybdlock ? "yes" : "no"), 
		(lib3270_in_3270(hSession) ? "yes" : "no")
	);

	if(hSession->starting && hSession->formatted && !hSession->kybdlock && lib3270_in_3270(hSession)) {

		hSession->starting = 0;

		trace_event(hSession,"First screen\n");
		trace_screen(hSession);

#ifdef DEBUG
		{
			lib3270_autoptr(char) text = lib3270_get_string_at_address(hSession,0,-1,"\n");
			debug("First screen:\n%s\n",text);
		}
#endif

		if(!hSession->script && hSession->autologin) {
			hSession->cbk.autologin(hSession);
		}

	}

}

LIB3270_EXPORT int lib3270_screen_addr_to_row(const H3270 *hSession, int baddr) {
	if(baddr < 0 || baddr >= (hSession->view.rows * hSession->view.cols))
		return - (errno = EOVERFLOW);

	return (baddr / hSession->view.cols);
}

LIB3270_EXPORT int lib3270_screen_addr_to_column(const H3270 *hSession, int baddr) {
	if(baddr < 0 || baddr >= (hSession->view.rows * hSession->view.cols))
		return - (errno = EOVERFLOW);

	return (baddr % hSession->view.cols);
}

LIB3270_EXPORT int lib3270_translate_to_address(const H3270 *hSession, unsigned int row, unsigned int col) {

	row--;
	col--;

	if(row > hSession->view.rows || col > hSession->view.cols)
		return - (errno = EOVERFLOW);

	return (row * hSession->view.cols) + col;
}

void status_ctlr_done(H3270 *hSession) {
	// hSession->oia.flag[LIB3270_OIA_PROTOCOL_MODE] = True;

	hSession->cbk.control_unit_state(
		hSession,
		1, 
		hSession->charset.symbols[lib3270_in_e(hSession) ? LIB3270_SYMBOL_TN3270 : LIB3270_SYMBOL_TN3270E]
	);

	hSession->cbk.ctlr_done(hSession);
}

void status_oerr(H3270 *session, int error_type) {

	LIB3270_MESSAGE sts = LIB3270_MESSAGE_USER;

	switch (error_type) {
	case KL_OERR_PROTECTED:
		sts = LIB3270_MESSAGE_PROTECTED;
		break;
	case KL_OERR_NUMERIC:
		sts = LIB3270_MESSAGE_NUMERIC;
		break;
	case KL_OERR_OVERFLOW:
		sts = LIB3270_MESSAGE_OVERFLOW;
		break;

	default:
		return;
	}

	message_changed(session,sts);

}

void status_reset(H3270 *hSession) {

	if (hSession->kybdlock & KL_ENTER_INHIBIT) {
		debug("%s: KL_ENTER_INHIBIT",__FUNCTION__);
		message_changed(hSession,LIB3270_MESSAGE_INHIBIT);
	} else if (hSession->kybdlock & KL_DEFERRED_UNLOCK) {
		debug("%s: KL_DEFERRED_UNLOCK",__FUNCTION__);
		message_changed(hSession,LIB3270_MESSAGE_X);
	} else if( !(hSession->kybdlock & KL_NOT_CONNECTED)) {
		debug("%s: LIB3270_MESSAGE_NONE",__FUNCTION__);
		pointer_unlocked(hSession);
		message_changed(hSession,LIB3270_MESSAGE_NONE);
	}

	debug("%s: pending changes: %d %d",__FUNCTION__,hSession->pending.from_addr,hSession->pending.to_addr);
	
	if(hSession->pending.from_addr != -1){
		hSession->cbk.screen_changed(
			hSession,
			hSession->pending.from_addr,
			hSession->pending.to_addr
		);
		hSession->pending.from_addr = hSession->pending.to_addr = -1;
	}

}

LIB3270_EXPORT LIB3270_MESSAGE lib3270_get_program_message(const H3270 *hSession) {
	return hSession->oia.program_message;
}

LIB3270_EXPORT LIB3270_MESSAGE lib3270_get_lock_status(const H3270 *hSession) {
	if(hSession->kybdlock)
		return LIB3270_MESSAGE_KYBDLOCK;

	if(hSession->oia.program_message)
		return hSession->oia.program_message;

	return LIB3270_MESSAGE_NONE;

}

///
/// Check if terminal is ready for actions.
///
/// @param h	Session handle.
///
/// @return Non zero if terminal is ready for commands.
///
LIB3270_EXPORT int lib3270_is_ready(const H3270 *hSession) {
	return lib3270_get_lock_status(hSession) == LIB3270_MESSAGE_NONE;
}


void message_changed(H3270 *hSession, LIB3270_MESSAGE program_message) {

	if(program_message == hSession->oia.program_message || program_message < 0 || program_message >= LIB3270_MESSAGE_USER)
		return;

	trace_dsn(
	    hSession,
	    "Program message changed to %d (%s).\n",
		(int) program_message,
	    lib3270_get_program_message_as_string(hSession)
	);

	hSession->oia.program_message = program_message;
	hSession->cbk.program_message(
		hSession, 
		program_message, 
		hSession->charset.program_message(program_message)
	);

}

void status_twait(H3270 *hSession) {
	// hSession->oia.flag[LIB3270_OIA_PROTOCOL_MODE] = False;
	hSession->cbk.control_unit_state(hSession,0,hSession->charset.symbols[LIB3270_SYMBOL_BLANK]);
	message_changed(hSession,LIB3270_MESSAGE_TWAIT);
}

void status_typeahead(H3270 *hSession, unsigned char on) {
 	// hSession->oia.flag[LIB3270_OIA_TYPEAHEAD] = on;
	hSession->cbk.typeahead_state(
		hSession,
		on,
		hSession->charset.symbols[on ? LIB3270_SYMBOL_TYPEAHEAD : LIB3270_SYMBOL_BLANK]
	);
}

void set_viewsize(H3270 *session, unsigned int rows, unsigned int cols) {

	if(rows == session->view.rows && session->view.cols == cols)
		return;

	session->view.rows = rows;
	session->view.cols = cols;

	debug("View size changes to %dx%d (callback=%p)",rows,cols,session->cbk.update_viewsize);
	session->cbk.update_viewsize(session,session->view.rows,session->view.cols);

}

static void status_connect(H3270 *hSession, int connected, void *) {
	LIB3270_MESSAGE id = LIB3270_MESSAGE_USER;

	ctlr_erase(hSession,1);

	if (connected) {
		if (hSession->kybdlock & KL_AWAITING_FIRST)
			id = LIB3270_MESSAGE_AWAITING_FIRST;
		else
			id = LIB3270_MESSAGE_CONNECTED;

	} else {
		id = LIB3270_MESSAGE_DISCONNECTED;
	}

	message_changed(hSession,id);

}

// static void status_3270_mode(H3270 *hSession, int GNUC_UNUSED(ignored), void GNUC_UNUSED(*dunno)) {

// 	if(IN_3270 && !IN_SSCP) {
// 		hSession->oia.flag[LIB3270_OIA_PROTOCOL_MODE] = 1;
// 		hSession->cbk.control_unit_state(
// 			hSession,
// 			1,
// 			hSession->charset.symbols[LIB3270_SYMBOL_BLANK]
// 		);
// 	} else {
// 		hSession->oia.flag[LIB3270_OIA_PROTOCOL_MODE] = 0;
// 		hSession->cbk.control_unit_state(
// 			hSession,
// 			1,
// 			hSession->charset.symbols[LIB3270_SYMBOL_BLANK]);
// 	}


// }

LIB3270_INTERNAL void screen_changed(H3270 *hSession, int baddr_from, int baddr_to) {

	if(hSession->pending.from_addr != -1 && hSession->pending.from_addr < baddr_from) {
		baddr_from = hSession->pending.from_addr;
	}

	if(hSession->pending.to_addr != -1 && hSession->pending.to_addr > baddr_to) {
		baddr_to = hSession->pending.to_addr;
	}

	hSession->pending.from_addr = hSession->pending.to_addr = -1;
	hSession->cbk.screen_changed(hSession, baddr_from, baddr_to);
}

LIB3270_EXPORT int lib3270_screen_display(H3270 *hSession) {
	debug("-------------------- %s",__FUNCTION__);
	hSession->pending.from_addr = hSession->pending.to_addr = -1;
	hSession->cbk.screen_display(hSession);
	return 0;
}

LIB3270_EXPORT int lib3270_screen_display_pattern(H3270 *hSession) {
	static const unsigned char text_pat[] = {
		// Latin-1 chars
		0x48, 0x68, 0x45, 0x51, 0x55, 0xce, 0xde, 0x46, 0xcf, 0x65, 0x71, 0x75, 0xee, 0xfe, 0x66, 0xef,
		0x90, 0x9a, 0x9b, 0xb5, 0x42, 0x52, 0x56, 0xcb, 0xdb, 0x62, 0x72, 0x76, 0xeb, 0xfb,

		// Regular ASCII chars
		0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86,
		0x87, 0x88, 0x89, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0xa2, 0xa3, 0xa4, 0xa5,
		0xa6, 0xa7, 0xa8, 0xa9, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xd1, 0xd2, 0xd3,
		0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0x7d, 0x5a,
		0x7c, 0x7b, 0x5b, 0x6c, 0x50, 0x5c, 0x4d, 0x5d, 0x60, 0x6d, 0x4e, 0x7e, 0x7d, 0x79, 0xad, 0xc0,
		0xa1, 0xb0, 0xd0, 0xbd, 0x6b, 0x4c, 0x4b, 0x6e, 0x5e, 0x7a, 0x61, 0x6f, 0x7f,

		// End marker
		0x00
	};

	// http://www.prycroft6.com.au/misc/3270eds.html
	// http://www.prycroft6.com.au/graphics/sym0and1.gif
	// https://en.wikipedia.org/wiki/List_of_Unicode_characters
	static const unsigned char cg_pat[] = {
		0x8c, // CG 0xf7, less or equal "≤"
		0xae, // CG 0xd9, greater or equal "≥"
		0xbe, // CG 0x3e, not equal "≠"
		0xad, // "["
		0xbd, // "]"
		0xc6, // CG, left tee ┣
		0xd3, // CG, plus ╋
		0xa2, // CG, horizontal line ━
		0xc7, // CG, bottom tee ┻
		0xd7, // CG, top tee ┳
		0xd6, // CG, right tee ┫
		0xc5, // CG, UL corner ┏
		0xd5, // CG, UR corner ┓
		0x85, // CG, vertical line ┃
		0xc4, // CG, LL corner ┗
		0xd4, // CG, LR corner ┛

		// 0-9 Superscript
		0xf0, // ⁰
		0xf1, // ¹ 
		0xf2, // ²
		0xf3, // ³
		0xf4, // ⁴
		0xf5, // ⁵
		0xf6, // ⁶
		0xf7, // ⁷
		0xf8, // ⁸
		0xf9, // ⁹

		// 1-3 subscript
		0xe1, // ₀
		0xe2, // ₁
		0xe3, // ₂

		0xb8, // Division Sign ÷

		0x00

	};

	// Line drawing characters
	// static const unsigned char ld_pat[] = {
	// 	0x6C, // (┌)
	// 	0x6B, // (┐) 
	// 	0x6D, // (└)
	// 	0x6A, // (┘)
	// 	0x71, // (─)
	// 	0x78, // (│)
	// 	0x6E, // (┼)
	// };

	static const struct _pat {
		unsigned char cs;
		const unsigned char *cc;
	} pat[] = {
		{ CS_APL,	cg_pat		},
		{ 0,		text_pat	},
	};

	static const unsigned char gr[] = { 0, GR_UNDERLINE, GR_BLINK };

	unsigned int row		= 0;
	int max;
	int pos 	= 0;
	unsigned int grpos	= 0;
	int f;
	int fg		= lib3270_color_blue;

	FAIL_IF_ONLINE(hSession);

	debug("%s ea_buf=%p",__FUNCTION__,hSession->ea_buf);

	max = (hSession->max.rows * hSession->max.cols);
	for(f=0; f<max; f++) {
		if(!pat[row].cc[pos]) {
			if(++row >= (sizeof(pat)/sizeof(struct _pat)) ) {
				row = 0;
				if(++fg > lib3270_color_white) {
					fg = lib3270_color_blue;
					if(++grpos > (sizeof(gr)/sizeof(gr[0])))
						grpos = 0;
				}
			}
			pos = 0;
		}
		hSession->ea_buf[f].fg = fg;
		hSession->ea_buf[f].bg = (fg == lib3270_color_black) ? lib3270_color_white : lib3270_color_black;
		hSession->ea_buf[f].cs = pat[row].cs;
		hSession->ea_buf[f].cc = pat[row].cc[pos++];
		hSession->ea_buf[f].gr = gr[grpos];
	}

	lib3270_screen_display(hSession);

	return 0;
}

