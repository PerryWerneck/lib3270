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
 */

/// @brief Descriptors for session values that can be read or changed by name.
///
/// Four static tables hold the descriptors: yes/no values, signed integers,
/// unsigned integers, and strings. Each table ends with an entry whose
/// @c name is NULL. @c summary and @c description are the same sentences
/// published in the properties guide. @c label, @c summary, and
/// @c description are gettext keys.

#pragma once

#include <lib3270.h>

#ifdef __cplusplus
extern "C" {
#endif

/// @brief Fields shared by every property descriptor.
///
/// @c name is the lookup key. @c label and @c icon may be NULL.
/// @c summary and @c description are gettext keys. @c status, when not
/// NULL, returns translated text for the value currently stored on a session.
#define LIB3270_PROPERTY_HEAD	\
	const char * name; \
	const char * label; \
	const char * icon; \
	const char * summary; \
	const char * description; \
	const char * (*status)(const H3270 *);

	// TODO: Add method to convert to/from string on every property (for scripts).
	// char * (*get_string)(const H3270 *hSession);
	// int (*set_string)(H3270 *hSession, const char *value);

/// @brief The fields common to every property. Cast a typed descriptor to this to read them.
typedef struct _lib3270_property {
	LIB3270_PROPERTY_HEAD
} LIB3270_PROPERTY;

/// @brief A signed integer property, also used for the yes/no table.
///
/// @c min and @c max are not part of this descriptor. @c default_value is a
/// hint for a new session. A zero means the table left it unset, except
/// where the table stores a real default of zero. @c set is NULL when the
/// value can only be read.
typedef struct _lib3270_int_property {
	LIB3270_PROPERTY_HEAD

	int (*get)(const H3270 *hSession);								///< @brief Read the current value.
	int (*set)(H3270 *hSession, int value);							///< @brief Store a new value. NULL when the property is read-only.

	int default_value;												///< @brief Suggested initial value. Zero when the table does not set one.

} LIB3270_INT_PROPERTY;

/// @brief An unsigned integer property.
///
/// @c min, @c max, and @c default_value describe the value for a user
/// interface. @c lib3270_set_uint_property() does not reject a number
/// outside @c min and @c max. @c set is NULL when the value can only be read.
typedef struct _lib3270_uint_property {
	LIB3270_PROPERTY_HEAD

	unsigned int (*get)(const H3270 *hSession);						///< @brief Read the current value.
	int (*set)(H3270 *hSession, unsigned int value);				///< @brief Store a new value. NULL when the property is read-only.

	unsigned int min;												///< @brief Smallest value the interface should offer. Zero when unset.
	unsigned int max;												///< @brief Largest value the interface should offer. Zero when unset.
	unsigned int default_value;										///< @brief Suggested initial value. Zero when the table does not set one.

} LIB3270_UINT_PROPERTY;

/// @brief A string property.
///
/// @c get returns a pointer owned by the session or by the library.
/// Do not free it and do not change the characters. @c default_value is
/// that same kind of pointer, or NULL when the table has no default.
/// @c set is NULL when the value can only be read.
typedef struct _lib3270_string_property {
	LIB3270_PROPERTY_HEAD

	const char * (*get)(const H3270 *hSession);						///< @brief Read the current text. The pointer is not a copy.
	int (*set)(H3270 *hSession, const char * value);				///< @brief Store new text. NULL when the property is read-only.

	const char * default_value;										///< @brief Suggested initial text, or NULL.

} LIB3270_STRING_PROPERTY;

/// @brief Get the yes/no property table.
///
/// The values are 0 or 1, except @c can_paste_next, which is how many
/// characters are still waiting to be pasted. The names and the sentences
/// in @c summary and @c description are the yes/no section of the
/// properties guide.
///
/// The pointer addresses a static array. Do not free it. Walk until
/// @c name is NULL.
///
/// @return The first yes/no descriptor. Never NULL.
LIB3270_EXPORT const LIB3270_INT_PROPERTY * lib3270_get_boolean_properties_list(void);

/// @brief Get the signed integer property table.
///
/// Holds @c cstate, @c cursor_address, @c program_message, and @c ssl_state.
/// @c cstate, @c program_message, and @c ssl_state set @c status to a
/// function that turns the number into a short sentence. Only
/// @c cursor_address can be changed, and only while the session is connected.
///
/// The pointer addresses a static array. Do not free it. Walk until
/// @c name is NULL.
///
/// @return The first signed integer descriptor. Never NULL.
LIB3270_EXPORT const LIB3270_INT_PROPERTY * lib3270_get_int_properties_list(void);

/// @brief Get the unsigned integer property table.
///
/// Holds the screen size, the host-type number, the reconnect and unlock
/// timers, the keyboard lock word, and the idle timeout. @c width, @c height,
/// @c max_width, @c max_height, @c length, and @c kybdlock can only be read.
///
/// The pointer addresses a static array. Do not free it. Walk until
/// @c name is NULL.
///
/// @return The first unsigned integer descriptor. Never NULL.
LIB3270_EXPORT const LIB3270_UINT_PROPERTY * lib3270_get_unsigned_properties_list(void);

/// @brief Get the string property table.
///
/// Holds the host address, character sets, model and terminal names,
/// security sentences, oversize, and the trace and log file names.
/// Several entries can only be read. The pointer from @c get is not a copy.
///
/// The pointer addresses a static array. Do not free it. Walk until
/// @c name is NULL.
///
/// @return The first string descriptor. Never NULL.
LIB3270_EXPORT const LIB3270_STRING_PROPERTY * lib3270_get_string_properties_list(void);

/// @brief Find a string or unsigned property by name.
///
/// The string table is searched first, then the unsigned table. Letters
/// and digits are compared without regard to case, and other characters
/// are skipped. The comparison stops when either string runs out of
/// characters, so a shorter name selects the first longer one that starts
/// the same way. @c "host" selects @c host_type_name. @c "term" selects
/// @c termtype.
///
/// Yes/no properties and signed integer properties are not in this search.
/// @c "ready" and @c "cstate" return NULL.
///
/// @param name	Property name. NULL is not a valid name.
///
/// @return The matching descriptor, or NULL when nothing matches.
/// On failure @c errno is set to @c ENOENT. A match leaves @c errno unchanged.
///
/// @see lib3270_unsigned_property_get_by_name
/// @see lib3270_get_int_property
LIB3270_EXPORT const LIB3270_PROPERTY * lib3270_property_get_by_name(const char *name);

/// @brief Read a yes/no or signed integer property by name.
///
/// The yes/no table is searched first, then the signed integer table.
/// The comparison ignores case and requires the whole name to match.
/// Unsigned properties are not in this search: @c "width" returns -1 and
/// sets @c errno to @c ENOENT.
///
/// A non-zero @a seconds calls @c lib3270_wait_for_ready() before the
/// lookup. The wait's result is ignored, and the read still runs when the
/// wait times out or the session is offline.
///
/// The number returned by the property's own getter is passed through.
/// @c cursor_address can be negative when the session is offline.
/// @c can_paste_next can be greater than 1. A negative result from this
/// function is therefore not always "name not found". Check @c errno after
/// a negative return.
///
/// @param hSession	Session handle.
/// @param name		Property name, compared without regard to case.
/// @param seconds	Seconds to wait for a clear status line. Zero skips the wait.
///
/// @return The property value. -1, with @c errno set, when the name is
/// missing or the descriptor has no getter.
///
/// @retval -1	@c ENOENT when the name is in neither table. @c EPERM when the descriptor has no getter.
///
/// @see lib3270_get_boolean_properties_list
/// @see lib3270_get_int_properties_list
LIB3270_EXPORT int lib3270_get_int_property(H3270 * hSession, const char *name, int seconds);

/// @brief Change a signed integer or yes/no property by name.
///
/// The signed integer table is searched first, then the yes/no table.
/// The comparison ignores case. Unsigned names are not accepted.
///
/// A non-zero @a seconds waits for a clear status line first. The wait's
/// result is ignored.
///
/// The return is whatever the property's setter returns. It is not always
/// 0 on success. @c cursor_address returns the previous cursor address, a
/// positive @c EINVAL or @c ENOTCONN when the session cannot move the
/// cursor, or @c -EOVERFLOW when @a value is greater than the number of
/// screen positions. Yes/no setters that refuse a connected session return
/// @c EISCONN. @c oerrlock and @c numericlock accept a change while connected
/// and return 0.
///
/// @param hSession	Session handle.
/// @param name		Property name, compared without regard to case.
/// @param value	New value passed to the setter.
/// @param seconds	Seconds to wait for a clear status line. Zero skips the wait.
///
/// @return The setter's return value, @c EPERM when the property can only
/// be read, or @c ENOENT when the name is in neither table. @c errno is
/// set to @c EPERM or @c ENOENT in those two cases.
///
/// @retval EPERM	The name matched a property that has no setter.
/// @retval ENOENT	The name is not a signed integer or yes/no property.
LIB3270_EXPORT int lib3270_set_int_property(H3270 * hSession, const char *name, int value, int seconds);

/// @brief Change an unsigned integer property by name.
///
/// The unsigned table is compared without regard to case. The whole name
/// must match. @c min and @c max on the descriptor are not enforced.
///
/// A non-zero @a seconds waits for a clear status line first. The wait's
/// result is ignored.
///
/// The setter's return is passed through. @c color_type returns @c EINVAL
/// unless @a value is 0, 16, 8, or 2, and @c EISCONN while the session is
/// connected. @c host_type, @c model_number, and @c auto_disconnect also
/// return @c EISCONN while connected. @c model_number returns @c EISCONN
/// while the socket is still opening as well, because that setter accepts
/// only @c LIB3270_NOT_CONNECTED. @c auto_reconnect and @c unlock_delay
/// return 0. @c unlock_delay narrows the delay to 16 bits before storing
/// it, so a value above 65535 is truncated. An unknown model number is stored as
/// model 4 after an error dialog, and the call still returns 0.
///
/// @param hSession	Session handle.
/// @param name		Property name, compared without regard to case.
/// @param value	New value passed to the setter.
/// @param seconds	Seconds to wait for a clear status line. Zero skips the wait.
///
/// @return The setter's return value, @c EPERM when the property can only
/// be read, or @c ENOENT when the name is not in the unsigned table.
///
/// @retval EPERM	The name matched a property that has no setter.
/// @retval ENOENT	No unsigned property has this name.
LIB3270_EXPORT int lib3270_set_uint_property(H3270 *hSession, const char *name, unsigned int value, int seconds);

/// @brief Change a yes/no property by name.
///
/// The yes/no table is compared without regard to case. A non-zero
/// @a value is stored as yes by the setters that treat the value as a
/// flag. @c can_paste_next is in this table and cannot be set.
///
/// A non-zero @a seconds waits for a clear status line first. The wait's
/// result is ignored.
///
/// @c tso, @c as400, and @c crl_download return @c EISCONN when the
/// connection state is @c LIB3270_CONNECTED_INITIAL or later. They still
/// accept a change while the socket is opening. @c oerrlock and
/// @c numericlock return 0 while connected or disconnected. Any other
/// name in the table is read-only.
///
/// @param hSession	Session handle.
/// @param name		Property name, compared without regard to case.
/// @param value	New value. Zero stores no. Any other value stores yes for the flag setters.
/// @param seconds	Seconds to wait for a clear status line. Zero skips the wait.
///
/// @return 0 when the value was stored, the setter's error code, @c EPERM
/// when the property can only be read, or @c ENOENT when the name is not
/// in the yes/no table.
///
/// @retval EPERM	The name matched a property that has no setter.
/// @retval ENOENT	No yes/no property has this name.
/// @retval EISCONN	@c tso, @c as400, or @c crl_download was changed while connected.
/// @retval EINVAL	@a hSession is NULL for a setter that checks the session.
LIB3270_EXPORT int lib3270_set_boolean_property(H3270 * hSession, const char *name, int value, int seconds);

/// @brief Change a property from text.
///
/// The string table is searched first. The signed integer table is next,
/// and @a value is parsed with @c atoi(). The unsigned table follows, and
/// @a value is parsed with @c strtoul() using base 0, so a @c 0x prefix is
/// hexadecimal. A fourth pass searches the signed integer table again.
/// Yes/no names are not accepted.
///
/// Names are compared without regard to case. A non-zero @a seconds waits
/// for a clear status line first, and the wait's result is ignored.
///
/// The setter's return is passed through. See the typed setter for that
/// table. Read-only names return @c EPERM.
///
/// @param hSession	Session handle.
/// @param name		Property name, compared without regard to case.
/// @param value	New text. Numeric properties parse this string. NULL is passed to a string setter as NULL.
/// @param seconds	Seconds to wait for a clear status line. Zero skips the wait.
///
/// @return The setter's return value, @c EPERM when the property can only
/// be read, or @c ENOENT when the name is not in the string, signed, or
/// unsigned tables.
///
/// @retval EPERM	The name matched a property that has no setter.
/// @retval ENOENT	No string, signed, or unsigned property has this name.
LIB3270_EXPORT int lib3270_set_string_property(H3270 * hSession, const char *name, const char * value, int seconds);

/// @brief Read the saved oversize text.
///
/// The text is the @c COLSxROWS string last stored for this session, such
/// as @c 132x43. It is NULL when no oversize is saved. The pointer belongs
/// to the session. Do not free it and do not change it.
///
/// Text that is not @c COLSxROWS clears this pointer. A size the screen
/// rejects is still stored here, while the screen keeps its previous size.
///
/// @param hSession	Session handle.
///
/// @return The saved text, or NULL when none is stored.
///
/// @see lib3270_set_oversize
LIB3270_EXPORT const char * lib3270_get_oversize(const H3270 *hSession);

/// @brief Set a screen size larger than the current model.
///
/// @a value is @c COLSxROWS, for example @c 132x43. The width and height
/// must both be greater than zero, at least as large as the current model,
/// and their product must be below 16384. NULL clears the saved oversize
/// and restores the model size.
///
/// The session must be in @c LIB3270_NOT_CONNECTED. Opening the socket is
/// already too late. The model must be an extended model (the name ends
/// in @c -E). A size the screen will not accept shows an error dialog.
/// The call still returns 0 after storing that text, and the previous
/// screen size stays in place. Text that is not @c COLSxROWS returns
/// @c EINVAL. If an oversize was already saved, that invalid call also
/// drops the saved string and leaves the screen size unchanged.
///
/// The same text as the one already saved, ignoring case, returns 0 and
/// does not rebuild the screen.
///
/// @param hSession	Session handle.
/// @param value	@c COLSxROWS, or NULL to restore the model size.
///
/// @return 0 when the size was applied, restored, or stored after a dialog.
///
/// @retval EISCONN	The session is not in @c LIB3270_NOT_CONNECTED.
/// @retval ENOTSUP	The model is not extended.
/// @retval EINVAL	@a value is not empty and is not @c COLSxROWS.
LIB3270_EXPORT int lib3270_set_oversize(H3270 *hSession, const char *value);

/// @brief Get the property's translated label.
///
/// The label is a gettext string. An underscore in it is a mnemonic.
/// A missing property or a missing label returns an empty string, not NULL.
/// The pointer belongs to the message catalog. Do not free it.
///
/// @param property	Property descriptor, or NULL.
///
/// @return The translated label, or @c "" when there is none.
LIB3270_EXPORT const char * lib3270_property_get_label(const LIB3270_PROPERTY * property);

/// @brief Get the property's lookup name.
///
/// The name is the key used by the get and set calls. It is not translated.
/// A missing property or a missing name returns an empty string, not NULL.
///
/// @param property	Property descriptor, or NULL.
///
/// @return The name, or @c "" when there is none. Do not free it.
LIB3270_EXPORT const char * lib3270_property_get_name(const LIB3270_PROPERTY * property);

/// @brief Get the longer explanation, or the short one when that is all there is.
///
/// Uses the translated @c description when it is not empty. Otherwise uses
/// the translated @c summary. A missing property, or a property with neither
/// text, returns an empty string.
///
/// @param property	Property descriptor, or NULL.
///
/// @return Translated tooltip text, or @c "". Do not free it.
LIB3270_EXPORT const char * lib3270_property_get_tooltip(const LIB3270_PROPERTY * property);

/// @brief Get the property's translated longer explanation.
///
/// A missing property or a missing description returns an empty string.
///
/// @param property	Property descriptor, or NULL.
///
/// @return The translated description, or @c "". Do not free it.
LIB3270_EXPORT const char * lib3270_property_get_description(const LIB3270_PROPERTY * property);

/// @brief Get the property's translated one-line summary.
///
/// A missing property or a missing summary returns an empty string.
///
/// @param property	Property descriptor, or NULL.
///
/// @return The translated summary, or @c "". Do not free it.
LIB3270_EXPORT const char * lib3270_property_get_summary(const LIB3270_PROPERTY * property);

/// @brief Find an unsigned property by its exact name.
///
/// The comparison ignores case and requires the whole name to match.
/// @c "host" does not select @c host_type. This is a narrower search than
/// @c lib3270_property_get_by_name().
///
/// @param name	Property name. NULL is not a valid name.
///
/// @return The matching descriptor, or NULL when the unsigned table has
/// no such name. On failure @c errno is set to @c ENOENT.
LIB3270_EXPORT const LIB3270_UINT_PROPERTY * lib3270_unsigned_property_get_by_name(const char *name);

/// @brief Build a one-line description of this library build.
///
/// The text names the package, the version, the release, and the build
/// timestamp. A build with OpenSSL also appends the OpenSSL version text.
///
/// @return A newly allocated string. Release it with @c lib3270_free().
LIB3270_EXPORT char * lib3270_get_version_info(void);

/// @brief Get the product name compiled into the library.
///
/// The string is the @c PRODUCT_NAME the library was built with. It does
/// not depend on a session.
///
/// @return The product name. Do not free it and do not change it.
LIB3270_EXPORT const char * lib3270_get_product_name(void);

/// @brief Copy the host name out of the saved connection URL.
///
/// Parses @c hSession's saved URL and copies the host portion. The built-in
/// default address is not used. An empty saved URL returns NULL and sets
/// @c errno to @c ENODATA. A URL that does not parse, or a URL with no host,
/// returns NULL and sets @c errno to @c EINVAL.
///
/// @param hSession	Session handle.
///
/// @return A newly allocated host name. Release it with @c lib3270_free().
/// NULL when the saved URL has no host.
///
/// @see lib3270_host_get_url
LIB3270_EXPORT char * lib3270_get_server_name(const H3270 *hSession);

/// @brief Get the service or port name used to connect.
///
/// Declared for callers that want the port from the session URL. The
/// library does not define this function, so a program that calls it
/// fails at link time.
///
/// @param h	Session handle.
///
/// @return Not available. There is no definition to return the service name.
LIB3270_EXPORT const char * lib3270_service_get_name(const H3270 *h);

/// @brief Read the session's task counter.
///
/// Returns the @c tasks field. The library sets that field to zero when
/// the session is created and does not change it afterward, so the result
/// is 0. Background work is tracked through the session task callbacks,
/// not through this counter.
///
/// @param h	Session handle.
///
/// @return The stored counter, which stays 0.
LIB3270_EXPORT unsigned int lib3270_get_task_count(const H3270 *h);

/// @brief Set how long to wait before connecting again after a failure.
///
/// @a timer is in thousandths of a second. 5000 waits five seconds. 0
/// does not try again on its own. A new session stores 0. The descriptor's
/// @c default_value is 5000, which is the delay an interface may offer.
/// The value can be changed while connected.
///
/// @param hSession	Session handle.
/// @param timer	Delay in milliseconds. Zero disables the retry.
///
/// @return 0.
///
/// @see lib3270_get_auto_reconnect
LIB3270_EXPORT int lib3270_set_auto_reconnect(H3270 *hSession, unsigned int timer);

/// @brief Read the delay before an automatic reconnect.
///
/// The value is in thousandths of a second. 0 means a failed connection
/// is not retried by the library.
///
/// @param hSession	Session handle.
///
/// @return The stored delay. Zero disables the retry.
///
/// @see lib3270_set_auto_reconnect
LIB3270_EXPORT unsigned int lib3270_get_auto_reconnect(const H3270 *hSession);

/// @brief Get a short sentence for the connection state.
///
/// The function holds a sentence for each @c LIB3270_CSTATE, from
/// "Disconnected" through "Connected in TN3270E mode, 3270 mode".
/// The test that picks a sentence uses the size of the state variable
/// instead of the size of that list, so only state 0 passes. A
/// disconnected session returns the translated word Disconnected.
/// Every other state returns Unknown.
///
/// The pointer belongs to the message catalog. Do not free it.
///
/// @param hSession	Session handle.
///
/// @return The translated word Disconnected, or Unknown for every other state.
///
/// @see lib3270_get_connection_state
LIB3270_EXPORT const char * lib3270_get_connection_state_as_string(const H3270 *hSession);

/// @brief Get a short sentence for the security state.
///
/// The sentence follows @c LIB3270_SSL_STATE:
/// no secure connection, secure with a CA check, secure without a trusted
/// CA (self-signed or an expired revocation list), still negotiating,
/// downloading the revocation list, or undefined. A value past that list
/// returns Unknown.
///
/// The pointer belongs to the message catalog. Do not free it.
///
/// @param hSession	Session handle.
///
/// @return The translated sentence for @c hSession->ssl.state, or Unknown.
///
/// @see LIB3270_SSL_STATE
LIB3270_EXPORT const char * lib3270_get_ssl_state_as_string(const H3270 * hSession);

/// @brief Get the terminal type string sent to the host.
///
/// @c lib3270_get_termname() is used when that pointer is not NULL. The
/// library never stores a terminal name, so a normal session does not take
/// that path. An oversized screen uses @c IBM-DYNAMIC. Otherwise the string
/// is the full model name, such as @c IBM-3279-2-E. The pointer is owned by
/// the session or is a literal. Do not free it.
///
/// @param hSession	Session handle.
///
/// @return The terminal type. May be NULL before the model has been set.
///
/// @see lib3270_get_termname
LIB3270_EXPORT const char * lib3270_get_termtype(const H3270 *hSession);

/// @brief Get the terminal name saved for this session.
///
/// The screen update uses this pointer when it is not NULL. The library
/// leaves it NULL, and the property table has no setter, so
/// @c lib3270_get_termtype() uses the model name or @c IBM-DYNAMIC.
///
/// @param hSession	Session handle.
///
/// @return The saved name, or NULL when the model supplies the type.
/// Do not free it.
///
/// @see lib3270_get_termtype
LIB3270_EXPORT const char * lib3270_get_termname(const H3270 *hSession);

#ifdef __cplusplus
}
#endif
