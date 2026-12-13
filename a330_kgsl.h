#ifndef A330_KGSL_H
#define A330_KGSL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Open-source Adreno 330 (A3xx) KGSL 3.4 & PM4 userspace library for Replicant.
 * ABI verified against Nexus 5 (hammerhead, kernel 3.4.0, libgsl.so).
 */

/* --- KGSL 3.4 ARM32 IOCTL numbers (verified from /vendor/lib/libgsl.so) --- */
#define KGSL_IOC_TYPE 0x09u

#define A330_IOCTL_KGSL_DEVICE_GETPROPERTY            0xc00c0902u
#define A330_IOCTL_KGSL_DEVICE_WAITTIMESTAMP          0x40080906u
#define A330_IOCTL_KGSL_DEVICE_WAITTIMESTAMP_CTXTID   0x400c0907u
#define A330_IOCTL_KGSL_RINGBUFFER_ISSUEIBCMDS        0xc0140910u
#define A330_IOCTL_KGSL_CMDSTREAM_READTIMESTAMP       0xc0080911u
#define A330_IOCTL_KGSL_DRAWCTXT_CREATE               0xc0080913u
#define A330_IOCTL_KGSL_DRAWCTXT_DESTROY              0x40040914u
#define A330_IOCTL_KGSL_CMDSTREAM_READTIMESTAMP_CTXTID 0xc00c0916u
#define A330_IOCTL_KGSL_GPUMEM_ALLOC_ID               0xc01c0934u
#define A330_IOCTL_KGSL_GPUMEM_FREE_ID                0xc0080935u
#define A330_IOCTL_KGSL_GPUMEM_GET_INFO               0xc0280936u
#define A330_IOCTL_KGSL_GPUMEM_SYNC_CACHE             0x40140937u
#define A330_IOCTL_KGSL_SUBMIT_COMMANDS               0xc02c093du

/* Device properties */
#define KGSL_PROP_DEVICE_INFO     1u
#define KGSL_PROP_DEVICE_SHADOW   2u
#define KGSL_PROP_SHMEM           3u
#define KGSL_PROP_SHMEM_APERTURES 4u
#define KGSL_PROP_MMU_ENABLE      6u
#define KGSL_PROP_INTERRUPT_WAITS 7u
#define KGSL_PROP_VERSION         8u
#define KGSL_PROP_UCODE_VERSION   13u

/* Timestamp types */
#define KGSL_TIMESTAMP_CONSUMED 1u
#define KGSL_TIMESTAMP_RETIRED  2u
#define KGSL_TIMESTAMP_QUEUED   3u

/* Context create flags (verified from hammerhead 3.4.0 kernel binary) */
#define KGSL_CONTEXT_SAVE_GMEM       0x00000001u
#define KGSL_CONTEXT_NO_GMEM_ALLOC   0x00000002u
#define KGSL_CONTEXT_SUBMIT_IB_LIST  0x00000010u
#define KGSL_CONTEXT_CTX_SWITCH      0x00000020u
#define KGSL_CONTEXT_PREAMBLE        0x00000010u
#define KGSL_CONTEXT_TRASH_STATE     0x00000020u
#define KGSL_CONTEXT_PER_CONTEXT_TS  0x00000040u
#define KGSL_CONTEXT_USER_GENERATED_TS 0x00000080u
#define KGSL_CONTEXT_TYPE_GL         0x00100000u

/* Submit / IB flags */
#define KGSL_CMD_FLAGS_NONE          0x00000000u
#define KGSL_CMD_FLAGS_PMODE         0x00000001u
#define KGSL_CMD_FLAGS_NO_TS_CMP     0x00000002u

/* Memory allocation & cache sync flags */
#define KGSL_MEMFLAGS_GPUREADONLY    0x01000000u
#define KGSL_CACHEMODE_WRITECOMBINE  0x04000000u
#define KGSL_CACHEMODE_UNCACHED      0x00000000u
#define KGSL_CACHEMODE_WRITEBACK     0x0c000000u
#define KGSL_MEMFLAGS_USE_CPU_MAP    0x10000000u

#define KGSL_GPUMEM_CACHE_CLEAN      0x00000001u
#define KGSL_GPUMEM_CACHE_TO_GPU     0x00000001u
#define KGSL_GPUMEM_CACHE_INV        0x00000002u
#define KGSL_GPUMEM_CACHE_FROM_GPU   0x00000002u
#define KGSL_GPUMEM_CACHE_FLUSH      0x00000003u

/* --- Exact 32-bit kernel ABI structures --- */
struct a330_kgsl_devinfo {
    uint32_t device_id;
    uint32_t chip_id;
    uint32_t mmu_enabled;
    uint32_t gmem_gpubaseaddr;
    uint32_t gpu_id;
    uint32_t gmem_sizebytes;
};

