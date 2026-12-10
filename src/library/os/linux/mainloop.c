/* SPDX-License-Identifier: LGPL-3.0-or-later */

/*
 * Copyright (C) 2025 Banco do Brasil S.A.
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
 * @file mainloop.c
 * @brief Implements the default main loop handler for the application.
 *
 * This file contains the default implementation of the main loop handler, which is responsible
 * for managing the primary event loop of the application. It can utilize GLib or other
 * OS-specific internal mechanisms to handle events and dispatch them appropriately.
 *
 * @note This implementation is specific to the Linux operating system.
 */

 #define _GNU_SOURCE
 #include <config.h>
 #include <lib3270/defs.h>
 #include <lib3270.h>
 #include <lib3270/memory.h>
 #include <lib3270/toggle.h>
 #include <private/mainloop.h>
 #include <private/session.h>
 #include <private/linkedlist.h>
 #include <private/intl.h>
 #include <pthread.h>
 #include <string.h>
 #include <dlfcn.h>
 #include <sys/eventfd.h>
 #include <private/log.h>

 #ifdef HAVE_UNISTD_H
	#include <unistd.h>
 #endif // HAVE_UNISTD_H

 #define MILLION 1000000L

 //
 // Default mainloop implementation.
 //

 struct _lib3270_poll_context {
	LIB3270_LINKED_LIST
	size_t count;
	unsigned int changed;
 };

 struct _lib3270_timer_context {
	LIB3270_LINKED_LIST
 };

 struct _lib3270_event_context {
	int efd;
	uint64_t increment;
 	pthread_mutex_t guard;
 };

 typedef struct timeout {
	LIB3270_LINKED_LIST_HEAD
	unsigned char in_play;
	struct timeval tv;
	int (*call)(H3270 *, void *);
 } timeout_t;

 typedef struct _input_t {
	LIB3270_LINKED_LIST_HEAD
	unsigned char	  enabled;
	int 			  fd;
	LIB3270_IO_FLAG	  flag;
	void (*call)(H3270 *, int, LIB3270_IO_FLAG, void *);
 } input_t;

 static void * default_timer_add(H3270 *session, unsigned long interval_ms, int (*proc)(H3270 *session, void *userdata), void *userdata) {

	timeout_t *t_new = lib3270_new(timeout_t);
	timeout_t *t = NULL;
	timeout_t *prev = NULL;

	t_new->call = proc;
	t_new->userdata = userdata;
	t_new->in_play = 0;

	debug("%s: timer=%p session=%p interval=%lu", __FUNCTION__, t_new, session, interval_ms);

	mutex_lock(session);

	gettimeofday(&t_new->tv, NULL);
	t_new->tv.tv_sec += interval_ms / 1000L;
	t_new->tv.tv_usec += (interval_ms % 1000L) * 1000L;

	if (t_new->tv.tv_usec > MILLION) {
		t_new->tv.tv_sec += t_new->tv.tv_usec / MILLION;
		t_new->tv.tv_usec %= MILLION;
	}

	// Find where to insert this item.
	for (t = (timeout_t *) session->timer.context->first; t != NULL; t = (timeout_t *) t->next) {
		if (t->tv.tv_sec > t_new->tv.tv_sec || (t->tv.tv_sec == t_new->tv.tv_sec && t->tv.tv_usec > t_new->tv.tv_usec))
			break;
		prev = t;
	}

	// Insert it.
	if (prev == NULL) {
		// t_new is Front.
		t_new->next = session->timer.context->first;
		session->timer.context->first = (struct lib3270_linked_list_node *) t_new;
	} else if (t == NULL) {
		// t_new is Rear.
		t_new->next = NULL;
		prev->next = (struct lib3270_linked_list_node *) t_new;
		session->timer.context->last = (struct lib3270_linked_list_node *) t_new;
	} else {
		// t_new is Middle.
		t_new->next = (struct lib3270_linked_list_node *) t;
		prev->next = (struct lib3270_linked_list_node *) t_new;
	}

	mutex_unlock(session);

	return t_new;

 }

 static void default_timer_remove(H3270 *session, void *timer) {

	debug("%s: session=%p timer=%p", __FUNCTION__, session, timer);

	if(timer) {
		mutex_lock(session);
		if(!((timeout_t *)timer)->in_play)
			lib3270_linked_list_delete_node( (lib3270_linked_list *) session->timer.context,timer);
		mutex_unlock(session);
	}

 }

 static void * default_poll_add(H3270 *hSession, int fd, LIB3270_IO_FLAG flag, void(*proc)(H3270 *, int, LIB3270_IO_FLAG, void *), void *userdata ) {

	mutex_lock(hSession);

	input_t *ip = (input_t *) lib3270_linked_list_append_node(
									(lib3270_linked_list *) hSession->poll.context,
									sizeof(input_t), 
									userdata
								);

	ip->enabled					= 1;
	ip->fd						= fd;
	ip->flag					= flag;
	ip->call					= proc;
	hSession->poll.context->changed = 1;
	hSession->poll.context->count++;

	mutex_unlock(hSession);

	hSession->event.wakeup(hSession,hSession->event.context);
	debug("%s: Added pool %p with fd %d",__FUNCTION__,ip,fd);

	return ip;

 }

 static void default_poll_remove(H3270 *hSession, void *id) {

	debug("%s: Removing pool %p",__FUNCTION__,id);

	if(id) {
		mutex_lock(hSession);
		lib3270_linked_list_delete_node( (lib3270_linked_list *) hSession->poll.context,id);
		hSession->poll.context->changed = 1;
		hSession->poll.context->count--;
		mutex_unlock(hSession);
		hSession->event.wakeup(hSession,hSession->event.context);
	}

 }

 static	int	dispatcher(H3270 *hSession, LIB3270_EVENT_CONTEXT *context, int block) {

	int ns;
	struct timeval now, twait, *tp;
	int events;

	fd_set rfds, wfds, xfds;

	input_t *ip;
	int processed_any = 0;

 retry:

	hSession->poll.context->changed = 0;

	// If we've processed any input, then don't block again.
	if(processed_any)
		block = 0;

	events = 0;

	FD_ZERO(&rfds);
	FD_ZERO(&wfds);
	FD_ZERO(&xfds);

	if(context->efd > 0) {
		FD_SET(context->efd, &rfds);
	}

	mutex_lock(hSession);
	for (ip = (input_t *) hSession->poll.context->first; ip != (input_t *)NULL; ip = (input_t *) ip->next) {
		if(!ip->enabled) {
			debug("Socket %d is disabled",ip->fd);
			continue;
		}

		if(ip->flag & LIB3270_IO_FLAG_READ) {
			FD_SET(ip->fd, &rfds);
			events++;
		}

		if(ip->flag & LIB3270_IO_FLAG_WRITE) {
			FD_SET(ip->fd, &wfds);
			events++;
		}

		if(ip->flag & LIB3270_IO_FLAG_EXCEPTION) {
			FD_SET(ip->fd, &xfds);
			events++;
		}
	}
	mutex_unlock(hSession);

	if (block) {
		if (hSession->timer.context->first) {
			(void) gettimeofday(&now, (void *)NULL);
			twait.tv_sec = ((timeout_t *) hSession->timer.context->first)->tv.tv_sec - now.tv_sec;
			twait.tv_usec = ((timeout_t *) hSession->timer.context->first)->tv.tv_usec - now.tv_usec;
			if (twait.tv_usec < 0L) {
				twait.tv_sec--;
				twait.tv_usec += MILLION;
			}
			if (twait.tv_sec < 0L)
				twait.tv_sec = twait.tv_usec = 0L;
			tp = &twait;
		} else {
			twait.tv_sec = 1;
			twait.tv_usec = 0L;
			tp = &twait;
		}
	} else {
		twait.tv_sec  = 0;
		twait.tv_usec = 10L;
		tp = &twait;

		if(!events)
			return processed_any;
	}

	debug("%s: ---------------------------------------- Will wait",__FUNCTION__);
	ns = select(FD_SETSIZE, &rfds, &wfds, &xfds, tp);
	debug("%s: select exits with %d",__FUNCTION__,ns);

	if (ns < 0 && errno != EINTR) {
		lib3270_popup_dialog(	hSession,
		                        LIB3270_NOTIFY_ERROR,
		                        _( "Network error" ),
		                        _( "Select() failed when processing for events." ),
		                        "%s",
		                        strerror(errno));
	} else {

		if(context->efd > 0 && FD_ISSET(context->efd, &rfds)) {
			debug("%s: Wake-up received",__FUNCTION__);
			uint64_t count;
			read(context->efd, &count, sizeof(uint64_t));
		}

		for (ip = (input_t *) hSession->poll.context->first; ip != (input_t *) NULL; ip = (input_t *) ip->next) {
			if((ip->flag & LIB3270_IO_FLAG_READ) && FD_ISSET(ip->fd, &rfds)) {
				(*ip->call)(hSession,ip->fd,LIB3270_IO_FLAG_READ,ip->userdata);
				processed_any = 1;
				if (hSession->poll.context->changed)
					goto retry;
			}

			if((ip->flag & LIB3270_IO_FLAG_WRITE) && FD_ISSET(ip->fd, &wfds)) {
				(*ip->call)(hSession,ip->fd,LIB3270_IO_FLAG_WRITE,ip->userdata);
				processed_any = 1;
				if (hSession->poll.context->changed)
					goto retry;
			}

			if((ip->flag & LIB3270_IO_FLAG_EXCEPTION) && FD_ISSET(ip->fd, &xfds)) {
				(*ip->call)(hSession,ip->fd,LIB3270_IO_FLAG_EXCEPTION,ip->userdata);
				processed_any = 1;
				if (hSession->poll.context->changed)
					goto retry;
			}
		}

	}

	// See what's expired.
	if (hSession->timer.context->first) {
		struct timeout *t;
		(void) gettimeofday(&now, (void *)NULL);

		mutex_lock(hSession);
		t = (struct timeout *) hSession->timer.context->first;
		mutex_unlock(hSession);

		while(t) {

			if (t->tv.tv_sec < now.tv_sec ||(t->tv.tv_sec == now.tv_sec && t->tv.tv_usec < now.tv_usec)) {

				t->in_play = 1;
				debug("do_timer: timer=%p session=%p", t, hSession);
				t->in_play = 1;
				(*t->call)(hSession,t->userdata);
				t->in_play = 0;

				mutex_lock(hSession);
				lib3270_linked_list_delete_node((lib3270_linked_list *) hSession->timer.context,t);
				mutex_unlock(hSession);

				processed_any = 1;

			} else {

				break;

			}

			mutex_lock(hSession);
			t = (struct timeout *) hSession->timer.context->first;
			mutex_unlock(hSession);
	
		}

	}

	if (hSession->poll.context->changed)
		goto retry;

	return processed_any;

 }

 static int default_wait(H3270 *hSession, int seconds) {
	time_t end = time(0) + seconds;
	while(time(0) < end) {
		event_dispatcher(hSession,1);
	}
	return 0;
 }

 static int default_run(H3270 *hSession, const char *name, int(*callback)(H3270 *, void *), void *parm) {
	return callback(hSession,parm);
 }

 static	void default_post(H3270 *hSession, void(*callback)(H3270 *,void *), void *parm, size_t) {
	callback(hSession,parm);
 }

 static void default_popup(H3270 *session, const LIB3270_POPUP *popup) {
	session->cbk.popup(session,popup,0);
 }

 static void timer_finalize(H3270 *session, LIB3270_TIMER_CONTEXT * context) {
	lib3270_linked_list_free((lib3270_linked_list *) context);
	lib3270_free(context);
 }

 static	void poll_finalize(H3270 *session, LIB3270_POLL_CONTEXT * context) {
	lib3270_linked_list_free((lib3270_linked_list *) context);
	lib3270_free(context);
 }

 LIB3270_EXPORT int lib3270_mainloop_run(H3270 *hSession, int block) {
	return hSession->event.dispatcher(hSession,hSession->event.context,block);
 }

 static void finalize(H3270 *session, LIB3270_EVENT_CONTEXT * context) {
	if(context->efd > 0) {
		close(context->efd);
		context->efd = -1;
	}
	pthread_mutex_destroy(&context->guard);
	lib3270_free(context);
 }

 static int	wakeup(H3270 *session,LIB3270_EVENT_CONTEXT *context) {
	if(context->efd < 0) {
		debug("%s: Wakeup mainloop is not available",__FUNCTION__);
		return ENAVAIL;
	}
	if(write(context->efd, &context->increment, sizeof(uint64_t)) == sizeof(uint64_t)) {
		debug("%s: Wakeup mainloop",__FUNCTION__);
		return 0;
	}
	debug("%s: Error '%s' waking up main loop",__FUNCTION__,strerror(errno));
	return errno;
 }

 static void lock(H3270 *, LIB3270_EVENT_CONTEXT *context) {
	pthread_mutex_lock(&context->guard);
 }

 static void unlock(H3270 *, LIB3270_EVENT_CONTEXT *context) {
	pthread_mutex_unlock(&context->guard);
 }

 /// @brief Set default mainloop implementation.
 LIB3270_INTERNAL void setup_default_mainloop(H3270 *hSession) {

	debug("%s: Internal mainloop implementation enabled",__FUNCTION__);

	hSession->event.context = lib3270_malloc(sizeof(struct _lib3270_event_context));
	pthread_mutex_init(&hSession->event.context->guard,NULL);
	hSession->event.context->efd = eventfd(0, EFD_NONBLOCK);
	hSession->event.context->increment = 0;
	hSession->event.dispatcher = dispatcher;
	hSession->event.lock = lock;
	hSession->event.unlock = unlock;
	hSession->event.wakeup = wakeup;
	hSession->event.finalize = finalize;

 	hSession->timer.add = default_timer_add;
 	hSession->timer.remove = default_timer_remove;
	hSession->timer.context = lib3270_malloc(sizeof(struct _lib3270_timer_context));
	hSession->timer.finalize = timer_finalize;
	memset(hSession->timer.context,0,sizeof(struct _lib3270_timer_context));

 	hSession->poll.add = default_poll_add;
 	hSession->poll.remove = default_poll_remove;
	hSession->poll.context = lib3270_malloc(sizeof(struct _lib3270_poll_context));
	hSession->poll.finalize = poll_finalize;
	memset(hSession->poll.context,0,sizeof(struct _lib3270_poll_context));

 	hSession->run = default_run;
	hSession->post = default_post;

 	hSession->wait = default_wait;
	hSession->popup = default_popup;

 }

