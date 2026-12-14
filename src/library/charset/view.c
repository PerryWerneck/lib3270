/*
 * "Software pw3270, desenvolvido com base nos códigos fontes do WC3270  e X3270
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
 * Este programa está nomeado como charset.c e possui - linhas de código.
 *
 * Contatos:
 *
 * perry.werneck@gmail.com	(Alexandre Perry de Souza Werneck)
 * erico.mendonca@gmail.com	(Erico Mascarenhas Mendonça)
 * licinio@bb.com.br		(Licínio Luis Branco)
 * kraucer@bb.com.br		(Kraucer Fernandes Mazuco)
 *
 */

/**
 *	@file charset/view.c
 *
 *	@brief This module shows the charset table.
 */

#include <internals.h>
#include <lib3270/charset.h>
#include <lib3270/memory.h>
#include <private/log.h>
#include <private/trace.h>
#ifdef HAVE_ICONV
#include <iconv.h>
#ifndef ICONV_CONST
	#define ICONV_CONST
#endif
#endif

/*---[ Implement ]------------------------------------------------------------------------------------------------------------*/

static void set_screen_contents(H3270 *hSession, int baddr, const char *ptr) {
	while(*ptr) {
		hSession->ea_buf[baddr].fg = LIB3270_ATTR_COLOR_WHITE;
		hSession->ea_buf[baddr].bg = LIB3270_ATTR_COLOR_BLACK;
		hSession->ea_buf[baddr].cs = 0;
		hSession->ea_buf[baddr].cc = asc2ebc(hSession, &ptr);
		hSession->ea_buf[baddr].gr = 0;
		baddr++;
	}
}

