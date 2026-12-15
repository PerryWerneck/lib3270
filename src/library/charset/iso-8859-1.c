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

// ISO-8859-1 Character Set tables
// References: 
//		https://www.fileformat.info/info/charset/ISO-8859-1/list.htm
//		https://www.ibm.com/docs/en/informix-servers/15.0.x?topic=SSGU8G_15.0.x/com.ibm.excal.doc/ids_excal_144.html

#include <config.h>
#include <string.h>
#include <lib3270/memory.h>
#include <lib3270/charset.h>
#include <private/session.h>
#include <private/charset.h>
#include <private/trace.h>
#include <X11keysym.h>
#include <private/log.h>

#include <X11keysym.h>

struct _lib3270_charset_context {
	int dummy;
};

static void finalize(H3270 *session, LIB3270_CHARSET_CONTEXT * context) {
	lib3270_free(context);
	session->charset.context = NULL;
}

static const unsigned char to_ebc(const LIB3270_CHARSET_CONTEXT *, const char **asc) {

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


	unsigned char ebc = iso2ebc[(size_t) ( (*asc)[0] & 0xFF )];
	(*asc)++;

	return ebc;
}

static const char * to_asc(const LIB3270_CHARSET_CONTEXT *, unsigned short ebc) {

	static const char * ebc2iso[256] = {
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 00
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 08
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 10
		"\x20", "\x20", "\x20", "\x20", "\x2a", "\x20", "\x3b", "\x20",	// 18
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 20
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 28
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 30
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 38
		"\x20", "\x20", "\xe2", "\xe4", "\xe0", "\xe1", "\xe3", "\xe5",	// 40
		"\xe7", "\xf1", "\xa2", "\x2e", "\x3c", "\x28", "\x2b", "\x7c",	// 48
		"\x26", "\xe9", "\xea", "\xeb", "\xe8", "\xed", "\xee", "\xef",	// 50
		"\xec", "\xdf", "\x21", "\x24", "\x2a", "\x29", "\x3b", "\xac",	// 58
		"\x2d", "\x2f", "\xc2", "\xc4", "\xc0", "\xc1", "\xc3", "\xc5",	// 60
		"\xc7", "\xd1", "\xa6", "\x2c", "\x25", "\x5f", "\x3e", "\x3f",	// 68
		"\xf8", "\xc9", "\xca", "\xcb", "\xc8", "\xcd", "\xce", "\xcf",	// 70
		"\xcc", "\x60", "\x3a", "\x23", "\x40", "\x27", "\x3d", "\x22",	// 78
		"\xd8", "\x61", "\x62", "\x63", "\x64", "\x65", "\x66", "\x67",	// 80
		"\x68", "\x69", "\xab", "\xbb", "\xf0", "\xfd", "\xfe", "\xb1",	// 88
		"\xb0", "\x6a", "\x6b", "\x6c", "\x6d", "\x6e", "\x6f", "\x70",	// 90
		"\x71", "\x72", "\xaa", "\xba", "\xe6", "\xb8", "\xc6", "\xa4",	// 98
		"\xb5", "\x7e", "\x73", "\x74", "\x75", "\x76", "\x77", "\x78",	// a0
		"\x79", "\x7a", "\xa1", "\xbf", "\xd0", "\xdd", "\xde", "\xae",	// a8
		"\x5e", "\xa3", "\xa5", "\xb7", "\xa9", "\xa7", "\xb6", "\xbc",	// b0
		"\xbd", "\xbe", "\x5b", "\x5d", "\xaf", "\xa8", "\xb4", "\xd7",	// b8
		"\x7b", "\x41", "\x42", "\x43", "\x44", "\x45", "\x46", "\x47",	// c0
		"\x48", "\x49", "\xad", "\xf4", "\xf6", "\xf2", "\xf3", "\xf5",	// c8
		"\x7d", "\x4a", "\x4b", "\x4c", "\x4d", "\x4e", "\x4f", "\x50",	// d0
		"\x51", "\x52", "\xb9", "\xfb", "\xfc", "\xf9", "\xfa", "\xff",	// d8
		"\x5c", "\xf7", "\x53", "\x54", "\x55", "\x56", "\x57", "\x58",	// e0
		"\x59", "\x5a", "\xb2", "\xd4", "\xd6", "\xd2", "\xd3", "\xd5",	// e8
		"\x30", "\x31", "\x32", "\x33", "\x34", "\x35", "\x36", "\x37",	// f0
		"\x38", "\x39", "\xb3", "\xdb", "\xdc", "\xd9", "\xda", "\x20",	// f8
	};

	return ebc2iso[(size_t) (ebc & 0xFF)];

}

