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
#include <private/log.h>
#include <private/intl.h>

struct _lib3270_charset_context {
	int dunno;
};

// FIX-ME Replace this.
// static const unsigned char iso2ebc[256] = {
// 	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 00
// 	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 08
// 	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 10
// 	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 18
// 	0x40, 0x5a, 0x7f, 0x7b, 0x5b, 0x6c, 0x50, 0x7d,	// 20
// 	0x4d, 0x5d, 0x5c, 0x4e, 0x6b, 0x60, 0x4b, 0x61,	// 28
// 	0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7,	// 30
// 	0xf8, 0xf9, 0x7a, 0x5e, 0x4c, 0x7e, 0x6e, 0x6f,	// 38
// 	0x7c, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7,	// 40
// 	0xc8, 0xc9, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6,	// 48
// 	0xd7, 0xd8, 0xd9, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6,	// 50
// 	0xe7, 0xe8, 0xe9, 0xba, 0xe0, 0xbb, 0xb0, 0x6d,	// 58
// 	0x79, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,	// 60
// 	0x88, 0x89, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96,	// 68
// 	0x97, 0x98, 0x99, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6,	// 70
// 	0xa7, 0xa8, 0xa9, 0xc0, 0x4f, 0xd0, 0xa1, 0x00,	// 78
// 	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 80
// 	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 88
// 	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 90
// 	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// 98
// 	0x41, 0xaa, 0x4a, 0xb1, 0x9f, 0xb2, 0x6a, 0xb5,	// a0
// 	0xbd, 0xb4, 0x9a, 0x8a, 0x5f, 0xca, 0xaf, 0xbc,	// a8
// 	0x90, 0x8f, 0xea, 0xfa, 0xbe, 0xa0, 0xb6, 0xb3,	// b0
// 	0x9d, 0xda, 0x9b, 0x8b, 0xb7, 0xb8, 0xb9, 0xab,	// b8
// 	0x64, 0x65, 0x62, 0x66, 0x63, 0x67, 0x9e, 0x68,	// c0
// 	0x74, 0x71, 0x72, 0x73, 0x78, 0x75, 0x76, 0x77,	// c8
// 	0xac, 0x69, 0xed, 0xee, 0xeb, 0xef, 0xec, 0xbf,	// d0
// 	0x80, 0xfd, 0xfe, 0xfb, 0xfc, 0xad, 0xae, 0x59,	// d8
// 	0x44, 0x45, 0x42, 0x46, 0x43, 0x47, 0x9c, 0x48,	// e0
// 	0x54, 0x51, 0x52, 0x53, 0x58, 0x55, 0x56, 0x57,	// e8
// 	0x8c, 0x49, 0xcd, 0xce, 0xcb, 0xcf, 0xcc, 0xe1,	// f0
// 	0x70, 0xdd, 0xde, 0xdb, 0xdc, 0x8d, 0x8e, 0xdf	// f8
// };

static void finalize(H3270 *session, LIB3270_CHARSET_CONTEXT * context) {
	lib3270_free(context);
	session->charset.context = NULL;
}

static const unsigned char to_ebc(const LIB3270_CHARSET_CONTEXT *context, const char **asc) {

	// First check single byte chars


	// Then check double byte chars

	// Not found, return 0x00	
	return 0x00;
}

