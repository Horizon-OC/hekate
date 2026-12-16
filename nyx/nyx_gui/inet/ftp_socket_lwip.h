// ftpsrv's socket interface, on lwIP's raw API.
#ifndef _FTP_SOCKET_LWIP_H_
#define _FTP_SOCKET_LWIP_H_

#include <stddef.h>
#include <stdint.h>

#define PF_INET     2
#define SOCK_STREAM 1
#define INADDR_ANY  0u

struct in_addr
{
	uint32_t s_addr;
};

struct sockaddr
{
	uint16_t sa_family;
	char sa_data[14];
};

struct sockaddr_in
{
	uint16_t sin_family;
	uint16_t sin_port;
	struct in_addr sin_addr;
	char sin_zero[8];
};

#undef htons
#undef ntohs
#define htons(x) __builtin_bswap16(x)
#define ntohs(x) __builtin_bswap16(x)

int   ftp_inet_aton(const char *s, struct in_addr *out);
char *ftp_inet_ntoa(struct in_addr addr);
#define inet_aton ftp_inet_aton
#define inet_ntoa ftp_inet_ntoa

// Slot number plus one, so a zeroed socket is a closed one.
struct FtpSocket
{
	int id;
};

struct FtpSocketPollFd
{
	int unused;
};

#endif
