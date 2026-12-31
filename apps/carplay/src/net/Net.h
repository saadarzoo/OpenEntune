/* cp-app: socket and CDC-NCM interface shared by the CarPlay protocol modules.
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * On the target the sockets live in the process's own lwIP stack behind
 * the iPhone's NCM link; host tests link NetPosix.c instead.  The car's
 * network stack is never touched.
 */
#ifndef CP_APP_NET_H
#define CP_APP_NET_H

#ifdef __cplusplus
extern "C" {
#endif

struct net_addr {
    unsigned char ip[16]; /* IPv6, or IPv4 in the first 4 bytes (v4 = 1) */
    int v4;
    unsigned short port;
};

int net_init(void);
int net_tcp_listen(unsigned short port, unsigned short *bound);
int net_accept(int s, struct net_addr *peer, int timeout_ms);
int net_recv(int s, void *b, int n, int timeout_ms);
int net_recv_all(int s, void *b, int n, int timeout_ms);
int net_pending(int s);
int net_send(int s, const void *b, int n);
void net_send_timeout(int s, int ms);
int net_resent(int s);
void net_shutdown(int s);
int net_udp(unsigned short port, unsigned short *bound);
int net_recvfrom(int s, void *b, int n, int timeout_ms, struct net_addr *from);
int net_sendto(int s, const void *b, int n, const struct net_addr *to);
int net_peer(int s, struct net_addr *a);
void net_close(int s);
const char *net_text(const struct net_addr *a, char *buf, unsigned size);
void net_addr_v4(struct net_addr *a, const unsigned char ip[4],
                 unsigned short port);
int net_addr_get_v4(const struct net_addr *a, unsigned char ip[4]);
void net_set_ttl(int s, int ttl);
int net_tcp_connect(const struct net_addr *to, int timeout_ms);

/* CDC-NCM NTB16 framing and its lwIP interface. */
typedef int (*ncm_send_fn)(void *ctx, const unsigned char *block, unsigned n);
int ncm_start(const unsigned char mac[6], unsigned packet, ncm_send_fn send,
              void *ctx);
void ncm_input(const unsigned char *data, unsigned n);
/* Ethernet frames from / to the iPhone since ncm_start() */
void ncm_counts(unsigned long long *in, unsigned long long *out);
/* ms_now() of the first frame that went either way (the link works from then on), 0: none yet */
long long ncm_link_since(void);
const char *ncm_address(void);
void ncm_pcap(const char *path);

#ifdef __cplusplus
}
#endif

#endif
