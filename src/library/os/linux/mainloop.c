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
 #include <poll.h>
 #include <stdlib.h>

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

 struct _lib3270_task_context {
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

 typedef struct _task_t {
	LIB3270_LINKED_LIST_HEAD
	unsigned char	  enabled;
	 int(*call)(H3270 *, void *);
 } task_t;

 static void * timer_add(H3270 *session, unsigned long interval_ms, int (*proc)(H3270 *session, void *userdata), void *userdata) {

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

 static void timer_remove(H3270 *session, void *timer) {

	debug("%s: session=%p timer=%p", __FUNCTION__, session, timer);

	if(timer) {
		mutex_lock(session);
		if(!((timeout_t *)timer)->in_play)
			lib3270_linked_list_delete_node( (lib3270_linked_list *) session->timer.context,timer);
		mutex_unlock(session);
	}

 }

 static void * poll_add(H3270 *hSession, int fd, LIB3270_IO_FLAG flag, void(*proc)(H3270 *, int, LIB3270_IO_FLAG, void *), void *userdata ) {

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

 static void poll_remove(H3270 *hSession, input_t *input) {
	if(input) {
		input->enabled = 0;
		input->fd = -1;
		hSession->event.wakeup(hSession,hSession->event.context);
	}
 }

 static void read_efd(H3270 *hSession, int efd, LIB3270_IO_FLAG, void *) {
	uint64_t count = 0;
	if(read(efd, &count, sizeof(uint64_t)) != sizeof(uint64_t)) {
		lib3270_log_write(hSession,"mainloop","Error '%s' reading event fd",strerror(errno));
	} 
	debug("%s: Read value %u from efd",__FUNCTION__,(unsigned int) count);
 }

 static void setup_poll(struct pollfd *pfd, input_t *input) {
	pfd->fd = input->fd;
	pfd->revents = 0;
	pfd->events = 0;

	if(input->flag & LIB3270_IO_FLAG_READ) {
		pfd->events |= POLLIN;
	}

	if(input->flag & LIB3270_IO_FLAG_WRITE) {
		pfd->events |= POLLOUT;
	}

	if(input->flag & LIB3270_IO_FLAG_EXCEPTION) {
		pfd->events |= POLLHUP|POLLERR;
	}

}

 static	int	dispatcher(H3270 *hSession, LIB3270_EVENT_CONTEXT *context, int block) {

	size_t fdcount = hSession->poll.context->count+1;
	struct pollfd *fds = lib3270_malloc(sizeof(struct pollfd)*fdcount);
	input_t **inputs = lib3270_malloc(sizeof(input_t)*fdcount);
	int processed_any = 0;
	struct timeval now, twait;

	input_t evfd = {
		.fd = context->efd,
		.flag = LIB3270_IO_FLAG_READ,
		.call = read_efd
	};

	do {

		mutex_lock(hSession);

		unsigned long poll_timeout = 0;
		if (block && !hSession->task.context->first) {

			// Will block, compute pool timeout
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
			} else {
				twait.tv_sec = 1;
				twait.tv_usec = 0L;
			}

			poll_timeout = ( ((uint64_t)twait.tv_sec) * 1000 + (twait.tv_usec + 500) / 1000);

		}

		// Load FDs
		size_t sockets = 0;
		{
			size_t fdlen = hSession->poll.context->count+1;
			if(fdcount < fdlen) {
				// Realloc
				fdcount = fdlen;
				fds = lib3270_realloc(fds,sizeof(struct pollfd)*fdcount);
				inputs = lib3270_realloc(inputs,sizeof(input_t)*fdcount);
			}

			// Load events
			if(evfd.fd > 0) {
				inputs[sockets] = &evfd;
				evfd.enabled = 1;
				setup_poll(&fds[sockets],inputs[sockets]);
				sockets++;
			}

			input_t *ip = (input_t *) hSession->poll.context->first;
			while(ip) {

				if(ip->fd == -1) {

					// Remove

					ip = (input_t *) lib3270_linked_list_delete_node(
						(lib3270_linked_list *) hSession->poll.context,ip
					);
					hSession->poll.context->count--;

				} else if(ip->enabled) {

					// Add to list ...
					inputs[sockets] = ip;
					setup_poll(&fds[sockets],inputs[sockets]);
					sockets++;
					if(sockets > fdlen) {
						debug("%s: Overflow in the socket list",__FUNCTION__);
						abort();
					}

					// ... and get the next
					ip = (input_t *) ip->next;

				} else {

					ip = (input_t *) ip->next;

				}

			}

		}

		mutex_unlock(hSession);

		// Wait
		int nSocks = poll(fds, sockets, poll_timeout);

		debug("%s: nsocks=%d",__FUNCTION__,nSocks);

		// Process socks.
		if(nSocks == 0) {

			// Timeout on poll, run idle tasks
			if(hSession->task.context->first) {
				task_t *task = (task_t *) hSession->task.context->first;
				while(task) {

					if(!task->enabled) {
						// Disabled, remove
						debug("Task %p is disabled, removing",task);
						task = (task_t *) lib3270_linked_list_delete_node((lib3270_linked_list *) hSession->task.context,task);
						continue;

					} else if(task->call(hSession,task->userdata)) {
						// Failed, remove.
						debug("Task %p failed, remove",task);
						task = (task_t *) lib3270_linked_list_delete_node((lib3270_linked_list *) hSession->task.context,task);
						continue;

					} else {
						// Success, check next.
						debug("Task %p complete",task);
						task = (task_t *) task->next;
					}

				}		
			}

		} else if(nSocks > 0) {

			// Have sockets, process then
			size_t sock;
			for(sock = 0; sock < sockets && nSocks; sock++) {

				if(!fds[sock].revents) {
					continue;
				}

				processed_any = 1;
				block = 0;
				
				nSocks--;

				if(inputs[sock]->fd < 0 || !inputs[sock]->enabled) {
					continue;
				}

				LIB3270_IO_FLAG flag = (LIB3270_IO_FLAG) 0;

				if(fds[sock].revents & POLLIN) {
					flag |= LIB3270_IO_FLAG_READ;
				}
				if(fds[sock].revents & POLLOUT) {
					flag |= LIB3270_IO_FLAG_WRITE;
				}

				if(fds[sock].revents & (POLLHUP|POLLERR)) {
					flag |= LIB3270_IO_FLAG_EXCEPTION;
				}

				inputs[sock]->call(
					hSession,
					inputs[sock]->fd,
					flag,
					inputs[sock]->userdata
				);

			}

		} else if(nSocks < 0) {

			// Poll error.
			block = 0;
			processed_any = -1;
		}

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
					t = lib3270_linked_list_delete_node((lib3270_linked_list *) hSession->timer.context,t);
					mutex_unlock(hSession);

					processed_any = 1;

				} else {

					break;

				}
		
			}
		}

	} while(block);

	lib3270_free(fds);
	lib3270_free(inputs);

 	return processed_any;

 }

 static int wait(H3270 *hSession, int seconds) {
	time_t end = time(0) + seconds;
	while(time(0) < end) {
		event_dispatcher(hSession,1);
	}
	return 0;
 }

 static int run(H3270 *hSession, const char *name, int(*callback)(H3270 *, void *), void *parm) {
	return callback(hSession,parm);
 }

 static	void post(H3270 *hSession, void(*callback)(H3270 *,void *), void *parm, size_t) {
	callback(hSession,parm);
 }

 static void popup(H3270 *session, const LIB3270_POPUP *popup) {
	// No async popup on default mainloop, just forward to the sync version.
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

 static int	wakeup(H3270 *,LIB3270_EVENT_CONTEXT *context) {
	if(context->efd < 0) {
		debug("%s: Wakeup mainloop is not available",__FUNCTION__);
		return ENAVAIL;
	}
	context->increment++;
	if(write(context->efd, &context->increment, sizeof(uint64_t)) == sizeof(uint64_t)) {
		debug("%s: Wakeup mainloop",__FUNCTION__);
		return 0;
	}
	debug("%s: Error '%s' waking up main loop (efd=%d)",__FUNCTION__,strerror(errno),context->efd);
	return errno;
 }

 static void lock(H3270 *, LIB3270_EVENT_CONTEXT *context) {
	pthread_mutex_lock(&context->guard);
 }

 static void unlock(H3270 *, LIB3270_EVENT_CONTEXT *context) {
	pthread_mutex_unlock(&context->guard);
 }

 static void * task_add(H3270 *hSession, int (*call)(H3270 *session, void *userdata), void *userdata) {
	mutex_lock(hSession);
	task_t *task = (task_t *) lib3270_linked_list_append_node(
									(lib3270_linked_list *) hSession->task.context,
									sizeof(task_t), 
									userdata
								);

	task->call = call;
	task->enabled = 1;
	mutex_unlock(hSession);

	hSession->event.wakeup(hSession,hSession->event.context);
	debug("%s: Added task %p",__FUNCTION__,task);
	
	return task;
 }

 static void task_remove(H3270 *hSession, task_t *task) {
	if(task) {
		task->enabled = 0;
		hSession->event.wakeup(hSession,hSession->event.context);
	}
}

 static void task_finalize(H3270 *, LIB3270_TASK_CONTEXT * context) {
	struct lib3270_linked_list_node *node = context->first;
	while(node) {
		node = lib3270_linked_list_delete_node((lib3270_linked_list *) context,node);
	}
	lib3270_free(context);
 }

 /// @brief Set default mainloop implementation.
 LIB3270_INTERNAL void setup_default_mainloop(H3270 *hSession) {

	debug("%s: Internal mainloop implementation enabled",__FUNCTION__);

	hSession->event.context = lib3270_new(struct _lib3270_event_context);
	pthread_mutex_init(&hSession->event.context->guard,NULL);

	hSession->event.context->efd = eventfd(0, EFD_NONBLOCK);
	debug("-------- efd=%d context=%p",hSession->event.context->efd,hSession->event.context);
	hSession->event.context->increment = 0;
	hSession->event.dispatcher = dispatcher;
	hSession->event.lock = lock;
	hSession->event.unlock = unlock;
	hSession->event.wakeup = wakeup;
	hSession->event.finalize = finalize;

	hSession->timer.context = lib3270_new(struct _lib3270_timer_context);
 	hSession->timer.add = timer_add;
 	hSession->timer.remove = timer_remove;
	hSession->timer.finalize = timer_finalize;
	memset(hSession->timer.context,0,sizeof(struct _lib3270_timer_context));

	hSession->poll.context = lib3270_new(struct _lib3270_poll_context);
 	hSession->poll.add = poll_add;
 	hSession->poll.remove = (void *) poll_remove;
	hSession->poll.finalize = poll_finalize;
	memset(hSession->poll.context,0,sizeof(struct _lib3270_poll_context));

	hSession->task.context = lib3270_new(struct _lib3270_task_context);
 	hSession->task.add = task_add;
 	hSession->task.remove = (void *) task_remove;
	hSession->task.finalize = task_finalize;

 	hSession->mainloop.run = run;
	hSession->mainloop.post = post;
 	hSession->mainloop.wait = wait;
	hSession->mainloop.popup = popup;

 }

