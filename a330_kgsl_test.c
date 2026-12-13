#include "a330_kgsl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef A330_STATIC_COMPAT
#include "a330_linux34_compat.h"
#endif

static void print_chip_id(uint32_t chip_id) {
    uint32_t core  = (chip_id >> 24) & 0xffu;
    uint32_t major = (chip_id >> 16) & 0xffu;
    uint32_t minor = (chip_id >> 8) & 0xffu;
    uint32_t patch = chip_id & 0xffu;
    printf("chip_id       : 0x%08x (Adreno A%u%u%u rev %u)\n",
           chip_id, core, major, minor, patch);
}

static int run_unit_test(void) {
    uint32_t rgba[16];
    uint8_t rgb[16 * 3];
    for (uint32_t i = 0; i < 16u; ++i) {
        rgba[i] = 0xff000000u | ((i * 15u) << 16) | ((i * 7u) << 8) | (i * 11u);
    }
    a330_rgba8888_to_rgb888(rgb, rgba, 16u);
    for (uint32_t i = 0; i < 16u; ++i) {
        uint8_t r = (uint8_t)(rgba[i] & 0xffu);
        uint8_t g = (uint8_t)((rgba[i] >> 8) & 0xffu);
        uint8_t b = (uint8_t)((rgba[i] >> 16) & 0xffu);
        if (rgb[i * 3u + 0u] != r || rgb[i * 3u + 1u] != g || rgb[i * 3u + 2u] != b) {
            fprintf(stderr, "[-] NEON/Scalar RGBA->RGB mismatch at %u\n", i);
            return 1;
        }
    }
    printf("[+] Unit RGBA8888->RGB888 (%s) PASSED!\n", a330_kgsl_backend_name());
    return 0;
}

static int test_cp_mem_write(const a330_device_t *dev, uint32_t ctx_id) {
    a330_bo_t ib_bo, data_bo;
    a330_cmdstream_t cs;
    uint32_t ts = 0u, retired_ts = 0u;
    int rc;

    if ((rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &ib_bo)) < 0) {
        fprintf(stderr, "[-] alloc ib_bo failed: %d (%s)\n", rc, strerror(-rc));
        return 1;
    }
    if ((rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &data_bo)) < 0) {
        fprintf(stderr, "[-] alloc data_bo failed: %d (%s)\n", rc, strerror(-rc));
        a330_bo_free(dev, &ib_bo);
        return 1;
    }

    printf("[+] ib_bo   : id=%u gpuaddr=0x%08x size=%u map=%p\n",
           ib_bo.id, ib_bo.gpuaddr, ib_bo.size, ib_bo.map);
    printf("[+] data_bo : id=%u gpuaddr=0x%08x size=%u map=%p\n",
           data_bo.id, data_bo.gpuaddr, data_bo.size, data_bo.map);

    volatile uint32_t *out = (volatile uint32_t *)data_bo.map;
    a330_fill_dwords((uint32_t *)data_bo.map, 0x11111111u, 16u);
    (void)a330_bo_sync(dev, &data_bo, KGSL_GPUMEM_CACHE_FLUSH);

    static const uint32_t sentinel[4] = {
        0x1337c0deu, 0xa330beefu, 0xcafebabeu, 0x42424242u
    };

    {
        uint32_t pre_dwords;
        a330_ib_desc_t ibs[2];

        a330_cs_init(&cs, ib_bo.map, ib_bo.size);
        /* IB 0: minimal preamble (skipped on active context under KGSL_CONTEXT_PREAMBLE) */
        a330_cs_emit_nop(&cs, 1u);
        pre_dwords = (uint32_t)cs.len_dwords;
        /* IB 1: actual CP_MEM_WRITE payload */
        a330_cs_emit_nop(&cs, 1u);
        a330_cs_emit_mem_write(&cs, data_bo.gpuaddr, sentinel, 4u);
        a330_cs_emit_wait_idle(&cs);
        (void)a330_bo_sync(dev, &ib_bo, KGSL_GPUMEM_CACHE_TO_GPU);

        ibs[0].bo = &ib_bo;
        ibs[0].offset_dwords = 0u;
        ibs[0].num_dwords = pre_dwords;
        ibs[0].ctrl = 0u;
        ibs[1].bo = &ib_bo;
        ibs[1].offset_dwords = pre_dwords;
        ibs[1].num_dwords = (uint32_t)cs.len_dwords - pre_dwords;
        ibs[1].ctrl = 0u;

        rc = a330_submit_ibs(dev, ctx_id, ibs, 2u, KGSL_CMD_FLAGS_NONE, &ts);
    }
    if (rc < 0) {
        fprintf(stderr, "[-] a330_submit_ib failed: %d (%s)\n", rc, strerror(-rc));
        a330_bo_free(dev, &data_bo);
        a330_bo_free(dev, &ib_bo);
        return 1;
    }

    rc = a330_wait_timestamp(dev, ctx_id, ts, 2000u);
    if (rc < 0) {
        fprintf(stderr, "[-] a330_wait_timestamp failed: %d (%s)\n", rc, strerror(-rc));
        a330_bo_free(dev, &data_bo);
        a330_bo_free(dev, &ib_bo);
        return 1;
    }

    (void)a330_read_timestamp(dev, ctx_id, KGSL_TIMESTAMP_RETIRED, &retired_ts);
    (void)a330_bo_sync(dev, &data_bo, KGSL_GPUMEM_CACHE_FROM_GPU);

    printf("[+] Test 1 CP_MEM_WRITE ts=%u (retired=%u): %08x %08x %08x %08x (tail=%08x)\n",
           ts, retired_ts, out[0], out[1], out[2], out[3], out[4]);

    int pass = (out[0] == sentinel[0] && out[1] == sentinel[1] &&
                out[2] == sentinel[2] && out[3] == sentinel[3] &&
                out[4] == 0x11111111u);
    printf("[%s] Test 1 (CP_MEM_WRITE) %s\n", pass ? "+" : "-", pass ? "PASSED" : "FAILED");

    a330_bo_free(dev, &data_bo);
    a330_bo_free(dev, &ib_bo);
    return pass ? 0 : 1;
}

