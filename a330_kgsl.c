#include "a330_kgsl.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

static uint32_t page_align_u32(uint32_t v) {
    return (v + 0xfffu) & ~0xfffu;
}

const char *a330_kgsl_backend_name(void) {
#if defined(A330_USE_NEON_ASM) && \
    ((defined(__arm__) && (defined(__ARM_NEON__) || defined(__ARM_NEON))) || defined(__aarch64__))
#ifdef __aarch64__
    return "aarch64-neon-asm";
#else
    return "armv7-neon-asm";
#endif
#else
    return "c99-scalar";
#endif
}

void a330_copy_dwords(uint32_t *dst, const uint32_t *src, size_t dword_count) {
#if defined(A330_USE_NEON_ASM) && \
    ((defined(__arm__) && (defined(__ARM_NEON__) || defined(__ARM_NEON))) || defined(__aarch64__))
    a330_copy_dwords_neon(dst, src, dword_count);
#else
    if (dword_count > 0u) {
        memcpy(dst, src, dword_count * sizeof(uint32_t));
    }
#endif
}

void a330_fill_dwords(uint32_t *dst, uint32_t val, size_t dword_count) {
#if defined(A330_USE_NEON_ASM) && \
    ((defined(__arm__) && (defined(__ARM_NEON__) || defined(__ARM_NEON))) || defined(__aarch64__))
    a330_fill_dwords_neon(dst, val, dword_count);
#else
    for (size_t i = 0; i < dword_count; ++i) {
        dst[i] = val;
    }
#endif
}

void a330_rgba8888_to_rgb888(uint8_t *dst, const uint32_t *src, size_t pixel_count) {
#if defined(A330_USE_NEON_ASM) && \
    ((defined(__arm__) && (defined(__ARM_NEON__) || defined(__ARM_NEON))) || defined(__aarch64__))
    a330_rgba8888_to_rgb888_neon(dst, src, pixel_count);
#else
    for (size_t i = 0; i < pixel_count; ++i) {
        uint32_t p = src[i];
        dst[i * 3u + 0u] = (uint8_t)(p & 0xffu);
        dst[i * 3u + 1u] = (uint8_t)((p >> 8) & 0xffu);
        dst[i * 3u + 2u] = (uint8_t)((p >> 16) & 0xffu);
    }
#endif
}

int a330_get_property(const a330_device_t *dev, uint32_t type, void *buf, uint32_t size) {
    struct a330_kgsl_device_getproperty prop;
    if (!dev || dev->fd < 0 || !buf || size == 0u) return -EINVAL;
    memset(buf, 0, size);
    memset(&prop, 0, sizeof(prop));
    prop.type = type;
    prop.value = (uint32_t)(uintptr_t)buf;
    prop.sizebytes = size;
    if (ioctl(dev->fd, A330_IOCTL_KGSL_DEVICE_GETPROPERTY, &prop) < 0) {
        return -errno;
    }
    return 0;
}

int a330_open(a330_device_t *dev, const char *path) {
    int rc;
    if (!dev) return -EINVAL;
    memset(dev, 0, sizeof(*dev));
    dev->fd = -1;

    if (!path) path = "/dev/kgsl-3d0";
    dev->fd = open(path, O_RDWR);
    if (dev->fd < 0) {
        return -errno;
    }
    (void)fcntl(dev->fd, F_SETFD, FD_CLOEXEC);

    rc = a330_get_property(dev, KGSL_PROP_DEVICE_INFO, &dev->info, sizeof(dev->info));
    if (rc < 0) {
        close(dev->fd);
        dev->fd = -1;
        return rc;
    }

    /* NOTE: Do NOT force a fake GMEM base.
     * On hammerhead with IOMMU enabled the kernel correctly reports GMEM base 0
     * (on-chip GMEM lives at GPU VA 0). Forcing 0x00100000 caused a GPU fault
     * (status C0084001) in the resolve pass.
     */
    printf("[DEBUG] KGSL raw gmem_gpubaseaddr = 0x%08x (mmu_enabled=%u)\n",
           dev->info.gmem_gpubaseaddr, dev->info.mmu_enabled);

    (void)a330_get_property(dev, KGSL_PROP_VERSION, &dev->ver, sizeof(dev->ver));
    if (a330_get_property(dev, KGSL_PROP_UCODE_VERSION, &dev->ucode, sizeof(dev->ucode)) == 0) {
        dev->has_ucode_prop = 1;
    }
    return 0;
}

