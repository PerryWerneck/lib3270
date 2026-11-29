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

// UTF-8 Character Set tables

#include <config.h>
#include <string.h>
#include <lib3270/memory.h>
#include <lib3270/charset.h>
#include <private/session.h>
#include <private/charset.h>
#include <private/trace.h>
#include <X11keysym.h>
#include <stdint.h>

struct _lib3270_charset_context {
	size_t ebc2asc[256];			///< Offset of remmapped EBCDIC to ASCII strings.
	unsigned char asc2ebc[256];

	// Allways the last members
	size_t buflen;
	char *buffer;
};

const char * ebc2utf[256] = {
	" ", " ", " ", " ", " ", " ", " ", " ",		// 00
	" ", " ", " ", " ", " ", " ", " ", " ",		// 08
	" ", " ", " ", " ", " ", " ", " ", " ",		// 10
	" ", " ", " ", " ", "*", " ", ";", " ",		// 18
	" ", " ", " ", " ", " ", " ", " ", " ",		// 20
	" ", " ", " ", " ", " ", " ", " ", " ",		// 28
	" ", " ", " ", " ", " ", " ", " ", " ",		// 30
	" ", " ", " ", " ", " ", " ", " ", " ",		// 38
	" ", " ", "â", "ä", "à", "á", "ã", "å",		// 40
	"ç", "ñ", "¢", ".", "<", "(", "+", "|",		// 48
	"&", "é", "ê", "ë", "è", "í", "î", "ï",		// 50
	"ì", "ß", "!", "$", "*", ")", ";", "¬",		// 58
	"-", "/", "Â", "Ä", "À", "Á", "Ã", "Å",		// 60
	"Ç", "Ñ", "¦", ",", "%", "_", ">", "?",		// 68
	"ø", "É", "Ê", "Ë", "È", "Í", "Î", "Ï",		// 70
	"Ì", "`", ":", "#", "@", "'", "=", "\"",	// 78
	"Ø", "a", "b", "c", "d", "e", "f", "g",		// 80
	"h", "i", "«", "»", "ð", "ý", "þ", "±",		// 88
	"°", "j", "k", "l", "m", "n", "o", "p",		// 90
	"q", "r", "ª", "º", "æ", "¸", "Æ", "¤",		// 98
	"µ", "~", "s", "t", "u", "v", "w", "x",		// a0
	"y", "z", "¡", "¿", "Ð", "Ý", "Þ", "®",		// a8
	"^", "£", "¥", "·", "©", "§", "¶", "¼",		// b0
	"½", "¾", "[", "]", "¯", "¨", "´", "×",		// b8
	"{", "A", "B", "C", "D", "E", "F", "G",		// c0
	"H", "I", "­", "ô", "ö", "ò", "ó", "õ",		// c8
	"}", "J", "K", "L", "M", "N", "O", "P",		// d0
	"Q", "R", "¹", "û", "ü", "ù", "ú", "ÿ",		// d8
	"\\", "÷", "S", "T", "U", "V", "W", "X",	// e0
	"Y", "Z", "²", "Ô", "Ö", "Ò", "Ó", "Õ",		// e8
	"0", "1", "2", "3", "4", "5", "6", "7",		// f0
	"8", "9", "³", "Û", "Ü", "Ù", "Ú", " ",		// f8
};

