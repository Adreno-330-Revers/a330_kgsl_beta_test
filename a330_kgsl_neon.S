/*
 * NEON ASM fast kernels for Adreno 330 KGSL / PM4 command stream & framebuffer ops
 * Targets: Replicant ARMv7-A (+NEON) and AArch64 (ARMv8)
 */

#if defined(__aarch64__)

.text
.align 4

/* void a330_copy_dwords_neon(uint32_t *dst [x0], const uint32_t *src [x1], size_t dword_count [x2]) */
.global a330_copy_dwords_neon
.type a330_copy_dwords_neon, %function
a330_copy_dwords_neon:
    cmp     x2, #4
    b.lo    .Lcopy64_tail
.Lcopy64_vec:
    ld1     {v0.4s}, [x1], #16
    st1     {v0.4s}, [x0], #16
    sub     x2, x2, #4
    cmp     x2, #4
    b.hs    .Lcopy64_vec
.Lcopy64_tail:
    cbz     x2, .Lcopy64_done
.Lcopy64_s:
    ldr     w3, [x1], #4
    str     w3, [x0], #4
    subs    x2, x2, #1
    b.ne    .Lcopy64_s
.Lcopy64_done:
    ret
.size a330_copy_dwords_neon, .-a330_copy_dwords_neon

/* void a330_fill_dwords_neon(uint32_t *dst [x0], uint32_t val [w1], size_t dword_count [x2]) */
.global a330_fill_dwords_neon
.type a330_fill_dwords_neon, %function
a330_fill_dwords_neon:
    dup     v0.4s, w1
    cmp     x2, #4
    b.lo    .Lfill64_tail
.Lfill64_vec:
    st1     {v0.4s}, [x0], #16
    sub     x2, x2, #4
    cmp     x2, #4
    b.hs    .Lfill64_vec
.Lfill64_tail:
    cbz     x2, .Lfill64_done
.Lfill64_s:
    str     w1, [x0], #4
    subs    x2, x2, #1
    b.ne    .Lfill64_s
.Lfill64_done:
    ret
.size a330_fill_dwords_neon, .-a330_fill_dwords_neon

/* void a330_rgba8888_to_rgb888_neon(uint8_t *dst [x0], const uint32_t *src [x1], size_t pixel_count [x2]) */
.global a330_rgba8888_to_rgb888_neon
.type a330_rgba8888_to_rgb888_neon, %function
a330_rgba8888_to_rgb888_neon:
    cmp     x2, #8
    b.lo    .Lrgb64_tail
.Lrgb64_vec:
    ld4     {v0.8b, v1.8b, v2.8b, v3.8b}, [x1], #32
    st3     {v0.8b, v1.8b, v2.8b}, [x0], #24
    sub     x2, x2, #8
    cmp     x2, #8
    b.hs    .Lrgb64_vec
.Lrgb64_tail:
    cbz     x2, .Lrgb64_done
.Lrgb64_s:
    ldrb    w3, [x1, #0]
    ldrb    w4, [x1, #1]
    ldrb    w5, [x1, #2]
    add     x1, x1, #4
    strb    w3, [x0, #0]
    strb    w4, [x0, #1]
    strb    w5, [x0, #2]
    add     x0, x0, #3
    subs    x2, x2, #1
    b.ne    .Lrgb64_s
.Lrgb64_done:
    ret
.size a330_rgba8888_to_rgb888_neon, .-a330_rgba8888_to_rgb888_neon

#elif defined(__arm__)

.syntax unified
.arm
.fpu neon
.text
.align 4

/* void a330_copy_dwords_neon(uint32_t *dst [r0], const uint32_t *src [r1], size_t dword_count [r2]) */
.global a330_copy_dwords_neon
.type a330_copy_dwords_neon, %function
a330_copy_dwords_neon:
    cmp     r2, #4
    blo     .Lcopy32_tail
.Lcopy32_vec:
    vld1.32 {q0}, [r1]!
    vst1.32 {q0}, [r0]!
    sub     r2, r2, #4
    cmp     r2, #4
    bhs     .Lcopy32_vec
.Lcopy32_tail:
    cmp     r2, #0
    bxeq    lr
.Lcopy32_s:
    ldr     r3, [r1], #4
    str     r3, [r0], #4
    subs    r2, r2, #1
    bne     .Lcopy32_s
    bx      lr
.size a330_copy_dwords_neon, .-a330_copy_dwords_neon

/* void a330_fill_dwords_neon(uint32_t *dst [r0], uint32_t val [r1], size_t dword_count [r2]) */
.global a330_fill_dwords_neon
.type a330_fill_dwords_neon, %function
a330_fill_dwords_neon:
    vdup.32 q0, r1
    cmp     r2, #4
    blo     .Lfill32_tail
.Lfill32_vec:
    vst1.32 {q0}, [r0]!
    sub     r2, r2, #4
    cmp     r2, #4
    bhs     .Lfill32_vec
.Lfill32_tail:
    cmp     r2, #0
    bxeq    lr
.Lfill32_s:
    str     r1, [r0], #4
    subs    r2, r2, #1
    bne     .Lfill32_s
    bx      lr
.size a330_fill_dwords_neon, .-a330_fill_dwords_neon

/* void a330_rgba8888_to_rgb888_neon(uint8_t *dst [r0], const uint32_t *src [r1], size_t pixel_count [r2]) */
.global a330_rgba8888_to_rgb888_neon
.type a330_rgba8888_to_rgb888_neon, %function
a330_rgba8888_to_rgb888_neon:
    cmp     r2, #8
    blo     .Lrgb32_tail
.Lrgb32_vec:
    vld4.8  {d0, d1, d2, d3}, [r1]!
    vst3.8  {d0, d1, d2}, [r0]!
    sub     r2, r2, #8
    cmp     r2, #8
    bhs     .Lrgb32_vec
.Lrgb32_tail:
    cmp     r2, #0
    bxeq    lr
    push    {r4, lr}
.Lrgb32_s:
    ldrb    r3, [r1, #0]
    ldrb    r4, [r1, #1]
    ldrb    r12, [r1, #2]
    add     r1, r1, #4
    strb    r3, [r0, #0]
    strb    r4, [r0, #1]
    strb    r12, [r0, #2]
    add     r0, r0, #3
    subs    r2, r2, #1
    bne     .Lrgb32_s
    pop     {r4, pc}
.size a330_rgba8888_to_rgb888_neon, .-a330_rgba8888_to_rgb888_neon

#endif

#if defined(__linux__) && defined(__ELF__)
.section .note.GNU-stack,"",%progbits
#endif
