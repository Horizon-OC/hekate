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

#include <string.h>

#include <bdk.h>

#include "inet.h"
#include "../wifi/wifi.h"

#include <lwip/dns.h>
#include <lwip/etharp.h>
#include <lwip/init.h>
#include <lwip/netif.h>
#include <lwip/pbuf.h>
#include <lwip/tcp.h>
#include <lwip/priv/tcp_priv.h>
#include <lwip/timeouts.h>
#include <netif/ethernet.h>

#define CONNECT_MS 15000

static struct netif _netif;
static bool _inited;

static struct tcp_pcb *_pcb;
static struct pbuf *_rx;
static bool _connected, _eof, _dead;

static int _dns_state; // 0 waiting, 1 found, -1 failed.
static ip_addr_t _dns_addr;

u32_t sys_now(void)
{
	return get_tmr_ms();
}

unsigned int inet_rand(void)
{
	static u8 buf[16] __attribute__((aligned(64)));

	if (se_rng_pseudo(buf, sizeof(buf)))
		return get_tmr_us() * 2654435761u;

	u32 value;
	memcpy(&value, buf, 4);
	return value;
}

u32 inet_date(void)
{
	rtc_time_t time;
	max77620_rtc_get_time(&time);

	if (time.year < 2026)
		return 0;

	return time.year * 10000 + time.month * 100 + time.day;
}

static err_t _link_output(struct netif *netif, struct pbuf *p)
{
	static u8 frame[1536];

	if (p->tot_len > sizeof(frame))
		return ERR_BUF;
	pbuf_copy_partial(p, frame, p->tot_len, 0);

	// All buffers in flight: give the chip a moment to finish one.
	u32 start = get_tmr_ms();
	while (wifi_tx(frame, p->tot_len))
	{
		if (!wifi_link_up() || get_tmr_ms() - start > 50)
			break; // TCP sends it again.
		wifi_pump();
	}

	return ERR_OK;
}

static err_t _netif_init(struct netif *netif)
{
	netif->name[0]    = 'w';
	netif->name[1]    = 'l';
	netif->mtu        = 1500;
	netif->hwaddr_len = 6;
	netif->flags      = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_ETHERNET;
	netif->output     = etharp_output;
	netif->linkoutput = _link_output;

	return ERR_OK;
}

static void _poll(void)
{
	static u8 frame[1536];
	int len;

	wifi_pump();
	for (u32 i = 0; i < 64 && (len = wifi_rx(frame, sizeof(frame))) > 0; i++)
	{
		struct pbuf *p = pbuf_alloc(PBUF_RAW, len, PBUF_POOL);
		if (!p)
			break;
		pbuf_take(p, frame, len);
		if (_netif.input(p, &_netif) != ERR_OK)
			pbuf_free(p);
	}

	sys_check_timeouts();
}

const char *inet_wait(inet_idle_t idle)
{
	_poll();

	if (!wifi_link_up())
		return "Wi-Fi disconnected";
	if (idle && !idle())
		return "Cancelled";

	return NULL;
}

static bool _setup(void)
{
	if (!wifi_link_up())
		return false;

	u32 ip, mask, gw, dns;
	u8 mac[6];
	wifi_addrs(&ip, &mask, &gw, &dns, mac);

	ip4_addr_t a, m, g;
	a.addr = lwip_htonl(ip);
	m.addr = lwip_htonl(mask);
	g.addr = lwip_htonl(gw);

	if (!_inited)
	{
		lwip_init();
		if (!netif_add(&_netif, &a, &m, &g, NULL, _netif_init, ethernet_input))
			return false;
		_inited = true;
	}

	memcpy(_netif.hwaddr, mac, 6);
	netif_set_addr(&_netif, &a, &m, &g);
	netif_set_default(&_netif);
	netif_set_link_up(&_netif);
	netif_set_up(&_netif);

	// A public resolver if the lease named none.
	ip_addr_t server;
	server.addr = lwip_htonl(dns ? dns : 0x01010101);
	dns_setserver(0, &server);

	return true;
}