static const char * to_uc(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	static const char * ebc2uc[256] = {
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 00
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 08
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 10
		"\x20", "\x20", "\x20", "\x20", "\x2a", "\x20", "\x3b", "\x20",	// 18
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 20
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 28
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 30
		"\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",	// 38
		"\x20", "\x20", "\xc2", "\xc4", "\xc0", "\xc1", "\xc3", "\xc5",	// 40
		"\xc7", "\xd1", "\xa2", "\x2e", "\x3c", "\x28", "\x2b", "\x7c",	// 48
		"\x26", "\xc9", "\xca", "\xcb", "\xc8", "\xcd", "\xce", "\xcf",	// 50
		"\xcc", "\x53\x53", "\x21", "\x24", "\x2a", "\x29", "\x3b", "\xac",	// 58
		"\x2d", "\x2f", "\xc2", "\xc4", "\xc0", "\xc1", "\xc3", "\xc5",	// 60
		"\xc7", "\xd1", "\xa6", "\x2c", "\x25", "\x5f", "\x3e", "\x3f",	// 68
		"\xd8", "\xc9", "\xca", "\xcb", "\xc8", "\xcd", "\xce", "\xcf",	// 70
		"\xcc", "\x60", "\x3a", "\x23", "\x40", "\x27", "\x3d", "\x22",	// 78
		"\xd8", "\x41", "\x42", "\x43", "\x44", "\x45", "\x46", "\x47",	// 80
		"\x48", "\x49", "\xab", "\xbb", "\xd0", "\xdd", "\xde", "\xb1",	// 88
		"\xb0", "\x4a", "\x4b", "\x4c", "\x4d", "\x4e", "\x4f", "\x50",	// 90
		"\x51", "\x52", "\xaa", "\xba", "\xc6", "\xb8", "\xc6", "\xa4",	// 98
		"\xb5", "\x7e", "\x53", "\x54", "\x55", "\x56", "\x57", "\x58",	// a0
		"\x59", "\x5a", "\xa1", "\xbf", "\xd0", "\xdd", "\xde", "\xae",	// a8
		"\x5e", "\xa3", "\xa5", "\xb7", "\xa9", "\xa7", "\xb6", "\xbc",	// b0
		"\xbd", "\xbe", "\x5b", "\x5d", "\xaf", "\xa8", "\xb4", "\xd7",	// b8
		"\x7b", "\x41", "\x42", "\x43", "\x44", "\x45", "\x46", "\x47",	// c0
		"\x48", "\x49", "\xad", "\xd4", "\xd6", "\xd2", "\xd3", "\xd5",	// c8
		"\x7d", "\x4a", "\x4b", "\x4c", "\x4d", "\x4e", "\x4f", "\x50",	// d0
		"\x51", "\x52", "\xb9", "\xdb", "\xdc", "\xd9", "\xda", "\xff",	// d8
		"\x5c", "\xf7", "\x53", "\x54", "\x55", "\x56", "\x57", "\x58",	// e0
		"\x59", "\x5a", "\xb2", "\xd4", "\xd6", "\xd2", "\xd3", "\xd5",	// e8
		"\x30", "\x31", "\x32", "\x33", "\x34", "\x35", "\x36", "\x37",	// f0
		"\x38", "\x39", "\xb3", "\xdb", "\xdc", "\xd9", "\xda", "\x20",	// f8
	};

	return ebc2uc[(size_t) (ebc & 0xFF)];
}

