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

/**
 *	@file screen.c
 *
 *	@brief A callback based 3270 Terminal Emulator Screen drawing
 *
 */

#include <internals.h>
#include <signal.h>
#include <private/3270ds.h>
#include <private/ctlr.h>
#include <private/host.h>
#include "kybdc.h"
#include <private/trace.h>
#include <private/screen.h>
#include "errno.h"
#include <private/status.h>
#include <private/toggle.h>
#include <lib3270/actions.h>
#include <lib3270/log.h>
#include <lib3270/toggle.h>
#include <lib3270/memory.h>
#include <lib3270/contents.h>
#include <private/session.h>
#include <private/charset.h>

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
static void status_3270_mode(H3270 *session, int ignored, void *dunno);
static unsigned short color_from_fa(H3270 *hSession, unsigned char fa);

LIB3270_EXPORT LIB3270_ATTR lib3270_get_attribute_at_address(H3270 *hSession, unsigned int baddr) {
	if(check_online_session(hSession))
		return (LIB3270_ATTR) -1;

	if(!hSession->text ||baddr > (hSession->view.rows*hSession->view.cols)) {
		errno = EOVERFLOW;
		return (LIB3270_ATTR) -1;
	}

	return hSession->text[baddr].attr;
}

LIB3270_EXPORT int lib3270_is_selected(H3270 *hSession, unsigned int baddr) {
	FAIL_IF_NOT_ONLINE(hSession);

	if(!hSession->text || baddr > (hSession->view.rows * hSession->view.cols)) {
		errno = EOVERFLOW;
		return -1;
	}

	return (hSession->text[baddr].attr & LIB3270_ATTR_SELECTED) != 0;
}

/**
 * Initialize the screen.
 *
 * @return 0 if ok, non zero if not
 *
 */
int screen_init(H3270 *session) {

	debug("%s",__FUNCTION__);

	// Set up callbacks for state changes.
	lib3270_register_schange(session,LIB3270_STATE_CONNECT, status_connect,0);
	lib3270_register_schange(session,LIB3270_STATE_3270_MODE, status_3270_mode,0);
//	lib3270_register_schange(session,LIB3270_STATE_PRINTER, status_printer,0);

	// Set up the controller.
	ctlr_init(session,-1);
	ctlr_model_changed(session);

	// Finish screen initialization.
	session->cbk.suspend(session);

	return 0;
}

/* Map a field attribute to its default colors. */
static unsigned short color_from_fa(H3270 *hSession, unsigned char fa) {
	if (hSession->m3279)
		return get_color_pair(DEFCOLOR_MAP(fa),0) | LIB3270_ATTR_FIELD;

	// Green on black
	return get_color_pair(0,0) | LIB3270_ATTR_FIELD | ((FA_IS_HIGH(fa)) ? LIB3270_ATTR_INTENSIFY : 0);
}

/*
 * Find the display attributes for a baddr, fa_addr and fa.
 */