void a330_close(a330_device_t *dev) {
    if (!dev) return;
    if (dev->fd >= 0) {
        close(dev->fd);
        dev->fd = -1;
    }
}

int a330_ctx_create(const a330_device_t *dev, uint32_t flags, uint32_t *out_ctx_id) {
    struct a330_kgsl_drawctxt_create req;
    if (!dev || dev->fd < 0 || !out_ctx_id) return -EINVAL;
    memset(&req, 0, sizeof(req));
    req.flags = flags | KGSL_CONTEXT_PER_CONTEXT_TS;
    if (ioctl(dev->fd, A330_IOCTL_KGSL_DRAWCTXT_CREATE, &req) < 0) {
        return -errno;
    }
    *out_ctx_id = req.drawctxt_id;
    return 0;
}

int a330_ctx_destroy(const a330_device_t *dev, uint32_t ctx_id) {
    struct a330_kgsl_drawctxt_destroy req;
    if (!dev || dev->fd < 0) return -EINVAL;
    req.drawctxt_id = ctx_id;
    if (ioctl(dev->fd, A330_IOCTL_KGSL_DRAWCTXT_DESTROY, &req) < 0) {
        return -errno;
    }
    return 0;
}

int a330_bo_alloc(const a330_device_t *dev, uint32_t size, uint32_t flags, a330_bo_t *out) {
    struct a330_kgsl_gpumem_alloc_id req;
    void *ptr;
    if (!dev || dev->fd < 0 || !out || size == 0u) return -EINVAL;
    memset(out, 0, sizeof(*out));
    memset(&req, 0, sizeof(req));
    req.flags = flags;
    req.size = page_align_u32(size);
    if (ioctl(dev->fd, A330_IOCTL_KGSL_GPUMEM_ALLOC_ID, &req) < 0) {
        return -errno;
    }

    uint32_t map_len = req.mmapsize ? req.mmapsize : req.size;
    ptr = mmap(NULL, map_len, PROT_READ | PROT_WRITE, MAP_SHARED,
               dev->fd, (off_t)((uint64_t)req.id << 12));
    if (ptr == MAP_FAILED) {
        int err = errno;
        struct a330_kgsl_gpumem_free_id free_req;
        free_req.id = req.id;
        free_req.__pad = 0;
        (void)ioctl(dev->fd, A330_IOCTL_KGSL_GPUMEM_FREE_ID, &free_req);
        return -err;
    }

    out->id = req.id;
    out->gpuaddr = req.gpuaddr;
    out->size = req.size;
    out->mmapsize = map_len;
    out->flags = req.flags;
    out->map = ptr;
    fprintf(stderr, "[DEBUG] alloc: id=%u gpuaddr=0x%08x size=%u mmapsize=%u flags=0x%x\n",
            req.id, req.gpuaddr, req.size, map_len, req.flags);
    return 0;
}

void a330_bo_free(const a330_device_t *dev, a330_bo_t *bo) {
    if (!bo) return;
    if (bo->map && bo->map != MAP_FAILED && bo->mmapsize) {
        munmap(bo->map, bo->mmapsize);
    }
    if (dev && dev->fd >= 0 && bo->id != 0u) {
        struct a330_kgsl_gpumem_free_id free_req;
        free_req.id = bo->id;
        free_req.__pad = 0;
        (void)ioctl(dev->fd, A330_IOCTL_KGSL_GPUMEM_FREE_ID, &free_req);
    }
    memset(bo, 0, sizeof(*bo));
}