struct a330_kgsl_version {
    uint32_t drv_major;
    uint32_t drv_minor;
    uint32_t dev_major;
    uint32_t dev_minor;
};

struct a330_kgsl_ucode_version {
    uint32_t pfp;
    uint32_t pm4;
};

struct a330_kgsl_device_getproperty {
    uint32_t type;
    uint32_t value;
    uint32_t sizebytes;
};

struct a330_kgsl_drawctxt_create {
    uint32_t flags;
    uint32_t drawctxt_id;
};

struct a330_kgsl_drawctxt_destroy {
    uint32_t drawctxt_id;
};

struct a330_kgsl_gpumem_alloc_id {
    uint32_t id;
    uint32_t flags;
    uint32_t size;
    uint32_t mmapsize;
    uint32_t gpuaddr;
    uint32_t __pad[2];
};

struct a330_kgsl_gpumem_free_id {
    uint32_t id;
    uint32_t __pad;
};

struct a330_kgsl_gpumem_sync_cache {
    uint32_t gpuaddr;
    uint32_t id;
    uint32_t op;
    uint32_t offset;
    uint32_t length;
};

struct a330_kgsl_ibdesc {
    uint32_t gpuaddr;
    uint32_t hostptr;
    uint32_t sizedwords;
    uint32_t ctrl;
};

struct a330_kgsl_submit_commands {
    uint32_t context_id;
    uint32_t flags;
    uint32_t cmdlist;
    uint32_t numcmds;
    uint32_t synclist;
    uint32_t numsyncs;
    uint32_t timestamp;
    uint32_t __pad[4];
};

struct a330_kgsl_ringbuffer_issueibcmds {
    uint32_t drawctxt_id;
    uint32_t ibdesc_addr;
    uint32_t numibs;
    uint32_t timestamp;
    uint32_t flags;
};

struct a330_kgsl_waittimestamp_ctxtid {
    uint32_t context_id;
    uint32_t timestamp;
    uint32_t timeout;
};

struct a330_kgsl_readtimestamp_ctxtid {
    uint32_t context_id;
    uint32_t type;
    uint32_t timestamp;
};

/* --- High-level wrapper types --- */
typedef struct a330_device {
    int fd;
    struct a330_kgsl_devinfo info;
    struct a330_kgsl_version ver;
    struct a330_kgsl_ucode_version ucode;
    int has_ucode_prop;
} a330_device_t;

typedef struct a330_bo {
    uint32_t id;
    uint32_t gpuaddr;
    uint32_t size;
    uint32_t mmapsize;
    uint32_t flags;
    void *map;
} a330_bo_t;

typedef struct a330_cmdstream {
    uint32_t *words;
    size_t cap_dwords;
    size_t len_dwords;
} a330_cmdstream_t;

/* --- PM4 packet encoding helpers (verified against a330_pfp.fw & a330_pm4.fw) --- */
#define PM4_TYPE0_PKT(reg, count) \
    ((0u << 30) | ((((uint32_t)(count) - 1u) & 0x3fffu) << 16) | ((uint32_t)(reg) & 0x7fffu))
#define PM4_TYPE0_ONE_SHOT(reg) \
    (PM4_TYPE0_PKT((reg), 1u) | (1u << 15))
#define PM4_TYPE3_PKT(opcode, count) \
    ((3u << 30) | ((((uint32_t)(count) - 1u) & 0x3fffu) << 16) | (((uint32_t)(opcode) & 0xffu) << 8))

/* Verified CP Type-3 opcodes from a330_pfp.fw & a330_pm4.fw jump tables */
enum a330_cp_opcode {
    CP_NOP                 = 0x10,
    CP_WAIT_FOR_ME         = 0x13,
    CP_REG_RMW             = 0x21,
    CP_DRAW_INDX           = 0x22,
    CP_WAIT_FOR_IDLE       = 0x26,
    CP_SET_CONSTANT        = 0x2d,
    CP_LOAD_STATE          = 0x30,
    CP_DRAW_INDX_2         = 0x36,
    CP_INDIRECT_BUFFER_PFD = 0x37,
    CP_INVALIDATE_STATE    = 0x3b,
    CP_WAIT_REG_MEM        = 0x3c,
    CP_MEM_WRITE           = 0x3d,
    CP_REG_TO_MEM          = 0x3e,
    CP_INDIRECT_BUFFER_PFE = 0x3f,
    CP_EVENT_WRITE         = 0x46,
    CP_ME_INIT             = 0x48,
    CP_SET_BIN_DATA        = 0x2f,
    CP_SET_PROTECTED_MODE  = 0x5f,
};