LIB3270_EXPORT int lib3270_screen_display_charset(H3270 *hSession)
{
	int margin_left = 5;
	size_t ix;

	FAIL_IF_ONLINE(hSession);

	trace_event(hSession, "%s", "Showing charset table");

	(void)memset(
		(char *)hSession->ea_buf,
		0,
		((size_t)hSession->view.rows) * ((size_t)hSession->view.cols) * sizeof(struct lib3270_ea));

	{
		static const char *labels[] = {
			"Display:",
			"Host:"
		};

		const char *values[] = {
			hSession->charset.display,
			hSession->charset.host
		};

		for(ix = 0; ix < (sizeof(labels)/sizeof(labels[0]));ix++) {
			set_screen_contents(
				hSession,
				lib3270_translate_to_address(hSession,2+ix,margin_left),
				labels[ix]
			);

			set_screen_contents(
				hSession,
				lib3270_translate_to_address(hSession,2+ix,margin_left+strlen(labels[ix])+1),
				values[ix]
			);

		}
	}

	{
		static const char *text[] = {
			"abcdefghijklmnopqrstuvwxyz",
			"ABCDEFGHIJKLMNOPQRSTUVWXYZ",
			"0123456789"
		};

		int row = 6;
		for(ix = 0; ix < (sizeof(text)/sizeof(text[0]));ix++) {
			set_screen_contents(
				hSession,
				lib3270_translate_to_address(hSession,row++,margin_left),
				text[ix]
			);
		}

		static const char *utf = "çÇ ãõÃÕ áéíóú ÁÉÍÓÚ âêîôû ÂÊÎÔÛ";

		static const unsigned short ebcdic[] = {
			0x48, 0x68, 0x40,								// çÇ
			0x46, 0xcf, 0x66, 0xef, 0x40,					// ãõÃÕ
			0x45, 0x51, 0x55, 0xce, 0xde, 0x40,				// áéíóú
			0x65, 0x71, 0x75, 0xee, 0xfe, 0x40,				// ÁÉÍÓÚ
			0x42, 0x52, 0x56, 0xcb, 0xdb, 0x40,				// âêîôû
			0x62, 0x72, 0x76, 0xeb, 0xfb					// ÂÊÎÔÛ
		};

		int baddr = lib3270_translate_to_address(hSession,++row,margin_left);
		for(ix = 0; ix < (sizeof(ebcdic)/sizeof(ebcdic[0]));ix++) {
			hSession->ea_buf[baddr].fg = LIB3270_ATTR_COLOR_GRAY;
			hSession->ea_buf[baddr].bg = LIB3270_ATTR_COLOR_BLACK;
			hSession->ea_buf[baddr].cs = 0;
			hSession->ea_buf[baddr].cc = ebcdic[ix];
			hSession->ea_buf[baddr].gr = 0;
			baddr++;
		}

		if(strcasecmp(hSession->charset.display,"UTF-8")) {

			// Is not UTF-8, use iconv to get the correct string.
#ifdef HAVE_ICONV
			iconv_t cd = iconv_open(hSession->charset.display,"UTF-8");

			if(cd == (iconv_t) -1) {
				lib3270_log_write(hSession,"iconv","%s: Error creating charset conversion",__FUNCTION__);
			} else {
				size_t in = strlen(utf);
				size_t out = (in << 1);
				lib3270_autoptr(char) outBuffer = lib3270_malloc((int) out + 1);
				char *ptr = outBuffer;

#ifdef WINICONV_CONST
				WINICONV_CONST char *inBuffer = (WINICONV_CONST char *) utf;
#else
				ICONV_CONST char *inBuffer = (ICONV_CONST char *) utf;
#endif

				iconv(cd,NULL,NULL,NULL,NULL);

				if(iconv(cd,&inBuffer,&in,&ptr,&out) != (size_t) -1) {
					set_screen_contents(
						hSession,
						lib3270_translate_to_address(hSession,++row,margin_left),
						outBuffer
					);
				} else {
					lib3270_log_write(hSession,"iconv","%s: %s",__FUNCTION__,strerror(errno));
				}

				iconv_close(cd);
			}
#endif

		}

	}


	// {
	// 	int baddr  = lib3270_translate_to_address(hSession,3,margin_left);
	// 	int row = 4;
	// 	ptr = "0123456789ABCDEF";
	// 	while(*ptr) {
	// 		baddr += 2;
	// 		int addr = lib3270_translate_to_address(hSession,row++,margin_left-2);
	// 		hSession->ea_buf[baddr].fg = hSession->ea_buf[addr].fg = LIB3270_ATTR_COLOR_GRAY;
	// 		hSession->ea_buf[baddr].bg = hSession->ea_buf[addr].bg = LIB3270_ATTR_COLOR_BLACK;
	// 		hSession->ea_buf[baddr].cs = hSession->ea_buf[addr].cs = 0;
	// 		hSession->ea_buf[baddr].cc = hSession->ea_buf[addr].cc = asc2ebc(hSession, &ptr);
	// 		hSession->ea_buf[baddr].gr = hSession->ea_buf[addr].gr = 0;
	// 	}

	// }

	// baddr = margin_left + (hSession->max.cols * 2);
	// s = 0x1a;
	// ptr = hChars;
	// while(*ptr) {
	// 	hSession->ea_buf[baddr + s].fg = hSession->ea_buf[baddr].fg = LIB3270_ATTR_COLOR_GRAY;
	// 	hSession->ea_buf[baddr + s].bg = hSession->ea_buf[baddr].bg = LIB3270_ATTR_COLOR_BLACK;
	// 	hSession->ea_buf[baddr + s].cs = hSession->ea_buf[baddr].cs = 0;
	// 	hSession->ea_buf[baddr + s].cc = hSession->ea_buf[baddr].cc = asc2ebc(hSession, &ptr);
	// 	hSession->ea_buf[baddr + s].gr = hSession->ea_buf[baddr].gr = 0;
	// 	baddr += hSession->max.cols;
	// }

	// chr = 0x40;

	// size_t f;
	// for (f = 0; f < 0x0c; f++)
	// {
	// 	baddr = (margin_left + (hSession->max.cols * 2)) + (f * 2) + 2;
	// 	for (r = 0; r <= 0x0f; r++)
	// 	{
	// 		hSession->ea_buf[baddr].fg = LIB3270_ATTR_COLOR_YELLOW;
	// 		hSession->ea_buf[baddr].bg = LIB3270_ATTR_COLOR_BLACK;
	// 		hSession->ea_buf[baddr].cs = 0;
	// 		hSession->ea_buf[baddr].cc = chr++;
	// 		hSession->ea_buf[baddr].gr = 0;
	// 		baddr += hSession->max.cols;
	// 	}
	// }

	// baddr = margin_left + 0x1d + (hSession->max.cols * 2);
	// ptr = type;
	// while(*ptr) {
	// 	hSession->ea_buf[baddr].fg = LIB3270_ATTR_COLOR_WHITE;
	// 	hSession->ea_buf[baddr].bg = LIB3270_ATTR_COLOR_BLACK;
	// 	hSession->ea_buf[baddr].cs = 0;
	// 	hSession->ea_buf[baddr].cc = asc2ebc(hSession, &ptr);
	// 	hSession->ea_buf[baddr].gr = 0;
	// 	baddr++;
	// }
	// baddr++;

	// ptr = hSession->charset.host;
	// while(*ptr) {
	// 	hSession->ea_buf[baddr].fg = LIB3270_ATTR_COLOR_YELLOW;
	// 	hSession->ea_buf[baddr].bg = LIB3270_ATTR_COLOR_BLACK;
	// 	hSession->ea_buf[baddr].cs = 0;
	// 	hSession->ea_buf[baddr].cc = asc2ebc(hSession, &ptr);
	// 	hSession->ea_buf[baddr].gr = 0;
	// 	baddr++;
	// }

	hSession->cbk.display(hSession);

	return 0;
}