static unsigned int calc_attrs(H3270 *session, int baddr, int fa_addr, int fa) {
	unsigned short fg=0, bg=0;
	unsigned int a;
	int gr;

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

	if(!session->m3279 &&	((gr & GR_INTENSIFY) || FA_IS_HIGH(fa)))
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

LIB3270_EXPORT unsigned int lib3270_get_length(const H3270 *h) {
	return h->view.rows * h->view.cols;
}

LIB3270_EXPORT void lib3270_get_screen_size(const H3270 *h, unsigned int *r, unsigned int *c) {
	*r = h->view.rows;
	*c = h->view.cols;
}

LIB3270_EXPORT unsigned int lib3270_get_width(const H3270 *h) {
	return h->view.cols;
}

LIB3270_EXPORT unsigned int lib3270_get_height(const H3270 *h) {
	return h->view.rows;
}

LIB3270_EXPORT unsigned int lib3270_get_max_width(const H3270 *h) {
	return h->max.cols;
}

LIB3270_EXPORT unsigned int lib3270_get_max_height(const H3270 *h) {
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

static int send_char(H3270 *hSession, LIB3270_SCREEN_CONTENTS *out,int(*callback)(H3270 *, const LIB3270_SCREEN_CONTENTS *, void *), void *userdata) {
	out->row = (out->baddr / ((unsigned short) hSession->view.cols));
	out->col = (out->baddr % ((unsigned short) hSession->view.cols));
	out->length = 1;
	return callback(hSession,out,userdata);
}

int screen_enumerate_chars(H3270 *hSession, const struct lib3270_charset *charset, int bstart, int bend, int(*callback)(H3270 *, const LIB3270_SCREEN_CONTENTS *, void *), void *userdata) {

	int		baddr;
	int		rc = 0;

	if(bstart < 0) {
		bstart = 0;
	}

	if(bend < 0) {
		bend = lib3270_get_length(hSession);
	}

	if(bstart >= bend) {
		return EINVAL;
	}

	LIB3270_SCREEN_CONTENTS out;
	memset(&out,0,sizeof(out));

	out.fa = get_field_attribute(hSession,bstart);
	out.attr = calc_attrs(hSession, bstart, bstart, out.fa);

	for(baddr = bstart; baddr < bend && !rc; baddr++) {

		out.baddr = baddr;

		if(hSession->ea_buf[baddr].fa) {

			out.asc = (lib3270_get_toggle(hSession,LIB3270_TOGGLE_VIEW_FIELD) ? charset->field_mark : charset->blank);

			// Field attribute.
			out.fa = hSession->ea_buf[baddr].fa;
			out.attr = calc_attrs(hSession, baddr, baddr, out.fa);

		} else if (FA_IS_ZERO(out.fa)) {

			// Blank.
			out.asc = charset->blank;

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

static int send_buffer(H3270 *hSession, LIB3270_SCREEN_CONTENTS *out,int(*callback)(H3270 *, const LIB3270_SCREEN_CONTENTS *, void *), void *userdata) {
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

static void add_to_buffer(H3270 *hSession, LIB3270_SCREEN_CONTENTS *out, int baddr, const char *value, void *userdata) {

	size_t len = strlen(value);

	// TODO: Check for buffer overflow
	
	// Add to buffer
	memcpy((void *) (out->asc+out->length),(void *) value,len);
	out->length += len;

	hSession->text[baddr].chr  = value;

}

int screen_enumerate_contents(H3270 *hSession, const struct lib3270_charset *charset, int bstart, int bend, int(*callback)(H3270 *, const LIB3270_SCREEN_CONTENTS *, void *), void *userdata) {

	int		baddr;
	char 	buffer[LINE_BUFFER_LEN];
	int		fa_addr;
	int		rc = 0;

	if(bstart < 0) {
		bstart = 0;
	}

	if(bend < 0) {
		bend = lib3270_get_length(hSession);
	}

	if(bstart >= bend) {
		return EINVAL;
	}

	LIB3270_SCREEN_CONTENTS out;
	memset(&out,0,sizeof(out));
	memset(buffer,0,LINE_BUFFER_LEN);

	out.asc = buffer;

	out.fa = get_field_attribute(hSession,bstart);
	out.attr = calc_attrs(hSession, bstart, bstart, out.fa);

	fa_addr = field_addr(hSession,bstart); // may be -1, that's okay

	for(baddr = bstart; baddr < bend; baddr++) {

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
				(lib3270_get_toggle(hSession,LIB3270_TOGGLE_VIEW_FIELD) ? charset->field_mark : charset->blank),
				userdata
			);


		} else if (FA_IS_ZERO(out.fa)) {
			// Blank.
			add_to_buffer(
				hSession,
				&out,
				baddr,
				charset->blank,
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

static int do_screen_update(H3270 *hSession, const LIB3270_SCREEN_CONTENTS *out, void *) {
	debug("row=%02d col=%03d |%s|",(int) out->row, (int) out->col, out->asc);
	hSession->cbk.update_screen(hSession,out);
	return 0;
}

void screen_update(H3270 *hSession, int bstart, int bend) {

	screen_enumerate_contents(
		hSession, 
		&hSession->charset,
		bstart, 
		bend, 
		do_screen_update,
		NULL
	);

// 	int				baddr;
// 	unsigned short	a;
// 	int				attr = COLOR_GREEN;
// 	unsigned char	fa;
// 	int				fa_addr;
// 	int				first	= -1;
// 	int				last	= -1;

// 	fa		= get_field_attribute(session,bstart);
// 	a  		= color_from_fa(session,fa);
// 	fa_addr = lib3270_field_addr(session,bstart); // may be -1, that's okay

// 	for(baddr = bstart; baddr < bend; baddr++) {
// 		if(session->ea_buf[baddr].fa) {
// 			// Field attribute.
// 			fa_addr = baddr;
// 			fa = session->ea_buf[baddr].fa;
// 			a = calc_attrs(session, baddr, baddr, fa);
// 			addch(session,baddr,0x00," ",(attr = COLOR_GREEN)|LIB3270_ATTR_MARKER,&first,&last);
// 		} else if (FA_IS_ZERO(fa)) {
// 			// Blank.
// 			addch(session,baddr,0x00," ",attr=a,&first,&last);
// 		} else {
// 			// Normal text.
// 			if (!(session->ea_buf[baddr].gr || session->ea_buf[baddr].fg || session->ea_buf[baddr].bg)) {
// 				attr = a;
// 			} else {
// 				attr = calc_attrs(session, baddr, fa_addr, fa);
// 			}

// 			if (session->ea_buf[baddr].cs == CS_LINEDRAW) {

// 				addch(session,baddr,session->ea_buf[baddr].cc," ",attr|LIB3270_ATTR_LINEDRAW,&first,&last);

// 			} else if (session->ea_buf[baddr].cs == CS_APL || (session->ea_buf[baddr].cs & CS_GE)) {

// 				addch(session,baddr,session->ea_buf[baddr].cc,ebc2cg(session,session->ea_buf[baddr].cc),attr|LIB3270_ATTR_CG,&first,&last);

// 			} else {
// 				if(lib3270_get_toggle(session,LIB3270_TOGGLE_MONOCASE))
// 					addch(session,baddr,session->ea_buf[baddr].cc,ebc2uc(session,session->ea_buf[baddr].cc),attr,&first,&last);
// 				else
// 					addch(session,baddr,session->ea_buf[baddr].cc,ebc2asc(session,session->ea_buf[baddr].cc),attr,&first,&last);
// 			}
// 		}
// 	}

// 	if(first >= 0) {
// 		int len = (last - first)+1;
// 		int f;

// 		for(f=first; f<last; f++) {
// 			if(f%session->view.cols == 0)
// 				len++;
// 		}

// 		session->cbk.changed(session,first,len);
// 	}

// 	if(session->starting && session->formatted && !session->kybdlock && lib3270_in_3270(session)) {
// 		session->starting = 0;

// 		trace_event(session,"First screen\n");
// 		trace_screen(session);

// #ifdef DEBUG
// 		{
// 			char *text = lib3270_get_string_at_address(session,0,-1,"\n");
// 			debug("First screen:\n%s\n",text);
// 			lib3270_free(text);
// 		}
// #endif

// 		session->cbk.autostart(session);

// 	}

}

LIB3270_EXPORT int lib3270_get_cursor_address(const H3270 *hSession) {
	int state = check_online_session(hSession);
	return state ? -state : hSession->cursor_addr;
}

LIB3270_EXPORT int lib3270_get_cursor_position(const H3270 *hSession, unsigned short *row, unsigned short *col) {
	int state = check_online_session(hSession);
	if(state) {
		*row = *col = 9;
		return state;
	}

	unsigned short addr = (unsigned short) hSession->cursor_addr;

	if(row)
		*row = (addr / ((unsigned short) hSession->view.cols))+1;

	if(col)
		*col = (addr % ((unsigned short) hSession->view.cols))+1;

	return 0;
}

LIB3270_EXPORT int lib3270_translate_to_address(const H3270 *hSession, unsigned int row, unsigned int col) {

	row--;
	col--;

	if(row > hSession->view.rows || col > hSession->view.cols)
		return - (errno = EOVERFLOW);

	return (row * hSession->view.cols) + col;
}


LIB3270_EXPORT int lib3270_set_cursor_address(H3270 *hSession, int baddr) {
	FAIL_IF_NOT_ONLINE(hSession);

	debug("%s(%d)",__FUNCTION__,baddr);

	if( ((unsigned int) baddr) > (hSession->view.rows * hSession->view.cols))
		return - (errno = EOVERFLOW);

	if(hSession->selected && !lib3270_get_toggle(hSession,LIB3270_TOGGLE_KEEP_SELECTED))
		lib3270_unselect(hSession);

	return cursor_move(hSession,baddr);
}

LIB3270_EXPORT int lib3270_set_cursor_position(H3270 *hSession, unsigned int row, unsigned int col) {
	int baddr = lib3270_translate_to_address(hSession, row, col);
	if(baddr < 0)
		return -errno;

	return lib3270_set_cursor_address(hSession,baddr);
}

/// @brief Move cursor to a new position.
/// @see lib3270_set_cursor_address
/// @param hSession	TN3270 session.
/// @param baddr New cursor position.
/// @return Old cursor position.
int cursor_move(H3270 *hSession, int baddr) {
	int ret = hSession->cursor_addr;

	if(ret != baddr && baddr >= 0) {
		hSession->cursor_addr = baddr;
		hSession->cbk.update_cursor(
		    hSession,
		    (unsigned short) (baddr/hSession->view.cols),
		    (unsigned short) (baddr%hSession->view.cols),
		    hSession->text[baddr].chr,
		    hSession->text[baddr].attr
		);
	}

	return ret;
}

/**
 * @brief Status line stuff.
 */
void set_status(H3270 *session, LIB3270_FLAG id, Boolean on) {
	session->oia.flag[id] = (on != 0);
	session->cbk.update_oia(session,id,session->oia.flag[id]);
}

void status_ctlr_done(H3270 *session) {
	set_status(session,LIB3270_FLAG_UNDERA,True);
	session->cbk.ctlr_done(session);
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

void status_reset(H3270 *session) {

	if (session->kybdlock & KL_ENTER_INHIBIT) {
		debug("%s: KL_ENTER_INHIBIT",__FUNCTION__);
		message_changed(session,LIB3270_MESSAGE_INHIBIT);
	} else if (session->kybdlock & KL_DEFERRED_UNLOCK) {
		debug("%s: KL_DEFERRED_UNLOCK",__FUNCTION__);
		message_changed(session,LIB3270_MESSAGE_X);
	} else {
		debug("%s: LIB3270_MESSAGE_NONE",__FUNCTION__);
		session->cbk.cursor(session,LIB3270_POINTER_UNLOCKED);
		message_changed(session,LIB3270_MESSAGE_NONE);
	}

	session->cbk.display(session);

}

/**
 * @brief Query the updated terminal status.
 *
 * @return status-code.
 *
 * @see LIB3270_MESSAGE
 */
LIB3270_EXPORT LIB3270_MESSAGE lib3270_get_program_message(const H3270 *hSession) {
	debug("OIA Status=%d",hSession->oia.status);
	return hSession->oia.status;
}

/**
 * Check if the terminal is ready for commands.
 *
 * @param h	Session handle.
 *
 * @return 0 if the terminal is ready (no message, keyboard unlocked), LIB3270_MESSAGE if not
 *
 * @retval LIB3270_MESSAGE_KYBDLOCK	Keyboard is locked.
 * @retval LIB3270_MESSAGE_NONE		Terminal is ready.
 *
 */
LIB3270_EXPORT LIB3270_MESSAGE lib3270_get_lock_status(const H3270 *hSession) {
	if(hSession->kybdlock)
		return LIB3270_MESSAGE_KYBDLOCK;

	if(hSession->oia.status)
		return hSession->oia.status;

	return LIB3270_MESSAGE_NONE;

}

/**
 * Check if terminal is ready for actions.
 *
 * @param h	Session handle.
 *
 * @return Non zero if terminal is ready for commands.
 *
 */
LIB3270_EXPORT int lib3270_is_ready(const H3270 *hSession) {
	return lib3270_get_lock_status(hSession) == LIB3270_MESSAGE_NONE;
}


void message_changed(H3270 *hSession, LIB3270_MESSAGE id) {
	if(id == hSession->oia.status || id < 0)
		return;

	trace_dsn(
	    hSession,
	    "Status changed to %d (%s).\n",
		(int) id,
	    lib3270_get_program_message_as_string(hSession)
	);

	hSession->oia.status = id;
	hSession->cbk.update_status(hSession,id);
}

void status_twait(H3270 *session) {
	set_status(session,LIB3270_FLAG_UNDERA,False);
	message_changed(session,LIB3270_MESSAGE_TWAIT);
}

void set_viewsize(H3270 *session, unsigned int rows, unsigned int cols) {

	if(rows == session->view.rows && session->view.cols == cols)
		return;

	session->view.rows = rows;
	session->view.cols = cols;

	debug("View size changes to %dx%d (callback=%p)",rows,cols,session->cbk.update_viewsize);
	session->cbk.update_viewsize(session,session->view.rows,session->view.cols);

}

static void status_connect(H3270 *hSession, int connected, void GNUC_UNUSED(*dunno)) {
	LIB3270_MESSAGE id = LIB3270_MESSAGE_USER;

	ctlr_erase(hSession,1);

	if (connected) {
		set_status(hSession,LIB3270_FLAG_BOXSOLID,IN_3270 && !IN_SSCP);

		if (hSession->kybdlock & KL_AWAITING_FIRST)
			id = LIB3270_MESSAGE_AWAITING_FIRST;
		else
			id = LIB3270_MESSAGE_CONNECTED;

	} else {
		set_status(hSession,LIB3270_FLAG_BOXSOLID,False);
		id = LIB3270_MESSAGE_DISCONNECTED;
	}

	message_changed(hSession,id);

}

static void status_3270_mode(H3270 *hSession, int GNUC_UNUSED(ignored), void GNUC_UNUSED(*dunno)) {
	Boolean oia_boxsolid = (IN_3270 && !IN_SSCP);

	if(oia_boxsolid)
		set_status(hSession,LIB3270_FLAG_UNDERA,True);
	set_status(hSession,LIB3270_FLAG_BOXSOLID,oia_boxsolid);

}

LIB3270_EXPORT int lib3270_testpattern(H3270 *hSession) {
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
	int fg		= COLOR_BLUE;

	FAIL_IF_ONLINE(hSession);

	debug("%s ea_buf=%p",__FUNCTION__,hSession->ea_buf);

	max = (hSession->max.rows * hSession->max.cols);
	for(f=0; f<max; f++) {
		if(!pat[row].cc[pos]) {
			if(++row >= (sizeof(pat)/sizeof(struct _pat)) ) {
				row = 0;
				if(++fg > COLOR_WHITE) {
					fg = COLOR_BLUE;
					if(++grpos > (sizeof(gr)/sizeof(gr[0])))
						grpos = 0;
				}
			}
			pos = 0;
		}
		hSession->ea_buf[f].fg = fg;
		hSession->ea_buf[f].bg = (fg == COLOR_BLACK) ? COLOR_WHITE : COLOR_BLACK;
		hSession->ea_buf[f].cs = pat[row].cs;
		hSession->ea_buf[f].cc = pat[row].cc[pos++];
		hSession->ea_buf[f].gr = gr[grpos];
	}

	hSession->cbk.display(hSession);

	return 0;
}