int a330_bo_sync(const a330_device_t *dev, const a330_bo_t *bo, uint32_t op) {
    struct a330_kgsl_gpumem_sync_cache req;
    if (!dev || dev->fd < 0 || !bo) return -EINVAL;
    memset(&req, 0, sizeof(req));
    req.gpuaddr = bo->gpuaddr;
    req.id = bo->id;
    req.op = op;
    req.offset = 0u;
    req.length = bo->size;
    if (ioctl(dev->fd, A330_IOCTL_KGSL_GPUMEM_SYNC_CACHE, &req) < 0) {
        return -errno;
    }
    return 0;
}

int a330_submit_ibs(const a330_device_t *dev,
                    uint32_t ctx_id,
                    const a330_ib_desc_t *ibs,
                    uint32_t num_ibs,
                    uint32_t flags,
                    uint32_t *out_timestamp) {
    struct a330_kgsl_ibdesc descs[16];
    struct a330_kgsl_submit_commands cmd;
    uint32_t ts = 0u;
    uint32_t i;

    if (!dev || dev->fd < 0 || !ibs || num_ibs == 0u || num_ibs > 16u) return -EINVAL;

    memset(descs, 0, sizeof(descs));
    for (i = 0u; i < num_ibs; ++i) {
        const a330_bo_t *bo = ibs[i].bo;
        if (!bo || ibs[i].num_dwords == 0u) return -EINVAL;
        if (((uint64_t)ibs[i].offset_dwords + (uint64_t)ibs[i].num_dwords) * 4u > bo->size) return -EINVAL;

        descs[i].gpuaddr = bo->gpuaddr + ibs[i].offset_dwords * 4u;
        descs[i].hostptr = (uint32_t)(uintptr_t)((const uint8_t *)bo->map + ibs[i].offset_dwords * 4u);
        descs[i].sizedwords = ibs[i].num_dwords;
        descs[i].ctrl = ibs[i].ctrl;
    }

    memset(&cmd, 0, sizeof(cmd));
    cmd.context_id = ctx_id;
    cmd.flags = flags;
    cmd.cmdlist = (uint32_t)(uintptr_t)descs;
    cmd.numcmds = num_ibs;

    fprintf(stderr, "[DEBUG] submit: ctx=%u num_ibs=%u\n", ctx_id, num_ibs);
    for (i = 0u; i < num_ibs; ++i) {
        fprintf(stderr, "[DEBUG]   ib[%u]: gpuaddr=0x%08x hostptr=0x%08x dw=%u ctrl=0x%x\n",
                i, descs[i].gpuaddr, descs[i].hostptr,
                descs[i].sizedwords, descs[i].ctrl);
    }
    if (out_timestamp) ts = *out_timestamp;
    cmd.timestamp = ts;

    if (ioctl(dev->fd, A330_IOCTL_KGSL_SUBMIT_COMMANDS, &cmd) == 0) {
        if (out_timestamp) *out_timestamp = cmd.timestamp;
        return 0;
    }

    if (errno == ENOTTY || errno == EINVAL) {
        struct a330_kgsl_ringbuffer_issueibcmds rb;
        memset(&rb, 0, sizeof(rb));
        rb.drawctxt_id = ctx_id;
        rb.ibdesc_addr = (uint32_t)(uintptr_t)descs;
        rb.numibs = num_ibs;
        rb.timestamp = ts;
        rb.flags = flags;
        if (ioctl(dev->fd, A330_IOCTL_KGSL_RINGBUFFER_ISSUEIBCMDS, &rb) == 0) {
            if (out_timestamp) *out_timestamp = rb.timestamp;
            return 0;
        }
    }
    return -errno;
}

int a330_submit_ib(const a330_device_t *dev,
                   uint32_t ctx_id,
                   const a330_bo_t *ib_bo,
                   uint32_t offset_dwords,
                   uint32_t num_dwords,
                   uint32_t flags,
                   uint32_t *out_timestamp) {
    a330_ib_desc_t ib;
    ib.bo = ib_bo;
    ib.offset_dwords = offset_dwords;
    ib.num_dwords = num_dwords;
    ib.ctrl = 0u;
    return a330_submit_ibs(dev, ctx_id, &ib, 1u, flags, out_timestamp);
}

