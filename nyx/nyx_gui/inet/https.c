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

#include <stdlib.h>
#include <string.h>

#include <bdk.h>

#include "https.h"
#include "cacert.h"

#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/platform.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>

#define URL_MAX     4096
#define HEAD_MAX    (32 * 1024)
#define STALL_MS    30000
#define REDIRECTS   6

static mbedtls_entropy_context  _entropy;
static mbedtls_ctr_drbg_context _drbg;
static mbedtls_x509_crt         _roots;
static mbedtls_ssl_config       _conf;
static mbedtls_ssl_context      _ssl;
static bool _ready;

int mbedtls_hardware_poll(void *data, unsigned char *out, size_t len, size_t *olen)
{
	static u8 buf[64] __attribute__((aligned(64)));

	for (size_t done = 0; done < len; done += sizeof(buf))
	{
		if (se_rng_pseudo(buf, sizeof(buf)))
			return -1;
		memcpy(out + done, buf, MIN(len - done, sizeof(buf)));
	}
	*olen = len;

	return 0;
}

static int _bio_send(void *ctx, const unsigned char *buf, size_t len)
{
	int res = inet_send(buf, len);
	if (res == -1)
		return MBEDTLS_ERR_SSL_WANT_WRITE;
	return res < 0 ? MBEDTLS_ERR_SSL_CONN_EOF : res;
}

static int _bio_recv(void *ctx, unsigned char *buf, size_t len)
{
	int res = inet_recv(buf, len);
	if (res == -1)
		return MBEDTLS_ERR_SSL_WANT_READ;
	return res < 0 ? MBEDTLS_ERR_SSL_CONN_EOF : res;
}

// mbedTLS is built without a clock, so the dates are checked here.
static int _check_dates(void *ctx, mbedtls_x509_crt *crt, int depth, uint32_t *flags)
{
	u32 today = inet_date();
	if (!today)
		return 0;

	if (today < (u32)(crt->valid_from.year * 10000 + crt->valid_from.mon * 100 + crt->valid_from.day))
		*flags |= MBEDTLS_X509_BADCERT_FUTURE;
	if (today > (u32)(crt->valid_to.year * 10000 + crt->valid_to.mon * 100 + crt->valid_to.day))
		*flags |= MBEDTLS_X509_BADCERT_EXPIRED;

	return 0;
}

static const char *_init(void)
{
	if (_ready)
		return NULL;

	mbedtls_entropy_init(&_entropy);
	mbedtls_ctr_drbg_init(&_drbg);
	mbedtls_x509_crt_init(&_roots);
	mbedtls_ssl_config_init(&_conf);
	mbedtls_ssl_init(&_ssl);

	if (mbedtls_ctr_drbg_seed(&_drbg, mbedtls_entropy_func, &_entropy, NULL, 0))
		return "No random numbers";

	// Roots using something this build leaves out are skipped.
	u32 loaded = 0;
	const u8 *der = ca_der;
	for (u32 i = 0; i < CA_COUNT; der += ca_sizes[i], i++)
		if (!mbedtls_x509_crt_parse_der_nocopy(&_roots, der, ca_sizes[i]))
			loaded++;
	if (!loaded)
		return "No root certificates";

	if (mbedtls_ssl_config_defaults(&_conf, MBEDTLS_SSL_IS_CLIENT,
		MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT))
		return "TLS setup failed";
	mbedtls_ssl_conf_authmode(&_conf, MBEDTLS_SSL_VERIFY_REQUIRED);
	mbedtls_ssl_conf_ca_chain(&_conf, &_roots, NULL);
	mbedtls_ssl_conf_verify(&_conf, _check_dates, NULL);
	mbedtls_ssl_conf_rng(&_conf, mbedtls_ctr_drbg_random, &_drbg);
	if (mbedtls_ssl_setup(&_ssl, &_conf))
		return "Out of memory for TLS";

	_ready = true;

	return NULL;
}

// Waits for the link, giving up after STALL_MS without progress.
static const char *_wait(inet_idle_t idle, u32 since)
{
	if (get_tmr_ms() - since > STALL_MS)
		return "Server stopped responding";
	return inet_wait(idle);
}