static const char * to_cg(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	static const struct {
		unsigned short ebc;
		const char *chr;
	} chars[] = {

		{ 0x8c, " " }, // CG 0xf7, less or equal "≤"
		{ 0xae, " " }, // CG 0xd9, greater or equal "≥"
		{ 0xbe, " " }, // CG 0x3e, not equal "≠"
		{ 0xad, "[" }, // "["
		{ 0xbd, "]" }, // "]"
		{ 0xc6, "+" }, // CG 0xa5, left tee
		{ 0xd3, "+" }, // CG 0xab, plus
		{ 0xa2, "-" }, // CG 0x92, horizontal line
		{ 0xc7, "+" }, // CG 0xa6, bottom tee
		{ 0xd7, "+" }, // CG 0xaf, top tee
		{ 0xd6, "+" }, // CG 0xae, right tee
		{ 0xc5, "+" }, // CG 0xa4, UL corner
		{ 0xd5, "+" }, // CG 0xad, UR corner
		{ 0x85, "|" }, // CG 0x184, vertical line
		{ 0xc4, "+" }, // CG 0xa3, LL corner
		{ 0xd4, "+" }, // CG 0xac, LR corner

		{ 0xf0, " " }, // 0-9 Superscript
		{ 0xf1, " " },
		{ 0xf2, " " },
		{ 0xf3, " " },
		{ 0xf4, " " },
		{ 0xf5, " " },
		{ 0xf6, " " },
		{ 0xf7, " " },
		{ 0xf8, " " },
		{ 0xf9, " " },

		{ 0xe1, " " }, // 1-3 subscript
		{ 0xe2, " " },
		{ 0xe3, " " },

		{ 0xb8, "\xf7" }, // Division Sign ÷

	};

	for(size_t ix = 0; ix < sizeof(chars)/sizeof(chars[0]); ix++) {
		if(chars[ix].ebc == ebc) {
			return chars[ix].chr;
		}
	}

	return " ";
}

static const char * to_ld(const LIB3270_CHARSET_CONTEXT *context, unsigned short ebc) {

	static const struct {
		unsigned short ebc;
		const char *chr;
	} chars[] = {
		{ 0x6C, "+" },
		{ 0x6B, "+" }, 
		{ 0x6D, "+" },
		{ 0x6A, "+" },
		{ 0x71, "-" },
		{ 0x78, "|" },
		{ 0x6E, "+" }
	};

	for(size_t ix = 0; ix < sizeof(chars)/sizeof(chars[0]); ix++) {
		if(chars[ix].ebc == ebc) {
			return chars[ix].chr;
		}
	}

	return "?";
}