/* --- KGSL API --- */
int a330_open(a330_device_t *dev, const char *path);
void a330_close(a330_device_t *dev);
int a330_get_property(const a330_device_t *dev, uint32_t type, void *buf, uint32_t size);

int a330_ctx_create(const a330_device_t *dev, uint32_t flags, uint32_t *out_ctx_id);
int a330_ctx_destroy(const a330_device_t *dev, uint32_t ctx_id);

int a330_bo_alloc(const a330_device_t *dev, uint32_t size, uint32_t flags, a330_bo_t *out);
void a330_bo_free(const a330_device_t *dev, a330_bo_t *bo);
int a330_bo_sync(const a330_device_t *dev, const a330_bo_t *bo, uint32_t op);

typedef struct {
    const a330_bo_t *bo;
    uint32_t offset_dwords;
    uint32_t num_dwords;
    uint32_t ctrl;
} a330_ib_desc_t;

int a330_submit_ibs(const a330_device_t *dev,
                    uint32_t ctx_id,
                    const a330_ib_desc_t *ibs,
                    uint32_t num_ibs,
                    uint32_t flags,
                    uint32_t *out_timestamp);

int a330_submit_ib(const a330_device_t *dev,
                   uint32_t ctx_id,
                   const a330_bo_t *ib_bo,
                   uint32_t offset_dwords,
                   uint32_t num_dwords,
                   uint32_t flags,
                   uint32_t *out_timestamp);
int a330_wait_timestamp(const a330_device_t *dev, uint32_t ctx_id, uint32_t timestamp, uint32_t timeout_ms);
int a330_read_timestamp(const a330_device_t *dev, uint32_t ctx_id, uint32_t type, uint32_t *out_ts);

/* --- Command stream builders --- */
static inline void a330_cs_init(a330_cmdstream_t *cs, void *buf, size_t cap_bytes) {
    cs->words = (uint32_t *)buf;
    cs->cap_dwords = cap_bytes / 4u;
    cs->len_dwords = 0u;
}

static inline int a330_cs_emit(a330_cmdstream_t *cs, uint32_t word) {
    if (cs->len_dwords >= cs->cap_dwords) return -1;
    cs->words[cs->len_dwords++] = word;
    return 0;
}

void a330_cs_emit_reg(a330_cmdstream_t *cs, uint16_t reg, uint32_t val);
void a330_cs_emit_regs(a330_cmdstream_t *cs, uint16_t base_reg, const uint32_t *vals, uint32_t count);
void a330_cs_emit_nop(a330_cmdstream_t *cs, uint32_t payload_dwords);
void a330_cs_emit_wait_idle(a330_cmdstream_t *cs);
void a330_cs_emit_wait_me(a330_cmdstream_t *cs);
void a330_cs_emit_mem_write(a330_cmdstream_t *cs, uint32_t gpuaddr, const uint32_t *data, uint32_t count);
void a330_cs_emit_event_write(a330_cmdstream_t *cs, uint32_t event);

/* --- Hardware 3D / RB render pipeline (a330_render.c) --- */
int a330_render_hw_clear_resolve(const a330_device_t *dev,
                                 uint32_t ctx_id,
                                 uint32_t width,
                                 uint32_t height,
                                 uint32_t clear_rgba);

int a330_render_hw_triangle(const a330_device_t *dev,
                            uint32_t ctx_id,
                            uint32_t width,
                            uint32_t height,
                            const char *ppm_path);

int a330_write_ppm(const char *path,
                   const uint32_t *rgba_pixels,
                   uint32_t width,
                   uint32_t height);

/* --- Optional NEON ASM fast kernels --- */
#if defined(A330_USE_NEON_ASM) && \
    ((defined(__arm__) && (defined(__ARM_NEON__) || defined(__ARM_NEON))) || defined(__aarch64__))
void a330_copy_dwords_neon(uint32_t *dst, const uint32_t *src, size_t dword_count);
void a330_fill_dwords_neon(uint32_t *dst, uint32_t val, size_t dword_count);
void a330_rgba8888_to_rgb888_neon(uint8_t *dst, const uint32_t *src, size_t pixel_count);
#endif

void a330_copy_dwords(uint32_t *dst, const uint32_t *src, size_t dword_count);
void a330_fill_dwords(uint32_t *dst, uint32_t val, size_t dword_count);
void a330_rgba8888_to_rgb888(uint8_t *dst, const uint32_t *src, size_t pixel_count);
const char *a330_kgsl_backend_name(void);

#ifdef __cplusplus
}
#endif

#endif /* A330_KGSL_H */