static const char *_tls_read(u8 *buf, u32 len, u32 *got, inet_idle_t idle)
{
	const char *err;
	u32 since = get_tmr_ms();

	while (true)
	{
		int res = mbedtls_ssl_read(&_ssl, buf, len);
		if (res > 0 || res == 0 || res == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || res == MBEDTLS_ERR_SSL_CONN_EOF)
		{
			*got = res > 0 ? res : 0;
			// Keep the link serviced even while data keeps coming.
			return inet_wait(idle);
		}
		if (res != MBEDTLS_ERR_SSL_WANT_READ && res != MBEDTLS_ERR_SSL_WANT_WRITE)
			return "TLS read failed";
		if ((err = _wait(idle, since)))
			return err;
	}
}

static const char *_tls_open(const char *host, u16 port, inet_idle_t idle)
{
	static char why[96];
	const char *err;

	if ((err = inet_connect(host, port, idle)))
		return err;

	mbedtls_ssl_session_reset(&_ssl);
	if (mbedtls_ssl_set_hostname(&_ssl, host))
		return "Out of memory for TLS";
	mbedtls_ssl_set_bio(&_ssl, NULL, _bio_send, _bio_recv, NULL);

	u32 since = get_tmr_ms();
	int res;
	while ((res = mbedtls_ssl_handshake(&_ssl)))
	{
		if (res == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED)
		{
			s_printf(why, "Certificate of %.48s is not trusted (%X)", host, mbedtls_ssl_get_verify_result(&_ssl));
			return why;
		}
		if (res != MBEDTLS_ERR_SSL_WANT_READ && res != MBEDTLS_ERR_SSL_WANT_WRITE)
		{
			s_printf(why, "TLS handshake failed (-%X)", -res);
			return why;
		}
		if ((err = _wait(idle, since)))
			return err;
	}

	return NULL;
}