int a330_wait_timestamp(const a330_device_t *dev, uint32_t ctx_id, uint32_t timestamp, uint32_t timeout_ms) {
    struct a330_kgsl_waittimestamp_ctxtid req;
    if (!dev || dev->fd < 0) return -EINVAL;
    req.context_id = ctx_id;
    req.timestamp = timestamp;
    req.timeout = timeout_ms;
    if (ioctl(dev->fd, A330_IOCTL_KGSL_DEVICE_WAITTIMESTAMP_CTXTID, &req) < 0) {
        return -errno;
    }
    return 0;
}

int a330_read_timestamp(const a330_device_t *dev, uint32_t ctx_id, uint32_t type, uint32_t *out_ts) {
    struct a330_kgsl_readtimestamp_ctxtid req;
    if (!dev || dev->fd < 0 || !out_ts) return -EINVAL;
    memset(&req, 0, sizeof(req));
    req.context_id = ctx_id;
    req.type = type;
    if (ioctl(dev->fd, A330_IOCTL_KGSL_CMDSTREAM_READTIMESTAMP_CTXTID, &req) < 0) {
        return -errno;
    }
    *out_ts = req.timestamp;
    return 0;
}

void a330_cs_emit_reg(a330_cmdstream_t *cs, uint16_t reg, uint32_t val) {
    (void)a330_cs_emit(cs, PM4_TYPE0_PKT(reg, 1u));
    (void)a330_cs_emit(cs, val);
}

void a330_cs_emit_regs(a330_cmdstream_t *cs, uint16_t base_reg, const uint32_t *vals, uint32_t count) {
    if (!vals || count == 0u) return;
    (void)a330_cs_emit(cs, PM4_TYPE0_PKT(base_reg, count));
    for (uint32_t i = 0; i < count; ++i) {
        (void)a330_cs_emit(cs, vals[i]);
    }
}

void a330_cs_emit_nop(a330_cmdstream_t *cs, uint32_t payload_dwords) {
    if (payload_dwords == 0u) payload_dwords = 1u;
    (void)a330_cs_emit(cs, PM4_TYPE3_PKT(CP_NOP, payload_dwords));
    for (uint32_t i = 0; i < payload_dwords; ++i) {
        (void)a330_cs_emit(cs, 0u);
    }
}

void a330_cs_emit_wait_idle(a330_cmdstream_t *cs) {
    /* Verified in a330_pm4.fw @ 0x02b: pops 1 dummy dword via MEQ_DROP */
    (void)a330_cs_emit(cs, PM4_TYPE3_PKT(CP_WAIT_FOR_IDLE, 1u));
    (void)a330_cs_emit(cs, 0u);
}

void a330_cs_emit_wait_me(a330_cmdstream_t *cs) {
    /* Verified in a330_pm4.fw @ 0x02e: pops 1 dummy dword via MEQ_DROP */
    (void)a330_cs_emit(cs, PM4_TYPE3_PKT(CP_WAIT_FOR_ME, 1u));
    (void)a330_cs_emit(cs, 0u);
}

void a330_cs_emit_mem_write(a330_cmdstream_t *cs, uint32_t gpuaddr, const uint32_t *data, uint32_t count) {
    if (!data || count == 0u) return;
    /* Verified in a330_pm4.fw @ 0x14b..0x14e: 1st word -> 0x60d ADDR, rest -> 0x860e DATA */
    (void)a330_cs_emit(cs, PM4_TYPE3_PKT(CP_MEM_WRITE, 1u + count));
    (void)a330_cs_emit(cs, gpuaddr);
    for (uint32_t i = 0; i < count; ++i) {
        (void)a330_cs_emit(cs, data[i]);
    }
}

void a330_cs_emit_event_write(a330_cmdstream_t *cs, uint32_t event) {
    (void)a330_cs_emit(cs, PM4_TYPE3_PKT(CP_EVENT_WRITE, 1u));
    (void)a330_cs_emit(cs, event);
}
