/*
 * Copyright (c) 2026 Souldbminer
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <errno.h>
#include <string.h>

#include "inet.h"

#include <lwip/pbuf.h>
#include <lwip/tcp.h>

#undef htons
#undef ntohs
#include "ftpsrv_socket.h"

#define SLOTS 24
#define QUEUE 6

typedef struct
{
	bool used, listening, connecting, connected, eof, dead;
	struct tcp_pcb *pcb;
	struct pbuf *rx;
	int queue[QUEUE]; // Accepted by lwIP, not yet by the server.
	int queued;
} slot_t;

static slot_t _slots[SLOTS];

static slot_t *_get(struct FtpSocket *sock)
{
	if (sock->id < 1 || sock->id > SLOTS || !_slots[sock->id - 1].used)
		return NULL;
	return &_slots[sock->id - 1];
}

static int _fail(int code)
{
	errno = code;
	return -1;
}

static err_t _on_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err)
{
	slot_t *s = arg;

	if (!p)
		s->eof = true;
	else if (s->rx)
		pbuf_cat(s->rx, p);
	else
		s->rx = p;

	return ERR_OK;
}

static void _on_error(void *arg, err_t err)
{
	slot_t *s = arg;
	s->pcb  = NULL; // lwIP has freed it.
	s->dead = true;
}

static err_t _on_connected(void *arg, struct tcp_pcb *pcb, err_t err)
{
	((slot_t *)arg)->connected = true;
	return ERR_OK;
}

static int _alloc(struct tcp_pcb *pcb)
{
	for (int i = 0; i < SLOTS; i++)
	{
		slot_t *s = &_slots[i];
		if (s->used)
			continue;

		memset(s, 0, sizeof(*s));
		s->used = true;
		s->pcb  = pcb;
		tcp_arg(pcb, s);
		return i + 1;
	}

	return 0;
}

static void _attach(slot_t *s)
{
	tcp_recv(s->pcb, _on_recv);
	tcp_err(s->pcb, _on_error);
}

static void _free(slot_t *s)
{
	if (s->pcb)
	{
		tcp_arg(s->pcb, NULL);
		if (s->listening)
			tcp_accept(s->pcb, NULL);
		else
		{
			tcp_recv(s->pcb, NULL);
			tcp_err(s->pcb, NULL);
		}
		if (tcp_close(s->pcb) != ERR_OK)
			tcp_abort(s->pcb);
	}
	if (s->rx)
		pbuf_free(s->rx);
	for (int i = 0; i < s->queued; i++)
		_free(&_slots[s->queue[i] - 1]);
	memset(s, 0, sizeof(*s));
}

static err_t _on_accept(void *arg, struct tcp_pcb *pcb, err_t err)
{
	slot_t *listener = arg;

	if (err != ERR_OK || !pcb)
		return ERR_VAL;

	int id = listener && listener->queued < QUEUE ? _alloc(pcb) : 0;
	if (!id)
	{
		tcp_abort(pcb);
		return ERR_ABRT;
	}

	// From now, so nothing sent before the server gets to it is lost.
	slot_t *s = &_slots[id - 1];
	s->connected = true;
	_attach(s);
	listener->queue[listener->queued++] = id;

	return ERR_OK;
}

int ftp_socket_open(struct FtpSocket *sock, int domain, int type, int protocol)
{
	struct tcp_pcb *pcb = tcp_new();
	if (!pcb)
		return _fail(ENOMEM);

	sock->id = _alloc(pcb);
	if (!sock->id)
	{
		tcp_abort(pcb);
		return _fail(EMFILE);
	}
	_attach(_get(sock));

	return 0;
}

int ftp_socket_recv(struct FtpSocket *sock, void *buf, size_t size, int flags)
{
	slot_t *s = _get(sock);
	if (!s)
		return _fail(EBADF);

	if (s->rx)
	{
		u16_t len = size < s->rx->tot_len ? size : s->rx->tot_len;
		pbuf_copy_partial(s->rx, buf, len, 0);
		s->rx = pbuf_free_header(s->rx, len);
		if (s->pcb)
			tcp_recved(s->pcb, len);
		return len;
	}

	if (s->eof)
		return 0;
	return _fail(s->dead ? ECONNRESET : EAGAIN);
}

int ftp_socket_send(struct FtpSocket *sock, const void *buf, size_t size, int flags)
{
	slot_t *s = _get(sock);
	if (!s)
		return _fail(EBADF);
	if (!s->pcb || s->dead)
		return _fail(ECONNRESET);

	size_t room = tcp_sndbuf(s->pcb);
	if (size > room)
		size = room;
	if (!size)
		return _fail(EAGAIN);

	err_t err = tcp_write(s->pcb, buf, size, TCP_WRITE_FLAG_COPY);
	if (err == ERR_MEM)
	{
		tcp_output(s->pcb);
		return _fail(EAGAIN);
	}
	if (err != ERR_OK)
		return _fail(ECONNRESET);
	tcp_output(s->pcb);

	return size;
}

int ftp_socket_close(struct FtpSocket *sock)
{
	slot_t *s = _get(sock);
	if (s)
		_free(s);
	sock->id = 0;

	return 0;
}

int ftp_socket_accept(struct FtpSocket *out, struct FtpSocket *listen_sock, struct sockaddr *addr, size_t *addrlen)
{
	slot_t *l = _get(listen_sock);
	if (!l || !l->listening)
		return _fail(EBADF);
	if (!l->queued)
		return _fail(EAGAIN);

	out->id = l->queue[0];
	l->queued--;
	memmove(l->queue, l->queue + 1, l->queued * sizeof(l->queue[0]));

	slot_t *s = _get(out);
	if (addr)
	{
		struct sockaddr_in *in = (struct sockaddr_in *)addr;
		memset(in, 0, sizeof(*in));
		in->sin_family = PF_INET;
		if (s->pcb)
		{
			in->sin_port        = lwip_htons(s->pcb->remote_port);
			in->sin_addr.s_addr = ip_addr_get_ip4_u32(&s->pcb->remote_ip);
		}
	}

	return 0;
}

int ftp_socket_bind(struct FtpSocket *sock, struct sockaddr *addr, size_t addrlen)
{
	slot_t *s = _get(sock);
	if (!s || !s->pcb)
		return _fail(EBADF);

	struct sockaddr_in *in = (struct sockaddr_in *)addr;
	if (tcp_bind(s->pcb, IP_ADDR_ANY, lwip_ntohs(in->sin_port)) != ERR_OK)
		return _fail(EADDRINUSE);

	return 0;
}

int ftp_socket_connect(struct FtpSocket *sock, struct sockaddr *addr, size_t addrlen)
{
	slot_t *s = _get(sock);
	if (!s || !s->pcb || s->dead)
		return _fail(ECONNREFUSED);
	if (s->connected)
		return _fail(EISCONN);
	if (s->connecting)
		return _fail(EALREADY);

	struct sockaddr_in *in = (struct sockaddr_in *)addr;
	ip_addr_t ip;
	ip.addr = in->sin_addr.s_addr;
	if (tcp_connect(s->pcb, &ip, lwip_ntohs(in->sin_port), _on_connected) != ERR_OK)
		return _fail(ECONNREFUSED);
	s->connecting = true;

	return _fail(EINPROGRESS);
}

int ftp_socket_listen(struct FtpSocket *sock, int backlog)
{
	slot_t *s = _get(sock);
	if (!s || !s->pcb)
		return _fail(EBADF);

	tcp_recv(s->pcb, NULL);
	tcp_err(s->pcb, NULL);
	struct tcp_pcb *pcb = tcp_listen(s->pcb);
	if (!pcb)
		return _fail(ENOMEM);

	s->pcb = pcb;
	s->listening = true;
	tcp_arg(pcb, s);
	tcp_accept(pcb, _on_accept);

	return 0;
}

int ftp_socket_getsockname(struct FtpSocket *sock, struct sockaddr *addr, size_t *addrlen)
{
	slot_t *s = _get(sock);
	if (!s || !s->pcb)
		return _fail(EBADF);

	struct sockaddr_in *in = (struct sockaddr_in *)addr;
	memset(in, 0, sizeof(*in));
	in->sin_family      = PF_INET;
	in->sin_port        = lwip_htons(s->pcb->local_port);
	in->sin_addr.s_addr = ip_addr_get_ip4_u32(&s->pcb->local_ip);

	return 0;
}

int ftp_socket_set_reuseaddr_enable(struct FtpSocket *sock, int enable)
{
	slot_t *s = _get(sock);
	if (s && s->pcb)
		ip_set_option(s->pcb, SOF_REUSEADDR);
	return 0;
}

int ftp_socket_set_nodelay_enable(struct FtpSocket *sock, int enable)
{
	slot_t *s = _get(sock);
	if (s && s->pcb && !s->listening)
		tcp_nagle_disable(s->pcb);
	return 0;
}

int ftp_socket_set_keepalive_enable(struct FtpSocket *sock, int enable)    { return 0; }
int ftp_socket_set_throughput_enable(struct FtpSocket *sock, int enable)   { return 0; }
int ftp_socket_set_nonblocking_enable(struct FtpSocket *sock, int enable)  { return 0; }

int ftp_socket_poll(struct FtpSocketPollEntry *entries, struct FtpSocketPollFd *fds, size_t nfds, int timeout)
{
	inet_wait(NULL);

	int ready = 0;
	for (size_t i = 0; i < nfds; i++)
	{
		struct FtpSocketPollEntry *e = &entries[i];
		e->revents = 0;
		slot_t *s = e->fd ? _get(e->fd) : NULL;
		if (!s)
			continue;

		if (e->events & FtpSocketPollType_IN)
			if (s->listening ? s->queued : s->rx || s->eof || s->dead)
				e->revents |= FtpSocketPollType_IN;
		if (e->events & FtpSocketPollType_OUT)
			if (s->dead || (s->connected && s->pcb && tcp_sndbuf(s->pcb)))
				e->revents |= FtpSocketPollType_OUT;
		ready += !!e->revents;
	}

	return ready;
}

int ftp_inet_aton(const char *str, struct in_addr *out)
{
	ip4_addr_t a;
	if (!ip4addr_aton(str, &a))
		return -1;
	out->s_addr = a.addr;
	return 1;
}

char *ftp_inet_ntoa(struct in_addr addr)
{
	ip4_addr_t a;
	a.addr = addr.s_addr;
	return ip4addr_ntoa(&a);
}