// FIX-ME Replace this.
static const unsigned char iso2ebc[256] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 00
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 08
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 10
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 18
	0x40, 0x5a, 0x7f, 0x7b, 0x5b, 0x6c, 0x50, 0x7d,	// 20
	0x4d, 0x5d, 0x5c, 0x4e, 0x6b, 0x60, 0x4b, 0x61,	// 28
	0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7,	// 30
	0xf8, 0xf9, 0x7a, 0x5e, 0x4c, 0x7e, 0x6e, 0x6f,	// 38
	0x7c, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7,	// 40
	0xc8, 0xc9, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6,	// 48
	0xd7, 0xd8, 0xd9, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6,	// 50
	0xe7, 0xe8, 0xe9, 0xba, 0xe0, 0xbb, 0xb0, 0x6d,	// 58
	0x79, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,	// 60
	0x88, 0x89, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96,	// 68
	0x97, 0x98, 0x99, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6,	// 70
	0xa7, 0xa8, 0xa9, 0xc0, 0x4f, 0xd0, 0xa1, 0x00,	// 78
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 80
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 88
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 90
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 98
	0x41, 0xaa, 0x4a, 0xb1, 0x9f, 0xb2, 0x6a, 0xb5,	// a0
	0xbd, 0xb4, 0x9a, 0x8a, 0x5f, 0xca, 0xaf, 0xbc,	// a8
	0x90, 0x8f, 0xea, 0xfa, 0xbe, 0xa0, 0xb6, 0xb3,	// b0
	0x9d, 0xda, 0x9b, 0x8b, 0xb7, 0xb8, 0xb9, 0xab,	// b8
	0x64, 0x65, 0x62, 0x66, 0x63, 0x67, 0x9e, 0x68,	// c0
	0x74, 0x71, 0x72, 0x73, 0x78, 0x75, 0x76, 0x77,	// c8
	0xac, 0x69, 0xed, 0xee, 0xeb, 0xef, 0xec, 0xbf,	// d0
	0x80, 0xfd, 0xfe, 0xfb, 0xfc, 0xad, 0xae, 0x59,	// d8
	0x44, 0x45, 0x42, 0x46, 0x43, 0x47, 0x9c, 0x48,	// e0
	0x54, 0x51, 0x52, 0x53, 0x58, 0x55, 0x56, 0x57,	// e8
	0x8c, 0x49, 0xcd, 0xce, 0xcb, 0xcf, 0xcc, 0xe1,	// f0
	0x70, 0xdd, 0xde, 0xdb, 0xdc, 0x8d, 0x8e, 0xdf	// f8
};

static void finalize(H3270 *session, LIB3270_CHARSET_CONTEXT * context) {
	if(context->buffer) {
		lib3270_free(context->buffer);
	}
	lib3270_free(context);
	session->charset.context = NULL;
}

static const unsigned char to_ebc(const LIB3270_CHARSET_CONTEXT *context, const char *asc) {

	// FIX-ME: Search for ASC in ebc2utf.

	return 0x40;
}

static const char * to_asc(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	size_t offset = (size_t) (ebc & 0xFF); 

	// Check for remapped characters first
	if(context->ebc2asc[offset] != (size_t) -1) {
		return context->buffer + context->ebc2asc[offset];
	}

	// No remap, return default mapping
	return ebc2utf[offset];

}

static const char * to_uc(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	// FIXME: Detect if ebc in the UT range and use proper mapping.

	return to_asc(context, ebc);
}

static const char * to_cg(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	static const struct {
		unsigned short ebc;
		const char *chr;
	} chars[] = {

		{ 0x8c, "≤" }, // CG 0xf7, less or equal "≤"
		{ 0xae, "≥" }, // CG 0xd9, greater or equal "≥"
		{ 0xbe, "≠" }, // CG 0x3e, not equal "≠"
		{ 0xad, "[" }, // "["
		{ 0xbd, "]" }, // "]"
		{ 0xc6, "├" }, // CG 0xa5, left tee
		{ 0xd3, "┼" }, // CG 0xab, plus
		{ 0xa2, "─" }, // CG 0x92, horizontal line
		{ 0xc7, "┴" }, // CG 0xa6, bottom tee
		{ 0xd7, "┬" }, // CG 0xaf, top tee
		{ 0xd6, "┤" }, // CG 0xae, right tee
		{ 0xc5, "┌" }, // CG 0xa4, UL corner
		{ 0xd5, "┐" }, // CG 0xad, UR corner
		{ 0x85, "│" }, // CG 0x184, vertical line
		{ 0xc4, "└" }, // CG 0xa3, LL corner
		{ 0xd4, "┘" }, // CG 0xac, LR corner

		{ 0xf0, "⁰" }, // 0-9 Superscript
		{ 0xf1, "¹" },
		{ 0xf2, "²" },
		{ 0xf3, "³" },
		{ 0xf4, "⁴" },
		{ 0xf5, "⁵" },
		{ 0xf6, "⁶" },
		{ 0xf7, "⁷" },
		{ 0xf8, "⁸" },
		{ 0xf9, "⁹" },

		{ 0xe1, "₁" }, // 1-3 subscript
		{ 0xe2, "₂" },
		{ 0xe3, "₃" },

		{ 0xb8, "÷" }, // Division Sign ÷

	};

	for(size_t ix = 0; ix < sizeof(chars)/sizeof(chars[0]); ix++) {
		if(chars[ix].ebc == ebc) {
			return chars[ix].chr;
		}
	}

	return " ";
}

