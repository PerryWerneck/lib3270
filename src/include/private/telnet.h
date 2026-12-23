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

/// @brief Global declarations for telnet.c.

#include <config.h>

/* Spelled-out tty control character. */
struct ctl_char {
	const char *name;
	char value[3];
};

/// @brief Send telnet AO.
LIB3270_INTERNAL void net_abort(H3270 *hSession);

/// @brief Add IAC EOR to a buffer.
LIB3270_INTERNAL void net_add_eor(unsigned char *buf, int len);

/// @brief Send telnet break, which is used to implement 3270 ATTN.
LIB3270_INTERNAL void net_break(H3270 *hSession);

/// @brief Send telnet IP.
LIB3270_INTERNAL void net_interrupt(H3270 *hSession);

///
/// @brief Send 3270 output over the network.
///
/// Send 3270 output over the network:
/// - Prepend TN3270E header
/// - Expand IAC to IAC IAC
/// - Append IAC EOR
///
/// @param hSession Session handle
///
LIB3270_INTERNAL void net_output(H3270 *hSession);

/// @brief Send a character of user data over the network in ANSI mode.
/// @param hSession	Session handle.
/// @param c			Character to send.
LIB3270_INTERNAL void net_sendc(H3270 *hSession, char c);

/// @brief Send a null-terminated string of user data in ANSI mode.
///
/// @param hSession	Session handle.
/// @param s			String to send.
LIB3270_INTERNAL void net_sends(H3270 *hSession, const char *s);

/// @brief Sends the ERASE character in ANSI mode.
LIB3270_INTERNAL void net_send_erase(H3270 *hSession);

/// @brief Sends the KILL character in ANSI mode.
LIB3270_INTERNAL void net_send_kill(H3270 *hSession);

/// @brief Sends the WERASE character in ANSI mode.
LIB3270_INTERNAL void net_send_werase(H3270 *hSession);

LIB3270_INTERNAL void space3270out(H3270 *hSession, int n);

#if defined(X3270_TRACE)
LIB3270_INTERNAL void trace_netdata(H3270 *hSession, char direction, unsigned const char *buf, int len);
#else
#define trace_netdata(direction, buf, len) /* */
#endif // X3270_TRACE

