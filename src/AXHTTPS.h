// HTTPS GET with the built-in Mbed TLS: these versions of iOS cannot negotiate AES-GCM themselves.
#import <Foundation/Foundation.h>
#include <errno.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <pthread.h>
#include "mbedtls/ssl.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
#ifndef AX_CERTIFICATES
#define AX_CERTIFICATES @"/Library/Application Support/AssistantX/Plugins/Wolfram.asxplugin/cacert.pem"
#endif
static mbedtls_x509_crt axRoots; // read-only once loaded, so every connection can share it
static BOOL axRootsLoaded;
static void axLoadRoots(void) { @autoreleasepool {
    mbedtls_x509_crt_init(&axRoots);
    NSMutableData *pem = [NSMutableData dataWithContentsOfFile:AX_CERTIFICATES];
    if (!pem) return;
    [pem appendBytes:"" length:1];
    axRootsLoaded = mbedtls_x509_crt_parse(&axRoots, pem.bytes, pem.length) >= 0 && axRoots.raw.len;
} }
static int axSend(void *fd, const unsigned char *bytes, size_t size) {
    ssize_t n = send(*(int *)fd, bytes, size, 0);
    return n >= 0 ? (int)n : errno == EINTR ? MBEDTLS_ERR_SSL_WANT_WRITE : MBEDTLS_ERR_SSL_TIMEOUT;
}
static int axReceive(void *fd, unsigned char *bytes, size_t size) {
    ssize_t n = recv(*(int *)fd, bytes, size, 0);
    return n >= 0 ? (int)n : errno == EINTR ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_SSL_TIMEOUT;
}
static int axSocket(const char *host, double seconds) {
    struct addrinfo hints = {0}, *list = NULL; int fd = -1;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, "443", &hints, &list)) return -1;
    for (struct addrinfo *a = list; a && fd < 0; a = a->ai_next) {
        if ((fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol)) < 0) continue;
        int flags = fcntl(fd, F_GETFL), error = 0, on = 1; socklen_t size = sizeof(error);
        setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
        fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        connect(fd, a->ai_addr, a->ai_addrlen);
        fd_set set; FD_ZERO(&set); FD_SET(fd, &set); struct timeval wait = {3, 0};
        if (select(fd + 1, NULL, &set, NULL, &wait) != 1 || getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size) || error) { close(fd); fd = -1; continue; }
        fcntl(fd, F_SETFL, flags);
        struct timeval limit = {(int)seconds + 1, 0};
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit)); setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit));
    }
    freeaddrinfo(list);
    return fd;
}
// Returns the body, or nil unless the certificate is valid and the status is 200.
static NSData *axGet(NSURL *url, NSDate *deadline, int *status) {
    static pthread_once_t once = PTHREAD_ONCE_INIT; pthread_once(&once, axLoadRoots);
    if (status) *status = 0;
    double left = [deadline timeIntervalSinceNow];
    if (!axRootsLoaded || left <= 0 || ![[url scheme] isEqualToString:@"https"]) return nil;
    const char *host = [[url host] UTF8String];
    int fd = axSocket(host, left);
    if (fd < 0) return nil;
    NSMutableData *data = [NSMutableData data];
    mbedtls_ssl_context ssl; mbedtls_ssl_config config; mbedtls_entropy_context entropy; mbedtls_ctr_drbg_context random;
    mbedtls_ssl_init(&ssl); mbedtls_ssl_config_init(&config); mbedtls_entropy_init(&entropy); mbedtls_ctr_drbg_init(&random);
    if (!mbedtls_ctr_drbg_seed(&random, mbedtls_entropy_func, &entropy, NULL, 0) &&
        !mbedtls_ssl_config_defaults(&config, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT)) {
        mbedtls_ssl_conf_authmode(&config, MBEDTLS_SSL_VERIFY_REQUIRED);
        mbedtls_ssl_conf_ca_chain(&config, &axRoots, NULL);
        mbedtls_ssl_conf_rng(&config, mbedtls_ctr_drbg_random, &random);
        int r = mbedtls_ssl_setup(&ssl, &config);
        if (!r) r = mbedtls_ssl_set_hostname(&ssl, host); // SNI, and the name the certificate must carry
        mbedtls_ssl_set_bio(&ssl, &fd, axSend, axReceive, NULL);
        if (!r) while ((r = mbedtls_ssl_handshake(&ssl)) == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) if ([deadline timeIntervalSinceNow] <= 0) break;
        if (!r && mbedtls_ssl_get_verify_result(&ssl) == 0) {
            NSString *absolute = [url absoluteString];
            NSRange start = [absolute rangeOfString:[url host]];
            NSString *path = [absolute substringFromIndex:NSMaxRange(start)];
            NSString *request = [NSString stringWithFormat:@"GET %@ HTTP/1.0\r\nHost: %s\r\nUser-Agent: AssistantXWolfram (iOS plugin)\r\nConnection: close\r\n\r\n", path.length ? path : @"/", host];
            const unsigned char *bytes = (const unsigned char *)[request UTF8String]; size_t size = strlen((const char *)bytes), sent = 0;
            while (sent < size && [deadline timeIntervalSinceNow] > 0) {
                r = mbedtls_ssl_write(&ssl, bytes + sent, size - sent);
                if (r > 0) sent += r; else if (r != MBEDTLS_ERR_SSL_WANT_READ && r != MBEDTLS_ERR_SSL_WANT_WRITE) break;
            }
            unsigned char buffer[8192];
            while (sent == size && [deadline timeIntervalSinceNow] > 0 && data.length < 4000000) {
                r = mbedtls_ssl_read(&ssl, buffer, sizeof(buffer));
                if (r > 0) [data appendBytes:buffer length:r]; else if (r != MBEDTLS_ERR_SSL_WANT_READ && r != MBEDTLS_ERR_SSL_WANT_WRITE) break;
            }
        }
    }
    mbedtls_ssl_free(&ssl); mbedtls_ssl_config_free(&config); mbedtls_ctr_drbg_free(&random); mbedtls_entropy_free(&entropy); close(fd);
    NSRange end = [data rangeOfData:[NSData dataWithBytes:"\r\n\r\n" length:4] options:0 range:NSMakeRange(0, data.length)];
    int code = 0; char head[32] = {0};
    [data getBytes:head length:MIN(data.length, sizeof(head) - 1)];
    sscanf(head, "HTTP/%*s %d", &code);
    if (status) *status = code;
    if (!end.length || code != 200) return nil;
    NSData *body = [data subdataWithRange:NSMakeRange(NSMaxRange(end), data.length - NSMaxRange(end))];
    // Never hand on a reply cut short by the deadline: half an image is drawn black.
    NSString *headers = [[[[NSString alloc] initWithData:[data subdataWithRange:NSMakeRange(0, end.location)] encoding:NSISOLatin1StringEncoding] autorelease] lowercaseString];
    NSRange length = [headers rangeOfString:@"\r\ncontent-length:"];
    if (length.length && (long long)body.length != [[headers substringFromIndex:NSMaxRange(length)] longLongValue]) return nil;
    return body;
}
static NSString *axEscape(NSString *s) {
    return [(id)CFURLCreateStringByAddingPercentEscapes(NULL, (CFStringRef)s, NULL, CFSTR("!*'();:@&=+$,/?%#[]\""), kCFStringEncodingUTF8) autorelease];
}