LIB3270_INTERNAL int set_iso_8859_1_charset(H3270 *hSession, const char *host_charset) {

	// Compound literals are not constant initializers for static storage (C11).
	static const unsigned short charset_us[] = {
		0x00, 0x00
	};

	static const unsigned short charset_bracket[] = {
		0xad, '[',
		0xba, XK_Yacute,
		0xbd, ']',
		0xbb, XK_diaeresis,
		0x00, 0x00
	};

	static const unsigned short charset_cp500[] = {
		0x4a, '[',
		0x4f, '!',
		0x5a, ']',
		0x5f, '^',
		0xb0, XK_percent,
		0xba, XK_notsign,
		0xbb, XK_bar,
		0x00, 0x00
	};

	static const struct {
		const char				* name;
		unsigned long			  cgcsgid;
		const unsigned short	* chr;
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

	debug("%s: Initializing ISO-8859-1",__FUNCTION__);
	
	static const char *symbols[LIB3270_SYMBOL_CUSTOM] = {
		" ",	// LIB3270_SYMBOL_BLANK
		"\xb7",	// LIB3270_SYMBOL_FIELD_MARK

		// • Column 1 ([4]): Indicates an active physical/logical connection to a 3174/3274-style Control Unit (or TCP/IP host emulating one).
		"4",	// LIB3270_SYMBOL_CONNECTED
		
		// • Column 2 (A or B): Indicates the protocol mode (in TN3270 emulators, A = standard TN3270, B = TN3270E; on physical hardware, it denoted coax port group A or B).
		"A",	// LIB3270_SYMBOL_TN3270	
		"B",	// LIB3270_SYMBOL_TN3270E
		
		// • Column 3 (∎, N, S, or ?): Indicates the session ownership/state:
		//		• ∎ (solid rectangle): Active 3270 host application session (LU-LU mode).
		//		• S or stick figure (🧍): SSCP-LU (system services / VTAM) session.
		//		• N: NVT (ASCII/line) mode.
		//		• ?: Unbound (connected to the server, but not yet bound to an LU
		"*",		// LIB3270_SYMBOL_LU_LU
		"S",		// LIB3270_SYMBOL_SSCP_LU
		"N",		// LIB3270_SYMBOL_NVT
		"?",		// LIB3270_SYMBOL_UNBOUND
		
		"A",		// LIB3270_SYMBOL_ANSI

		"T",		// LIB3270_SYMBOL_TYPEAHEAD
		"P",		// LIB3270_SYMBOL_PRINTER
		"S",		// 	LIB3270_SYMBOL_SCRIPT_RUNNING
		"P",		// 	LIB3270_SYMBOL_SCRIPT_WAITING

	};

	hSession->charset.context = lib3270_new(struct _lib3270_charset_context);
	hSession->charset.symbols = symbols;

	hSession->charset.asc2ebc = to_ebc;
	hSession->charset.ebc2uc = to_uc;
	hSession->charset.ebc2asc = to_asc;
	hSession->charset.ebc2cg = to_cg;
	hSession->charset.ebc2ld = to_ld;
	hSession->charset.finalize = finalize;

	lib3270_replace(hSession->charset.display,"ISO-8859-1");

	// Apply host charset remaps.
	lib3270_remap_clear(hSession);
	for(size_t charset = 0; charset < (sizeof(host_charsets)/sizeof(host_charsets[0]));charset++) {

		if(!strcasecmp(host_charset,host_charsets[charset].name)) {

			int c;

			lib3270_replace(hSession->charset.host,host_charsets[charset].name);
			hSession->charset.cgcsgid = host_charsets[charset].cgcsgid;

			for(c=0; host_charsets[charset].chr[c]; c+=2) {
				char iso[2] = { (char) host_charsets[charset].chr[c+1], 0x0 };
				lib3270_remap_char(
					hSession,
					host_charsets[charset].chr[c], 
					iso, 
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

// Print UTF-8 table.

// iconv_t cd = iconv_open("UTF-8", "ISO-8859-1");
// if(cd == (iconv_t) -1) {
// 	perror("iconv_open");
// 	return 1;
// }

// for(int i = 0; i < 256; i++) {
// 	unsigned char iso = (unsigned char) ebc2iso[i][0];
// 	char in_storage[1] = { (char) iso };
// 	char out_storage[8];

// 	char *inbuf = in_storage;
// 	char *outbuf = out_storage;
// 	size_t inleft = 1;
// 	size_t outleft = sizeof(out_storage);

// 	if(iconv(cd, &inbuf, &inleft, &outbuf, &outleft) == (size_t) -1) {
// 		fprintf(stderr, "iconv failed for 0x%02x: %s\n", iso, strerror(errno));
// 		iconv_close(cd);
// 		return 1;
// 	}

// 	size_t n = sizeof(out_storage) - outleft;

// 	if(i % 8 == 0)
// 		fputs("\t\t", stdout);

// 	fputc('"', stdout);
// 	for(size_t b = 0; b < n; b++) {
// 		unsigned char c = (unsigned char) out_storage[b];
// 		if(c == '"' || c == '\\')
// 			fputc('\\', stdout);
// 		fputc(c, stdout);
// 	}
// 	fputc('"', stdout);

// 	if(i % 8 == 7)
// 		printf(",\t// %02x\n", i & ~7);
// 	else
// 		fputs(", ", stdout);
// }

// iconv_close(cd);
// return 0;