static const char * to_asc(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	static const char * ebc2utf[256] = {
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

	return ebc2utf[(size_t) (ebc & 0xFF)];
}

static const char * to_uc(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	static const char * ebc2uc[256] = {
		" ", " ", " ", " ", " ", " ", " ", " ",		// 00
		" ", " ", " ", " ", " ", " ", " ", " ",		// 08
		" ", " ", " ", " ", " ", " ", " ", " ",		// 10
		" ", " ", " ", " ", "*", " ", ";", " ",		// 18
		" ", " ", " ", " ", " ", " ", " ", " ",		// 20
		" ", " ", " ", " ", " ", " ", " ", " ",		// 28
		" ", " ", " ", " ", " ", " ", " ", " ",		// 30
		" ", " ", " ", " ", " ", " ", " ", " ",		// 38
		" ", " ", "Â", "Ä", "À", "Á", "Ã", "Å",		// 40
		"Ç", "Ñ", "¢", ".", "<", "(", "+", "|",		// 48
		"&", "É", "Ê", "Ë", "È", "Í", "Î", "Ï",		// 50
		"Ì", "SS", "!", "$", "*", ")", ";", "¬",	// 58
		"-", "/", "Â", "Ä", "À", "Á", "Ã", "Å",		// 60
		"Ç", "Ñ", "¦", ",", "%", "_", ">", "?",		// 68
		"Ø", "É", "Ê", "Ë", "È", "Í", "Î", "Ï",		// 70
		"Ì", "`", ":", "#", "@", "'", "=", "\"",	// 78
		"Ø", "A", "B", "C", "D", "E", "F", "G",		// 80
		"H", "I", "«", "»", "Ð", "Ý", "Þ", "±",		// 88
		"°", "J", "K", "L", "M", "N", "O", "P",		// 90
		"Q", "R", "ª", "º", "Æ", "¸", "Æ", "¤",		// 98
		"Μ", "~", "S", "T", "U", "V", "W", "X",		// a0
		"Y", "Z", "¡", "¿", "Ð", "Ý", "Þ", "®",		// a8
		"^", "£", "¥", "·", "©", "§", "¶", "¼",		// b0
		"½", "¾", "[", "]", "¯", "¨", "´", "×",		// b8
		"{", "A", "B", "C", "D", "E", "F", "G",		// c0
		"H", "I", "­", "Ô", "Ö", "Ò", "Ó", "Õ",		// c8
		"}", "J", "K", "L", "M", "N", "O", "P",		// d0
		"Q", "R", "¹", "Û", "Ü", "Ù", "Ú", "Ÿ",		// d8
		"\\", "÷", "S", "T", "U", "V", "W", "X",	// e0
		"Y", "Z", "²", "Ô", "Ö", "Ò", "Ó", "Õ",		// e8
		"0", "1", "2", "3", "4", "5", "6", "7",		// f0
		"8", "9", "³", "Û", "Ü", "Ù", "Ú", " ",		// f8
	};

	return ebc2uc[(size_t) (ebc & 0xFF)];

}

static const char * to_cg(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	static const struct {
		unsigned short ebc;
		const char *chr;
	} chars[] = {

		{ 0x8c, "≤" }, // CG, less or equal "≤"
		{ 0xae, "≥" }, // CG, greater or equal "≥"
		{ 0xbe, "≠" }, // CG, not equal "≠"
		{ 0xad, "[" }, // "["
		{ 0xbd, "]" }, // "]"
		{ 0xc6, "├" }, // CG, left tee
		{ 0xd3, "┼" }, // CG, plus
		{ 0xa2, "─" }, // CG, horizontal line
		{ 0xc7, "┴" }, // CG, bottom tee
		{ 0xd7, "┬" }, // CG, top tee
		{ 0xd6, "┤" }, // CG, right tee
		{ 0xc5, "┌" }, // CG, UL corner
		{ 0xd5, "┐" }, // CG, UR corner
		{ 0x85, "│" }, // CG, vertical line
		{ 0xc4, "└" }, // CG, LL corner
		{ 0xd4, "┘" }, // CG, LR corner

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

	// FIX-ME: Find the right values.

	static const struct {
		unsigned short ebc;
		const char *chr;
	} chars[] = {
						// left tee ┣
						// bottom tee ┻
						// top tee ┳
						// tee ┫
		{ 0x6C, "┏" },	// UL corner ┏
		{ 0x6B, "┓" },	// UR corner ┓
		{ 0x6D, "┗" },	// LL corner ┗
		{ 0x6A, "┛" },	// LR corner ┛
		{ 0x71, "━" },	// horizontal line ━
		{ 0x78, "┃" },	// vertical line ┃
		{ 0x6E, "╋" }	// plus ╋
	};

	for(size_t ix = 0; ix < sizeof(chars)/sizeof(chars[0]); ix++) {
		if(chars[ix].ebc == ebc) {
			return chars[ix].chr;
		}
	}

	return "⍰";
}

static const char * program_message(const LIB3270_MESSAGE id) {

	static const char *messages[] = {
#ifdef DEBUG
		"Ready/Debug",		
#else
		"",		
#endif
		N_( "❌ System" ),
		N_( "❌ Wait" ),
		N_( "❌ Connected" ),
		N_( "❌ Not Connected" ),
		N_( "❌" ),
		N_( "❌ -f" ),
		N_( "❌ Protected" ),
		N_( "❌ Numeric" ),
		N_( "❌ Overflow" ),
		N_( "❌ Inhibit" ),
		N_( "❌" ),
		N_( "❌" ),
		N_( "❌ Resolving" ),
		N_( "❌ Connecting" )
	};

	if( id < (sizeof(messages)/sizeof(messages[0]))) {
		return dgettext(GETTEXT_PACKAGE,messages[id]);
	}

	return _("❌ unknown");

}

LIB3270_INTERNAL int set_utf_8_charset(H3270 *hSession, const char *host_charset) {

	struct charset_item  {
		unsigned short	  ebc;
		const char		* utf;
	};

	// Compound literals are not constant initializers for static storage (C11).
	static const struct charset_item charset_us[] = {
		{ 0x00, NULL }
	};

	static const struct charset_item charset_bracket[] = {
		{ 0xad, "[" 	},
		{ 0xba, "Ý"		}, // XK_Yacute,
		{ 0xbd, "]" 	},
		{ 0xbb, "¨"		}, // XK_diaeresis,
		{ 0x00, NULL	}
	};

	static const struct charset_item charset_cp500[] = {
		{ 0x4a, "["		},
		{ 0x4f, "!"		},
		{ 0x5a, "]"		},
		{ 0x5f, "^"		},
		{ 0xb0, "%"		}, // XK_percent,
		{ 0xba, "¬"		}, // XK_notsign,
		{ 0xbb, "|"		}, // XK_bar,
		{ 0x00, NULL	}
	};

	static const struct {
		const char			* name;
		unsigned long		  cgcsgid;
		const struct charset_item	* chr;
	} host_charsets[] = {
		{
			"us",
			LIB3270_DEFAULT_CGEN | LIB3270_DEFAULT_CSET,
			charset_us
		},

		{
			"bracket",
			LIB3270_DEFAULT_CGEN|LIB3270_DEFAULT_CSET,
			charset_bracket
		},

		{
			"cp500",
			LIB3270_DEFAULT_CGEN|0x000001F4,
			charset_cp500
		}

	};

	debug("%s: Initializing UTF-8",__FUNCTION__);

	static const char *symbols[LIB3270_SYMBOL_CUSTOM] = {
		" ",	// LIB3270_SYMBOL_BLANK
		"·",	// LIB3270_SYMBOL_FIELD_MARK

		// • Column 1 ([4]): Indicates an active physical/logical connection to a 3174/3274-style Control Unit (or TCP/IP host emulating one).
		"④",	// LIB3270_SYMBOL_CONNECTED
		
		// • Column 2 (A or B): Indicates the protocol mode (in TN3270 emulators, A = standard TN3270, B = TN3270E; on physical hardware, it denoted coax port group A or B).
		"A",	// LIB3270_SYMBOL_TN3270	
		"B",	// LIB3270_SYMBOL_TN3270E
		
		// • Column 3 (∎, N, S, or ?): Indicates the session ownership/state:
		//		• ∎ (solid rectangle): Active 3270 host application session (LU-LU mode).
		//		• S or stick figure (🧍): SSCP-LU (system services / VTAM) session.
		//		• N: NVT (ASCII/line) mode.
		//		• ?: Unbound (connected to the server, but not yet bound to an LU
		"∎",		// LIB3270_SYMBOL_LU_LU
		"🧍",		// LIB3270_SYMBOL_SSCP_LU
		"N",		// LIB3270_SYMBOL_NVT
		"?",		// LIB3270_SYMBOL_UNBOUND

		"A",		// LIB3270_SYMBOL_ANSI

		"Ⓣ",		// LIB3270_SYMBOL_TYPEAHEAD
		"🖶",		// LIB3270_SYMBOL_PRINTER

	};
	
	hSession->charset.context = lib3270_new(struct _lib3270_charset_context);
	hSession->charset.program_message = program_message;
	hSession->charset.symbols = symbols;

	hSession->charset.asc2ebc = to_ebc;
	hSession->charset.ebc2asc = to_asc;
	hSession->charset.ebc2uc = to_uc;
	hSession->charset.ebc2cg = to_cg;
	hSession->charset.ebc2ld = to_ld;
	hSession->charset.finalize = finalize;

	lib3270_replace(hSession->charset.display,"UTF-8");

	lib3270_remap_clear(hSession);
	for(size_t charset = 0; charset < (sizeof(host_charsets)/sizeof(host_charsets[0]));charset++) {

		if(!strcasecmp(host_charset,host_charsets[charset].name)) {

			lib3270_replace(hSession->charset.host,host_charsets[charset].name);
			hSession->charset.cgcsgid = host_charsets[charset].cgcsgid;

			for(int c=0; host_charsets[charset].chr[c].utf; c+=2) {
				
				lib3270_remap_char(
					hSession,
					host_charsets[charset].chr[c].ebc, 
					host_charsets[charset].chr[c].utf, 
					REMAP_BOTH
				);

			}

			trace_ds(hSession,
				"Host charset=%s display charset=%s remap=%s", 
					hSession->charset.host, 
					hSession->charset.display,
					host_charsets[charset].name
			);

			return 0;
		}

	}
	
	hSession->charset.cgcsgid = LIB3270_DEFAULT_CGEN | LIB3270_DEFAULT_CSET;
	lib3270_replace(hSession->charset.host,"us");
	return EINVAL;
}
