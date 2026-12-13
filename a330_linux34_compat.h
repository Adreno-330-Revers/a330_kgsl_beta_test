#ifndef A330_LINUX34_COMPAT_H
#define A330_LINUX34_COMPAT_H

#include <errno.h>
#include <stddef.h>

#ifndef MADV_WIPEONFORK
#define MADV_WIPEONFORK 18
#endif

int __real_madvise(void *addr, size_t length, int advice);
int __wrap_madvise(void *addr, size_t length, int advice);

/* Linux 3.4 lacks MADV_WIPEONFORK (4.14+); ignore EINVAL so Bionic arc4random works. */
int __wrap_madvise(void *addr, size_t length, int advice) {
    int rc = __real_madvise(addr, length, advice);
    if (rc < 0 && errno == EINVAL && advice == MADV_WIPEONFORK) {
        errno = 0;
        return 0;
    }
    return rc;
}

#endif