bool inet_up(void)
{
	return _setup();
}

void inet_reset(void)
{
	inet_close();
	if (!_inited)
		return;

	// Nothing of these can be delivered any more, and they hold lwIP's heap.
	while (tcp_active_pcbs)
		tcp_abort(tcp_active_pcbs);
	while (tcp_tw_pcbs)
		tcp_abort(tcp_tw_pcbs);
	etharp_cleanup_netif(&_netif);
}

static void _dns_found(const char *name, const ip_addr_t *addr, void *arg)
{
	if (addr)
		_dns_addr = *addr;
	_dns_state = addr ? 1 : -1;
}

static err_t _on_connected(void *arg, struct tcp_pcb *pcb, err_t err)
{
	_connected = true;
	return ERR_OK;
}

static err_t _on_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err)
{
	if (!p)
		_eof = true;
	else if (_rx)
		pbuf_cat(_rx, p);
	else
		_rx = p;

	return ERR_OK;
}

static void _on_error(void *arg, err_t err)
{
	_pcb  = NULL; // lwIP has freed it.
	_dead = true;
}

void inet_close(void)
{
	if (_pcb)
	{
		tcp_recv(_pcb, NULL);
		tcp_err(_pcb, NULL);
		if (tcp_close(_pcb) != ERR_OK)
			tcp_abort(_pcb);
		_pcb = NULL;
	}
	if (_rx)
		pbuf_free(_rx);
	_rx = NULL;
}

const char *inet_connect(const char *host, u16 port, inet_idle_t idle)
{
	inet_close();
	if (!_setup())
		return "Not connected to Wi-Fi";

	const char *err;
	u32 start = get_tmr_ms();

	_dns_state = 0;
	err_t res = dns_gethostbyname(host, &_dns_addr, _dns_found, NULL);
	if (res == ERR_OK)
		_dns_state = 1;
	else if (res != ERR_INPROGRESS)
		return "DNS lookup failed";

	while (!_dns_state)
	{
		if ((err = inet_wait(idle)))
			return err;
		if (get_tmr_ms() - start > CONNECT_MS)
			return "DNS lookup timed out";
	}
	if (_dns_state < 0)
		return "Host not found";

	_connected = _eof = _dead = false;
	_pcb = tcp_new();
	if (!_pcb)
		return "Out of sockets";
	tcp_recv(_pcb, _on_recv);
	tcp_err(_pcb, _on_error);
	if (tcp_connect(_pcb, &_dns_addr, port, _on_connected) != ERR_OK)
	{
		inet_close();
		return "Connection failed";
	}

	start = get_tmr_ms();
	while (!_connected)
	{
		if (_dead)
			return "Connection refused";
		if ((err = inet_wait(idle)) || get_tmr_ms() - start > CONNECT_MS)
		{
			inet_close();
			return err ? err : "Connection timed out";
		}
	}

	return NULL;
}

int inet_send(const void *data, u32 len)
{
	if (!_pcb || _dead)
		return -2;

	u32 room = tcp_sndbuf(_pcb);
	if (!room)
		return -1;
	len = MIN(len, room);

	err_t res = tcp_write(_pcb, data, len, TCP_WRITE_FLAG_COPY);
	if (res == ERR_MEM)
		return -1;
	if (res != ERR_OK)
		return -2;
	tcp_output(_pcb);

	return len;
}

int inet_recv(void *data, u32 len)
{
	if (!_rx)
	{
		if (_eof)
			return 0;
		return _dead || !_pcb ? -2 : -1;
	}

	len = MIN(len, MIN(_rx->tot_len, 0xFFFF));
	pbuf_copy_partial(_rx, data, len, 0);
	_rx = pbuf_free_header(_rx, len);
	if (_pcb)
		tcp_recved(_pcb, len);

	return len;
}
