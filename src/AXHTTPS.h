// HTTPS GET through the OpenSSL installed from Cydia: iOS 6 itself has no AES-GCM.
#import <Foundation/Foundation.h>
#include <dlfcn.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <pthread.h>
static struct {
    void *(*method)(void), *(*ctx_new)(const void *), *(*ssl_new)(void *), *(*param)(void *);
    int (*locations)(void *, const char *, const char *), (*set_fd)(void *, int), (*connect)(void *), (*host)(void *, const char *),
        (*read)(void *, void *, int), (*write)(void *, const void *, int);
    long (*ctrl)(void *, int, long, void *), (*verified)(const void *);
    void (*verify)(void *, int, void *), (*ssl_free)(void *);
    void *ctx;
} axTLS;
static void axTLSLoad(void) {
    void *lib = dlopen("/usr/lib/libssl.1.1.dylib", RTLD_NOW | RTLD_LOCAL);
    if (!lib) lib = dlopen("/usr/lib/libssl.3.dylib", RTLD_NOW | RTLD_LOCAL);
    if (!lib) return;
#define AX_LOAD(field, name) if (!(axTLS.field = dlsym(lib, name))) return
    AX_LOAD(method, "TLS_client_method"); AX_LOAD(ctx_new, "SSL_CTX_new"); AX_LOAD(ssl_new, "SSL_new");
    AX_LOAD(locations, "SSL_CTX_load_verify_locations"); AX_LOAD(set_fd, "SSL_set_fd"); AX_LOAD(connect, "SSL_connect");
    AX_LOAD(host, "SSL_set1_host"); AX_LOAD(read, "SSL_read"); AX_LOAD(write, "SSL_write"); AX_LOAD(ctrl, "SSL_ctrl");
    AX_LOAD(verified, "SSL_get_verify_result"); AX_LOAD(verify, "SSL_CTX_set_verify"); AX_LOAD(ssl_free, "SSL_free");
    void *ctx = axTLS.ctx_new(axTLS.method());
    if (!ctx || axTLS.locations(ctx, "/etc/ssl/certs/cacert.pem", NULL) != 1) return;
    axTLS.verify(ctx, 1, NULL); // SSL_VERIFY_PEER
    axTLS.ctx = ctx;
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
    static pthread_once_t once = PTHREAD_ONCE_INIT; pthread_once(&once, axTLSLoad);
    if (status) *status = 0;
    double left = [deadline timeIntervalSinceNow];
    if (!axTLS.ctx || left <= 0 || ![[url scheme] isEqualToString:@"https"]) return nil;
    const char *host = [[url host] UTF8String];
    int fd = axSocket(host, left);
    if (fd < 0) return nil;
    NSMutableData *data = [NSMutableData data];
    void *ssl = axTLS.ssl_new(axTLS.ctx);
    axTLS.ctrl(ssl, 55, 0, (void *)host); // SNI
    if (axTLS.host(ssl, host) == 1 && axTLS.set_fd(ssl, fd) == 1 && axTLS.connect(ssl) == 1 && axTLS.verified(ssl) == 0) {
        NSString *absolute = [url absoluteString];
        NSRange start = [absolute rangeOfString:[url host]];
        NSString *path = [absolute substringFromIndex:NSMaxRange(start)];
        NSString *request = [NSString stringWithFormat:@"GET %@ HTTP/1.0\r\nHost: %s\r\nUser-Agent: AssistantXWolfram/0.2 (iOS plugin)\r\nConnection: close\r\n\r\n", path.length ? path : @"/", host];
        const char *bytes = [request UTF8String]; char buffer[8192]; int n;
        if (axTLS.write(ssl, bytes, (int)strlen(bytes)) > 0)
            while ([deadline timeIntervalSinceNow] > 0 && data.length < 4000000 && (n = axTLS.read(ssl, buffer, sizeof(buffer))) > 0) [data appendBytes:buffer length:n];
    }
    axTLS.ssl_free(ssl); close(fd);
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
