/* Minimal freestanding runtime support for the LEON3/QEMU development build.
 * Compiled with the same -mflat ABI as the kernel so no windowed libgcc
 * routine can rotate CWP underneath the flat scheduler/trap model. */
#include <stddef.h>
#include <stdint.h>

void *memset(void *dst, int value, size_t count) {
    unsigned char *out = dst;
    for (size_t i = 0; i < count; ++i) {
        out[i] = (unsigned char)value;
    }
    return dst;
}

void *memcpy(void *dst, const void *src, size_t count) {
    unsigned char *out = dst;
    const unsigned char *in = src;
    for (size_t i = 0; i < count; ++i) {
        out[i] = in[i];
    }
    return dst;
}

void *memmove(void *dst, const void *src, size_t count) {
    unsigned char *out = dst;
    const unsigned char *in = src;
    if (out < in) {
        for (size_t i = 0; i < count; ++i) {
            out[i] = in[i];
        }
    } else if (out > in) {
        for (size_t i = count; i > 0; --i) {
            out[i - 1] = in[i - 1];
        }
    }
    return dst;
}

/* Restoring binary long division using 32-bit halves. */
static uint64_t divide(uint64_t numerator, uint64_t denominator, uint64_t *remainder) {
    uint32_t nh = (uint32_t)(numerator >> 32);
    uint32_t nl = (uint32_t)numerator;
    uint32_t dh = (uint32_t)(denominator >> 32);
    uint32_t dl = (uint32_t)denominator;
    uint32_t rh = 0;
    uint32_t rl = 0;
    for (unsigned i = 0; i < 64; ++i) {
        uint32_t carry = nh >> 31;
        nh = (nh << 1) | (nl >> 31);
        nl <<= 1;
        rh = (rh << 1) | (rl >> 31);
        rl = (rl << 1) | carry;
        if (rh > dh || (rh == dh && rl >= dl)) {
            uint32_t borrow = (rl < dl) ? 1u : 0u;
            rl -= dl;
            rh -= dh + borrow;
            nl |= 1u;
        }
    }
    if (remainder) {
        *remainder = ((uint64_t)rh << 32) | rl;
    }
    return ((uint64_t)nh << 32) | nl;
}

uint64_t __udivmoddi4(uint64_t numerator, uint64_t denominator, uint64_t *remainder) {
    return divide(numerator, denominator, remainder);
}

uint64_t __udivdi3(uint64_t numerator, uint64_t denominator) {
    return divide(numerator, denominator, NULL);
}

uint64_t __umoddi3(uint64_t numerator, uint64_t denominator) {
    uint64_t remainder = 0;
    (void)divide(numerator, denominator, &remainder);
    return remainder;
}