int main(int argc, char **argv) {
    a330_device_t dev;
    uint32_t ctx_id = 0u;
    const char *ppm_path = "/data/local/tmp/a330_tri.ppm";
    int rc;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--unit") == 0) {
            return run_unit_test();
        } else if (strcmp(argv[i], "--ppm") == 0 && i + 1 < argc) {
            ppm_path = argv[++i];
        }
    }

    printf("=== Adreno 330 KGSL Hardware Verification (%s) ===\n",
           a330_kgsl_backend_name());

    if (run_unit_test() != 0) return 1;

    rc = a330_open(&dev, "/dev/kgsl-3d0");
    if (rc < 0) {
        fprintf(stderr, "[-] a330_open failed: %d (%s)\n", rc, strerror(-rc));
        return 1;
    }

    printf("device_id     : %u\n", dev.info.device_id);
    print_chip_id(dev.info.chip_id);
    printf("gpu_id        : %u\n", dev.info.gpu_id);
    printf("mmu_enabled   : %u\n", dev.info.mmu_enabled);
    printf("gmem_base     : 0x%08x\n", dev.info.gmem_gpubaseaddr);
    printf("gmem_size     : %u bytes (%u KiB)\n",
           dev.info.gmem_sizebytes, dev.info.gmem_sizebytes / 1024u);
    printf("kgsl_version  : drv=%u.%u dev=%u.%u\n",
           dev.ver.drv_major, dev.ver.drv_minor, dev.ver.dev_major, dev.ver.dev_minor);
    if (dev.has_ucode_prop) {
        printf("ucode_version : PFP=0x%08x PM4=0x%08x\n", dev.ucode.pfp, dev.ucode.pm4);
    }

    rc = a330_ctx_create(&dev,
                         KGSL_CONTEXT_NO_GMEM_ALLOC |
                         KGSL_CONTEXT_PREAMBLE |
                         KGSL_CONTEXT_TRASH_STATE |
                         KGSL_CONTEXT_TYPE_GL,
                         &ctx_id);
    if (rc < 0) {
        fprintf(stderr, "[-] a330_ctx_create failed: %d (%s)\n", rc, strerror(-rc));
        a330_close(&dev);
        return 1;
    }
    printf("[+] Created drawctxt_id = %u\n", ctx_id);

    int fail = 0;
    fail |= test_cp_mem_write(&dev, ctx_id);

    rc = a330_render_hw_clear_resolve(&dev, ctx_id, 256u, 256u, 0xffcc5511u);
    printf("[%s] Test 2 (HW GMEM Clear+Resolve) %s (rc=%d)\n",
           rc == 0 ? "+" : "-", rc == 0 ? "PASSED" : "FAILED", rc);
    if (rc != 0) fail |= 2;

    rc = a330_render_hw_triangle(&dev, ctx_id, 256u, 256u, ppm_path);
    printf("[%s] Test 3 (HW 3D RGB Triangle + QGPU Shaders) %s (rc=%d)\n",
           rc == 0 ? "+" : "-", rc == 0 ? "PASSED" : "FAILED", rc);
    if (rc != 0) fail |= 4;

    a330_ctx_destroy(&dev, ctx_id);
    a330_close(&dev);
    return fail ? 2 : 0;
}
