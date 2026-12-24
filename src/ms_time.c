#include "mbedtls/platform_time.h"
#include <sys/time.h>
mbedtls_ms_time_t mbedtls_ms_time(void) { struct timeval t; gettimeofday(&t, 0); return (mbedtls_ms_time_t)t.tv_sec * 1000 + t.tv_usec / 1000; }
