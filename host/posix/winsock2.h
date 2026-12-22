// Sockets under Winsock's names, as the host's units use them (net.cpp, online.cpp, vault.h): Berkeley's on the other
// systems, and on Windows Winsock's own, over the types of posix/windows.h.
#pragma once
#include <windows.h>
#ifdef _WIN32
// (mingw-w64's own header wants all of Windows' <windows.h>: what is used of it is declared here)
typedef uintptr_t SOCKET;
typedef int socklen_t;
#define INVALID_SOCKET (~(SOCKET)0)
#define SOCKET_ERROR (-1)
#define WSAEWOULDBLOCK 10035
#define WSAEMSGSIZE 10040
#define WSAECONNRESET 10054
#define AF_UNSPEC 0
#define AF_INET 2
#define SOCK_DGRAM 2
#define IPPROTO_UDP 17
#define SOL_SOCKET 0xFFFF
#define SO_RCVBUF 0x1002
#define SO_SNDBUF 0x1001
#define SO_BROADCAST 0x20
#define SO_REUSEADDR 4
#define INADDR_ANY 0u
#define INADDR_LOOPBACK 0x7F000001u
#define INADDR_NONE 0xFFFFFFFFu
#define INET_ADDRSTRLEN 22
#define FIONBIO 0x8004667E
#define POLLIN 0x300
#define IOC_VENDOR 0x18000000
#define _WSAIOW(x, y) (0x80000000u | (x) | (y))
typedef unsigned short u_short;
typedef unsigned int u_long;
struct in_addr { union { struct { BYTE s_b1, s_b2, s_b3, s_b4; } S_un_b; u_long s_addr; }; };
struct sockaddr { u_short sa_family; char sa_data[14]; };
struct sockaddr_in { short sin_family; u_short sin_port; in_addr sin_addr; char sin_zero[8]; };
struct sockaddr_storage { short ss_family; char pad[6]; long long align; char rest[112]; };
struct addrinfo { int ai_flags, ai_family, ai_socktype, ai_protocol; size_t ai_addrlen; char * ai_canonname; sockaddr * ai_addr; addrinfo * ai_next; };
struct WSADATA { WORD wVersion, wHighVersion; unsigned short iMaxSockets, iMaxUdpDg; char * lpVendorInfo; char szDescription[257], szSystemStatus[129]; };
struct WSAPOLLFD { SOCKET fd; short events, revents; };
struct fd_set { unsigned count; SOCKET sockets[64]; };
#define FD_ZERO(set) ((set)->count = 0)
#define FD_SET(s, set) ((void)((set)->count < 64 && ((set)->sockets[(set)->count++] = (s))))
#include <sys/time.h>
extern "C" {
#define WINSOCK __declspec(dllimport)
WINSOCK int WSAStartup(WORD version, WSADATA * data);
WINSOCK int WSACleanup();
WINSOCK int WSAGetLastError();
WINSOCK int WSAPoll(WSAPOLLFD * sockets, unsigned count, int milliseconds);
WINSOCK int WSAIoctl(SOCKET s, DWORD code, void * in, DWORD inBytes, void * out, DWORD outBytes, DWORD * bytes, void * overlapped, void * routine);
WINSOCK SOCKET socket(int family, int type, int protocol);
WINSOCK int closesocket(SOCKET s);
WINSOCK int bind(SOCKET s, const sockaddr * address, int bytes);
WINSOCK int connect(SOCKET s, const sockaddr * address, int bytes);
WINSOCK int sendto(SOCKET s, const char * data, int bytes, int flags, const sockaddr * to, int toBytes);
WINSOCK int recvfrom(SOCKET s, char * data, int bytes, int flags, sockaddr * from, int * fromBytes);
WINSOCK int getsockname(SOCKET s, sockaddr * address, int * bytes);
WINSOCK int setsockopt(SOCKET s, int level, int name, const char * value, int bytes);
WINSOCK int ioctlsocket(SOCKET s, int request, u_long * value);
WINSOCK int select(int count, fd_set * read, fd_set * write, fd_set * except, const timeval * wait);
WINSOCK int getaddrinfo(const char * name, const char * service, const addrinfo * hints, addrinfo ** result);
WINSOCK void freeaddrinfo(addrinfo * result);
WINSOCK const char * inet_ntop(int family, const void * address, char * text, size_t bytes);
WINSOCK int inet_pton(int family, const char * text, void * address);
#undef WINSOCK
}
static inline u_short htons(u_short v) { return __builtin_bswap16(v); }
static inline u_short ntohs(u_short v) { return __builtin_bswap16(v); }
static inline u_long htonl(u_long v) { return __builtin_bswap32(v); }
static inline u_long ntohl(u_long v) { return __builtin_bswap32(v); }
#else
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>

typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define closesocket close
#define WSAGetLastError() errno
#define WSAECONNRESET ECONNRESET
#define WSAEMSGSIZE EMSGSIZE
#define WSAEWOULDBLOCK EWOULDBLOCK
typedef struct pollfd WSAPOLLFD;
#define WSAPoll poll
#ifndef MAKEWORD
#define MAKEWORD(low, high) ((WORD)(((BYTE)(low)) | ((WORD)((BYTE)(high))) << 8))
#endif

struct WSADATA { WORD wVersion; };
static inline int WSAStartup(WORD, WSADATA * data) { data->wVersion = 0x202; return 0; }
static inline int WSACleanup() { return 0; }
static inline int ioctlsocket(SOCKET s, unsigned long request, u_long * value) {
	int v = (int)*value;
	return ioctl(s, request, &v);
}
// Windows' WSAIoctl is asked one thing (SIO_UDP_CONNRESET, off): what these systems do already
#define IOC_VENDOR 0x18000000
#define _WSAIOW(x, y) ((x) | (y))
static inline int WSAIoctl(SOCKET, DWORD, void *, DWORD, void *, DWORD, DWORD * bytes, void *, void *) { if (bytes) *bytes = 0; return 0; }
#endif
