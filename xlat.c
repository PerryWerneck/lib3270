

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <iconv.h>

int main(int argc, char *argv[]) {

	const char * ebc2iso[256] = {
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

	(void) argc;
	(void) argv;

	iconv_t cd = iconv_open("UTF-8", "ISO-8859-1");
	if(cd == (iconv_t) -1) {
		perror("iconv_open");
		return 1;
	}

	for(int i = 0; i < 256; i++) {
		unsigned char iso = (unsigned char) ebc2iso[i][0];
		char in_storage[1] = { (char) iso };
		char out_storage[8];

		char *inbuf = in_storage;
		char *outbuf = out_storage;
		size_t inleft = 1;
		size_t outleft = sizeof(out_storage);

		if(iconv(cd, &inbuf, &inleft, &outbuf, &outleft) == (size_t) -1) {
			fprintf(stderr, "iconv failed for 0x%02x: %s\n", iso, strerror(errno));
			iconv_close(cd);
			return 1;
		}

		size_t n = sizeof(out_storage) - outleft;

		if(i % 8 == 0)
			fputs("\t\t", stdout);

		fputc('"', stdout);
		for(size_t b = 0; b < n; b++) {
			unsigned char c = (unsigned char) out_storage[b];
			if(c == '"' || c == '\\')
				fputc('\\', stdout);
			fputc(c, stdout);
		}
		fputc('"', stdout);

		if(i % 8 == 7)
			printf(",\t// %02x\n", i & ~7);
		else
			fputs(", ", stdout);
	}

	iconv_close(cd);
	return 0;
}