static const char * to_ld(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	// TODO: Translate line-draw.
	static const struct {
		unsigned short ebc;
		const char *chr;
	} chars[] = {
	};

	for(size_t ix = 0; ix < sizeof(chars)/sizeof(chars[0]); ix++) {
		if(chars[ix].ebc == ebc) {
			return chars[ix].chr;
		}
	}

	return "?";
}

static size_t append(struct _lib3270_charset_context *context, const char *str) {

	size_t offset = context->buflen;
	context->buflen = context->buflen + strlen(str)+1;
	
	if(context->buffer) {
		context->buffer = lib3270_realloc(context->buffer, context->buflen);
	} else {
		context->buffer = lib3270_malloc(context->buflen);
	}

	strcpy(context->buffer + offset, str);

	return offset;
}

static int do_remap(H3270 *session, unsigned short ebc, const char *iso, int scope, unsigned char one_way) {

	// Ignore mappings of EBCDIC control codes and the space character.
	if (ebc <= 0x40) {
		return EINVAL;
	}

	// If they want to map to a NULL or a blank, make it a one-way blank.
	if (iso[0] == 0x0)
		iso = "\x20";

	if (iso[0] == 0x20)
		one_way = 1;

	if (iso[0] <= 0xff) {
		if (scope == BOTH || scope == CS_ONLY) {
			if (ebc > 0x40) {
				session->charset.context->ebc2asc[ebc] = append(session->charset.context,iso);
				if(!one_way && iso[1] == 0x0) {
					session->charset.context->asc2ebc[(int) (iso[0] & 0xFF) ] = ebc;
				}
			}
		}
	}

	return 0;

}

LIB3270_INTERNAL int set_utf_8_charset(H3270 *hSession) {

	debug("%s: Initializing UTF-8",__FUNCTION__);
	
	hSession->charset.context = lib3270_new(struct _lib3270_charset_context);
	hSession->charset.context->buflen = 0;
	hSession->charset.field_mark = "\xb7";
	hSession->charset.blank = " ";

	hSession->charset.asc2ebc = to_ebc;
	hSession->charset.ebc2uc = to_uc;
	hSession->charset.ebc2asc = to_asc;
	hSession->charset.ebc2cg = to_cg;
	hSession->charset.ebc2ld = to_ld;
	hSession->charset.remap = do_remap;
	hSession->charset.finalize = finalize;

	if(!(hSession->charset.host && *hSession->charset.host)) {
		lib3270_replace(hSession->charset.host,"us");
	}

	lib3270_replace(hSession->charset.display,"UTF-8");

	memcpy(hSession->charset.context->asc2ebc, iso2ebc, sizeof(hSession->charset.context->asc2ebc));

	// Clear remap table.
	for(size_t ix = 0; ix < 256; ix++) {
		hSession->charset.context->ebc2asc[ix] = (size_t) -1;
	}

	return 0;
}