static char _lower(char c)
{
	return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

// The value of a header, or NULL. head is the whole response head, NUL terminated.
static const char *_header(const char *head, const char *name)
{
	for (const char *line = strstr(head, "\r\n"); line; line = strstr(line, "\r\n"))
	{
		line += 2;
		u32 i = 0;
		while (name[i] && _lower(line[i]) == name[i])
			i++;
		if (!name[i] && line[i] == ':')
		{
			line += i + 1;
			while (*line == ' ' || *line == '\t')
				line++;
			return line;
		}
	}

	return NULL;
}

static bool _split(const char *url, char *host, u16 *port, const char **path)
{
	if (strncmp(url, "https://", 8))
		return false;
	url += 8;

	u32 n = 0;
	while (url[n] && url[n] != '/' && url[n] != ':')
	{
		if (n >= 255)
			return false;
		host[n] = url[n];
		n++;
	}
	host[n] = 0;
	url += n;

	*port = 443;
	if (*url == ':')
	{
		u32 p = 0;
		for (url++; *url >= '0' && *url <= '9'; url++)
			p = p * 10 + (*url - '0');
		if (!p || p > 0xFFFF)
			return false;
		*port = p;
	}

	*path = *url ? url : "/";

	return n != 0;
}

typedef struct
{
	bool chunked;
	int  state;   // 0 size line, 1 data, 2 the CRLF after it, 3 finished.
	u32  left, total, got;
	bool in_ext, digits;
} body_t;

// Takes raw bytes, hands the body in them to sink. False if it won't.
static bool _body(body_t *b, const u8 *p, u32 len, https_sink_t sink, void *ctx)
{
	if (!b->chunked)
	{
		if (b->total)
			len = MIN(len, b->total - b->got);
		b->got += len;
		return !len || sink(ctx, p, len, b->total);
	}

	while (len && b->state != 3)
	{
		if (b->state == 1)
		{
			u32 n = MIN(len, b->left);
			if (!sink(ctx, p, n, 0))
				return false;
			p += n;
			len -= n;
			b->got += n;
			if (!(b->left -= n))
				b->state = 2;
			continue;
		}

		char c = *p++;
		len--;
		if (b->state == 2)
		{
			if (c == '\n')
			{
				b->state = 0;
				b->in_ext = b->digits = false;
			}
		}
		else if (c == '\n')
		{
			if (b->digits)
				b->state = b->left ? 1 : 3;
		}
		else if (c == ';')
			b->in_ext = true;
		else if (!b->in_ext)
		{
			char l = _lower(c);
			int d = l >= '0' && l <= '9' ? l - '0' : l >= 'a' && l <= 'f' ? l - 'a' + 10 : -1;
			if (d >= 0)
			{
				b->left = b->left << 4 | d;
				b->digits = true;
			}
		}
	}

	return true;
}

// One request. A redirect leaves its target in url and sets *again.
static const char *_request(char *url, char *head, bool *again, https_sink_t sink, void *ctx, inet_idle_t idle)
{
	static char why[48];
	static char host[256];
	const char *path, *err;
	u16 port;

	*again = false;
	if (!_split(url, host, &port, &path))
		return "Not an https:// address";
	if ((err = _tls_open(host, port, idle)))
		return err;

	if (strlen(path) + strlen(host) > HEAD_MAX - 256)
		return "Address too long";
	s_printf(head, "GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: hekate-nyx\r\nAccept: */*\r\n"
		"Accept-Encoding: identity\r\nConnection: close\r\n\r\n", path, host);

	u32 len = strlen(head), sent = 0, since = get_tmr_ms();
	while (sent < len)
	{
		int res = mbedtls_ssl_write(&_ssl, (u8 *)head + sent, len - sent);
		if (res > 0)
			sent += res;
		else if (res != MBEDTLS_ERR_SSL_WANT_READ && res != MBEDTLS_ERR_SSL_WANT_WRITE)
			return "TLS write failed";
		else if ((err = _wait(idle, since)))
			return err;
	}

	u32 have = 0, got;
	char *end = NULL;
	while (!end)
	{
		if (have >= HEAD_MAX - 1)
			return "Response headers too large";
		if ((err = _tls_read((u8 *)head + have, HEAD_MAX - 1 - have, &got, idle)))
			return err;
		if (!got)
			return "Connection closed before a response";
		have += got;
		head[have] = 0;
		end = strstr(head, "\r\n\r\n");
	}

	u32 body_at = end + 4 - head;
	end[2] = 0;

	if (strncmp(head, "HTTP/1.", 7))
		return "Not an HTTP response";
	int status = atoi(head + 9);

	if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308)
	{
		const char *to = _header(head, "location");
		if (!to)
			return "Redirect without a target";
		u32 n = 0;
		while (to[n] && to[n] != '\r')
			n++;

		if (*to == '/')
		{
			// Same host. path points into url, so url is rebuilt in place.
			u32 origin = 8;
			while (url[origin] && url[origin] != '/')
				origin++;
			if (origin + n >= URL_MAX)
				return "Redirect address too long";
			memcpy(url + origin, to, n);
			url[origin + n] = 0;
		}
		else
		{
			if (n >= URL_MAX)
				return "Redirect address too long";
			memcpy(url, to, n);
			url[n] = 0;
		}
		*again = true;
		return NULL;
	}

	if (status != 200)
	{
		s_printf(why, "Server answered HTTP %d", status);
		return why;
	}

	body_t b;
	memset(&b, 0, sizeof(b));
	const char *te = _header(head, "transfer-encoding");
	const char *cl = _header(head, "content-length");
	if (te && _lower(*te) == 'c')
		b.chunked = true;
	else if (cl)
	{
		for (; *cl >= '0' && *cl <= '9'; cl++)
			b.total = b.total * 10 + (*cl - '0');
		if (!b.total)
			return NULL;
	}

	if (!_body(&b, (u8 *)head + body_at, have - body_at, sink, ctx))
		return "Could not store the download";

	while (!(b.chunked ? b.state == 3 : b.total && b.got >= b.total))
	{
		if ((err = _tls_read((u8 *)head, HEAD_MAX, &got, idle)))
			return err;
		if (!got)
			return b.chunked || b.total ? "Download was cut short" : NULL;
		if (!_body(&b, (u8 *)head, got, sink, ctx))
			return "Could not store the download";
	}

	return NULL;
}

const char *https_get(const char *url, https_sink_t sink, void *ctx, inet_idle_t idle)
{
	const char *err = _init();
	if (err)
		return err;
	if (strlen(url) >= URL_MAX)
		return "Address too long";

	char *cur  = malloc(URL_MAX);
	char *head = malloc(HEAD_MAX);
	strcpy(cur, url);

	err = "Too many redirects";
	for (u32 i = 0; i < REDIRECTS; i++)
	{
		bool again;
		const char *res = _request(cur, head, &again, sink, ctx, idle);
		inet_close();
		if (res || !again)
		{
			err = res;
			break;
		}
	}

	free(head);
	free(cur);

	return err;
}
