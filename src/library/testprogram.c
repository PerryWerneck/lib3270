/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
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
 
 #include <config.h>
 #include <stdio.h>
 #include <iconv.h>
 #include <lib3270/session.h>
 #include <lib3270/actions.h>
 #include <lib3270/memory.h>
 #include <lib3270/contents.h>
 #include <lib3270/charset.h>
 #include <lib3270/log.h>
 #include <lib3270/trace.h>
 #include <lib3270/script.h>

 #ifdef HAVE_UNISTD_H
	#include <unistd.h>
 #endif // HAVE_UNISTD_H

 #ifndef _WIN32
	#include <signal.h>
 #endif // !_WIN32

 #include <private/session.h>

#if !defined(_WIN32)
 static int enabled = 1;
 static void handle_signal(int sig) {
 	enabled = 0;
 }
 #endif // !_WIN32

 static void run(H3270 *hSession) {
#ifdef _WIN32
	BOOL bRet;
	MSG msg;
	while( (bRet = GetMessage( &msg, NULL, 0, 0 )) != 0) { 
		if (bRet == -1) {
			exit(-1);
		} else {
			TranslateMessage(&msg); 
			DispatchMessage(&msg); 
		}
	} 
#else
	
	signal(SIGINT,handle_signal);
	signal(SIGTERM,handle_signal);
	signal(SIGQUIT,handle_signal);
	signal(SIGHUP,handle_signal);

	while(enabled) {
		if(lib3270_mainloop_run(hSession,1) < 0) {
			break;
		}
	}

	signal(SIGINT,SIG_DFL);
	signal(SIGTERM,SIG_DFL);
	signal(SIGQUIT,SIG_DFL);
	signal(SIGHUP,SIG_DFL);

#endif
 }

 static int show_pattern(H3270 *hSession) {

	printf("\n------------------------- Testing charset: %s\n",lib3270_get_display_charset(hSession));

	lib3270_screen_display_pattern(hSession);
	unsigned int cols = lib3270_screen_get_width(hSession);

	for(unsigned int row = 0; row < lib3270_screen_get_height(hSession); row++) {

		int baddr = lib3270_translate_to_address(hSession,row+1,1);
		lib3270_autoptr(char) line = lib3270_get_string_at_address(hSession,baddr,cols,0);
		printf("%03d %05d |%s|\n",row,baddr,line);

	}

	return 0;

 }

 static int show_charset(H3270 *hSession) {

	lib3270_screen_display_charset(hSession);
	unsigned int cols = lib3270_screen_get_width(hSession);

	for(unsigned int row = 0; row < lib3270_screen_get_height(hSession); row++) {

		int baddr = lib3270_translate_to_address(hSession,row+1,1);
		lib3270_autoptr(char) line = lib3270_get_string_at_address(hSession,baddr,cols,0);
		printf("%03d %05d |%s|\n",row,baddr,line);

	}

	unsigned char chr;
	const char *src;

	// Character 0x41 is Required Space (RSP) corresponds to UTF U+00A0
	src = "\u00A0";
	chr = hSession->charset.asc2ebc(hSession->charset.context,&src);
	if(chr != 0x41) {
		printf("Character '\u00A0' should be converted to 0x41, was converted to 0x%02x\n",(int) chr);
	}

	// Character 0x40 is the space character (SP), and is utf U+0020
	src = "\u0020";
	chr = hSession->charset.asc2ebc(hSession->charset.context,&src);
	if(chr != 0x40) {
		printf("Character '\u0020' should be converted to 0x40, was converted to 0x%02x\n",(int) chr);
	}


	return 0;

 }

 static int test_connect(H3270 *hSession) {

	lib3270_session_connect(hSession,60);

	run(hSession);

	lib3270_session_disconnect(hSession);

	return 0;
 }

 static int test_script(H3270 *hSession) {

	lib3270_session_run_script_file(hSession,"testscripts/mvs-admin.script");;
	run(hSession);
	lib3270_session_disconnect(hSession);
	return 0;

 }

 static int test_erase(H3270 *hSession) {
 	lib3270_session_run_script_text(
		hSession,
		"test.script",
		"connect\nwait(Logon ===>)\ninput(abcdefghijklmnop\\b\\b\\b\\b\\bX)\nerase"
	);
	run(hSession);
	lib3270_session_disconnect(hSession);
	return 0;
 }

 static int test_input(H3270 *hSession) {
 	lib3270_session_run_script_text(
		hSession,
		"test.script",
		"connect\nwait(Logon ===>)\ninput(a)"
	);
	run(hSession);
	lib3270_session_disconnect(hSession);
	return 0;
 }

 static int test_select(H3270 *hSession) {

	lib3270_unselect(hSession);

	return 0;
 }

 int main(int argc, const char *argv[]) {

	static const struct {
		const char *name;
		int (*exec)(H3270 *);
	} testcases[] = {
		{ "pattern", 	show_pattern	},
		{ "charset", 	show_charset	},
		{ "connect", 	test_connect	},
		{ "select", 	test_select		},
		{ "script", 	test_script		},
		{ "erase",		test_erase		},
		{ "input",		test_input		}
	};

	size_t arg;
	size_t ix;

#ifdef _WIN32
	{
		WSADATA WSAData;
		WSAStartup(MAKEWORD(2,2), &WSAData);
	}
#endif // _WIN32

	lib3270_autoptr(H3270) hSession = lib3270_session_new(NULL,0,NULL,NULL);

	lib3270_set_toggle(hSession,LIB3270_TOGGLE_DS_TRACE,1);
	lib3270_set_toggle(hSession,LIB3270_TOGGLE_NETWORK_TRACE,1);
	lib3270_set_toggle(hSession,LIB3270_TOGGLE_EVENT_TRACE,1);
	lib3270_set_toggle(hSession,LIB3270_TOGGLE_SCREEN_TRACE,1);
	lib3270_set_toggle(hSession,LIB3270_TOGGLE_SSL_TRACE,1);

	unlink("lib3270.trace");
	lib3270_trace_open_file(hSession,"lib3270.trace");

	unlink("lib3270.log");
	lib3270_log_open_file(hSession,"lib3270.log",86400);

	for(arg = 0; arg < argc; arg++) {

		for(ix = 0; ix < (sizeof(testcases)/sizeof(testcases[0])); ix++) {

			if(!strcasecmp(testcases[ix].name,argv[arg])) {
				printf("\n------------ %s ------------\n",testcases[ix].name);
				int rc = testcases[ix].exec(hSession);
				printf("\n\nRC=%d\n",rc);
				break;
			}
		}

	}
	

 }

