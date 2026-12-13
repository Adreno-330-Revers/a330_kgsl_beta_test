#include "a330_kgsl.h"
#include "a330_reg.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t f32_to_u32(float f) {
    uint32_t u = 0;
    memcpy(&u, &f, sizeof(u));
    return u;
}

static void emit_invalidate_state(a330_cmdstream_t *cs, uint32_t mask) {
    (void)a330_cs_emit(cs, PM4_TYPE3_PKT(CP_INVALIDATE_STATE, 1u));
    (void)a330_cs_emit(cs, mask);
}

static void emit_load_state_direct(a330_cmdstream_t *cs,
                                   uint32_t size_units,
                                   uint32_t block_id,
                                   uint32_t state_type,
                                   const a330_qgpu_insn_t *insns,
                                   uint32_t num_insns) {
    uint32_t total_insns = size_units * 4u;
    uint32_t i;

    if (size_units == 0u) return;
    (void)a330_cs_emit(cs, PM4_TYPE3_PKT(CP_LOAD_STATE, 2u + total_insns * 2u));
    (void)a330_cs_emit(cs, a330_load_state_w1(size_units, block_id, HLSQ_DIRECT, 0u));
    (void)a330_cs_emit(cs, a330_load_state_w2(state_type, 0u));
    for (i = 0u; i < total_insns; ++i) {
        if (insns && i < num_insns) {
            (void)a330_cs_emit(cs, insns[i].lo);
            (void)a330_cs_emit(cs, insns[i].hi);
        } else {
            (void)a330_cs_emit(cs, 0u);
            (void)a330_cs_emit(cs, 0u);
        }
    }
}

static void emit_sp_wa_before_draw(a330_cmdstream_t *cs,
                                     uint32_t vs_ctrl0,
                                     uint32_t fs_ctrl0) {
    a330_cs_emit_wait_idle(cs);
    a330_cs_emit_reg(cs, REG_SP_VS_CTRL_REG0, 0x00000400u);
    a330_cs_emit_reg(cs, REG_SP_FS_CTRL_REG0, 0x00000400u);
    a330_cs_emit_reg(cs, REG_SP_VS_PVT_MEM_SIZE_REG, 0x00008000u);
    a330_cs_emit_reg(cs, REG_SP_FS_PVT_MEM_SIZE_REG, 0x00008000u);
    a330_cs_emit_reg(cs, REG_SP_VS_CTRL_REG0, vs_ctrl0);
    a330_cs_emit_reg(cs, REG_SP_FS_CTRL_REG0, fs_ctrl0);
    a330_cs_emit_reg(cs, REG_SP_VS_PVT_MEM_SIZE_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_PVT_MEM_SIZE_REG, 0x00000000u);
}

static void emit_draw_indx(a330_cmdstream_t *cs,
                           uint32_t viz_info,
                           uint32_t initiator,
                           uint32_t num_indices) {
    (void)a330_cs_emit(cs, PM4_TYPE3_PKT(CP_DRAW_INDX, 3u));
    (void)a330_cs_emit(cs, viz_info);
    (void)a330_cs_emit(cs, initiator);
    (void)a330_cs_emit(cs, num_indices);
}

static void emit_common_preamble(a330_cmdstream_t *cs) {
    static const uint32_t init_0454[4] = { 1u, 0u, 1u, 0u };

    emit_invalidate_state(cs, 0x00007fffu);

    /* Core pipeline safe defaults (verified in oxili_init_hw / a3xx.xml) */
    a330_cs_emit_regs(cs, 0x0454u, init_0454, 4u);
    a330_cs_emit_reg(cs, REG_UCHE_CACHE_INVALIDATE0_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_UCHE_CACHE_INVALIDATE1_REG, 0x90000000u);
    a330_cs_emit_reg(cs, REG_UCHE_MODE_CONTROL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_MODE_CONTROL, 0x00000007u);
    a330_cs_emit_reg(cs, REG_TPL1_TP_MODE_CONTROL, 0x00000003u);
    a330_cs_emit_reg(cs, REG_HLSQ_TIMEOUT_THRESHOLD_0, 0x00000000u);

    /* GRAS defaults */
    a330_cs_emit_reg(cs, REG_GRAS_DEBUG_ECO, 0x00000000u);
    a330_cs_emit_reg(cs, REG_GRAS_TSE_DEBUG_ECO, 0x00000000u);
    a330_cs_emit_reg(cs, REG_GRAS_SU_POINT_MINMAX, 0xffc00010u);
    a330_cs_emit_reg(cs, REG_GRAS_SU_POINT_SIZE, 0x00000008u);
    a330_cs_emit_reg(cs, REG_GRAS_SU_POLY_OFFSET_SCALE, 0x00000000u);
    a330_cs_emit_reg(cs, REG_GRAS_SU_POLY_OFFSET_OFFSET, 0x00000000u);
    a330_cs_emit_reg(cs, REG_GRAS_SU_MODE_CONTROL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_GRAS_CL_GB_CLIP_ADJ, 0x00000000u);

    /* PC & RB defaults */
    a330_cs_emit_reg(cs, REG_PC_VSTREAM_CONTROL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_PC_VERTEX_REUSE_BLOCK_CNTL, 0x0000000bu);
    a330_cs_emit_reg(cs, REG_PC_PRIM_VTX_CNTL, 0x02000240u);
    a330_cs_emit_reg(cs, REG_PC_RESTART_INDEX, 0xffffffffu);

    a330_cs_emit_reg(cs, REG_RB_MSAA_CONTROL, 0xffff0400u);
    a330_cs_emit_reg(cs, REG_RB_ALPHA_REF, 0x00000000u);
    a330_cs_emit_reg(cs, REG_RB_DEPTH_CONTROL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_RB_STENCIL_CONTROL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_RB_WINDOW_OFFSET, 0x00000000u);

    /* VFD / HLSQ / SP defaults + private mem workaround */
    a330_cs_emit_reg(cs, REG_VFD_VS_THREADING_THRESHOLD, 0x0000000fu);
    a330_cs_emit_reg(cs, REG_HLSQ_CONST_VSPRESV_RANGE_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_HLSQ_CONST_FSPRESV_RANGE_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_SP_CTRL_REG, 0x00500000u);
    a330_cs_emit_reg(cs, REG_SP_VS_PVT_MEM_PARAM_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_VS_PVT_MEM_ADDR_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_VS_PVT_MEM_SIZE_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_PVT_MEM_PARAM_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_PVT_MEM_ADDR_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_PVT_MEM_SIZE_REG, 0x00000000u);
}

static void emit_viewport_scissor(a330_cmdstream_t *cs, uint32_t width, uint32_t height, uint32_t clip_cntl) {
    uint32_t br = ((width - 1u) & 0x1fffu) | (((height - 1u) & 0x1fffu) << 16);

    a330_cs_emit_reg(cs, REG_GRAS_CL_CLIP_CNTL, clip_cntl);
    a330_cs_emit_reg(cs, REG_GRAS_SC_SCREEN_SCISSOR_TL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_GRAS_SC_SCREEN_SCISSOR_BR, br);
    a330_cs_emit_reg(cs, REG_GRAS_SC_WINDOW_SCISSOR_TL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_GRAS_SC_WINDOW_SCISSOR_BR, br);

    uint32_t vport[6] = {
        f32_to_u32(0.5f * (float)width),
        f32_to_u32(0.5f * (float)width),
        f32_to_u32(0.5f * (float)height),
        f32_to_u32(-0.5f * (float)height),
        f32_to_u32(0.0f),
        f32_to_u32(1.0f),
    };
    a330_cs_emit_regs(cs, REG_GRAS_CL_VPORT_XOFFSET_0, vport, 6u);
}

/* Precompiled passthrough VS matching libGLESv2_adreno.so @ 0xe6414 */
static void build_passthrough_vs(a330_qgpu_insn_t *out, uint32_t *out_insns) {
    out[0].lo = 0x00000003u; out[0].hi = 0x30201003u; /* mov r0.w, r0.w (ss) */
    out[1].lo = 0x00000002u; out[1].hi = 0x20200002u; /* mov r0.z, r0.z */
    out[2].lo = 0x00000001u; out[2].hi = 0x20200001u; /* mov r0.y, r0.y */
    out[3].lo = 0x00000000u; out[3].hi = 0x20200000u; /* mov r0.x, r0.x */
    out[4] = qgpu_end();
    *out_insns = 5u;
}

static void build_dummy_fs(a330_qgpu_insn_t *out, uint32_t *out_insns) {
    out[0] = qgpu_nop(0u);
    out[1] = qgpu_end();
    *out_insns = 2u;
}

/* VS for 3D triangle: passes position (r0.xyzw) and color (r1.xyzw) */
static void build_tri_vs(a330_qgpu_insn_t *out, uint32_t *out_insns) {
    /* First instruction carries (ss) bit for VFD GPR synchronization */
    out[0].lo = 0x00000007u; out[0].hi = 0x30201007u; /* mov r1.w, r1.w (ss) */
    out[1].lo = 0x00000006u; out[1].hi = 0x20200006u; /* mov r1.z, r1.z */
    out[2].lo = 0x00000005u; out[2].hi = 0x20200005u; /* mov r1.y, r1.y */
    out[3].lo = 0x00000004u; out[3].hi = 0x20200004u; /* mov r1.x, r1.x */
    out[4].lo = 0x00000003u; out[4].hi = 0x20200003u; /* mov r0.w, r0.w */
    out[5].lo = 0x00000002u; out[5].hi = 0x20200002u; /* mov r0.z, r0.z */
    out[6].lo = 0x00000001u; out[6].hi = 0x20200001u; /* mov r0.y, r0.y */
    out[7].lo = 0x00000000u; out[7].hi = 0x20200000u; /* mov r0.x, r0.x */
    out[8] = qgpu_end();
    *out_insns = 9u;
}

/* FS for 3D triangle: interpolates varying 0 (RGBA) via bary.f into r1.xyzw */
static void build_tri_fs(a330_qgpu_insn_t *out, uint32_t *out_insns) {
    out[0] = qgpu_bary_f(QGPU_REG(1, 0), 0u, QGPU_REG(0, 0), 0u, 0u);
    out[1] = qgpu_bary_f(QGPU_REG(1, 1), 1u, QGPU_REG(0, 0), 0u, 0u);
    out[2] = qgpu_bary_f(QGPU_REG(1, 2), 2u, QGPU_REG(0, 0), 0u, 0u);
    out[3] = qgpu_bary_f(QGPU_REG(1, 3), 3u, QGPU_REG(0, 0), 1u, 0u); /* ei = 1 on last bary.f */
    out[4] = qgpu_nop(5u);
    out[5] = qgpu_end();
    *out_insns = 6u;
}

static void emit_resolve_pass(a330_cmdstream_t *cs,
                              uint32_t gmem_base,
                              uint32_t dest_gpuaddr,
                              uint32_t width,
                              uint32_t height,
                              const a330_qgpu_insn_t *vs_code,
                              uint32_t vs_insns,
                              const a330_qgpu_insn_t *fs_code,
                              uint32_t fs_insns,
                              uint32_t rect_vbo_gpuaddr,
                              int clear_en,
                              uint32_t clear_rgba) {
    uint32_t pitch = width * 4u;
    uint32_t vs_units = (vs_insns * 8u + 31u) / 32u;
    uint32_t fs_units = (fs_insns * 8u + 31u) / 32u;
    uint32_t vs_ctrl0 = (vs_units << 24) | (1u << 21) | (1u << 10) | (1u << 1);
    uint32_t fs_ctrl0 = (fs_units << 24) | (1u << 21) | (1u << 20) | (1u << 18) | (1u << 4) | (1u << 1);

    /* Match oxili_generate_resolve_cmd (0xa5c22): CLIP_DISABLE cleared */
    emit_viewport_scissor(cs, width, height, 0x00000000u);

    a330_cs_emit_reg(cs, REG_RB_MODE_CONTROL,
                     RB_MODE_MARB_CACHE_SPLIT | RB_MODE_RESOLVE_PASS | RB_MODE_GPR_MODE_LINEAR);
    a330_cs_emit_reg(cs, REG_RB_RENDER_CONTROL,
                     RB_RENDER_DISABLE_COLOR_PIPE | RB_RENDER_BIN_WIDTH(width));
    a330_cs_emit_reg(cs, REG_RB_MSAA_CONTROL, 0xffff0400u);
    a330_cs_emit_reg(cs, REG_RB_ALPHA_REF, 0x00000000u);
    a330_cs_emit_reg(cs, REG_GRAS_SC_CONTROL, 0x00000020u);
    a330_cs_emit_reg(cs, REG_GRAS_SU_MODE_CONTROL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_RB_DEPTH_CONTROL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_RB_STENCIL_CONTROL, 0x00000000u);
    a330_cs_emit_reg(cs, REG_PC_PRIM_VTX_CNTL, 0x02000240u);

    a330_cs_emit_reg(cs, REG_RB_MRT_CONTROL_0, 0x0f001c08u);
    a330_cs_emit_reg(cs, REG_RB_MRT_BUF_INFO_0,
                     a330_rb_mrt_buf_info(RB_R8G8B8A8_UNORM, RB_TILE_4X2, 0u, pitch));
    // a330_cs_emit_reg(cs, REG_RB_MRT_BUF_BASE_0, a330_rb_mrt_buf_base(gmem_base));
    a330_cs_emit_reg(cs, REG_RB_MRT_BLEND_CONTROL_0, 0x20010001u);

    uint32_t copy_ctrl = (clear_en ? (RB_COPY_CLEAR | RB_COPY_CLEAR_MASK(0xfu)) : RB_COPY_RESOLVE) |
                         RB_COPY_GMEM_BASE(gmem_base);
    if (clear_en) {
        a330_cs_emit_reg(cs, REG_RB_CLEAR_COLOR_DW0, clear_rgba);
        a330_cs_emit_reg(cs, REG_RB_CLEAR_COLOR_DW1, 0u);
        a330_cs_emit_reg(cs, REG_RB_CLEAR_COLOR_DW2, 0u);
        a330_cs_emit_reg(cs, REG_RB_CLEAR_COLOR_DW3, 0u);
    }
    a330_cs_emit_reg(cs, REG_RB_COPY_CONTROL, copy_ctrl);
    a330_cs_emit_reg(cs, REG_RB_COPY_DEST_BASE, a330_rb_mrt_buf_base(dest_gpuaddr));
    a330_cs_emit_reg(cs, REG_RB_COPY_DEST_PITCH, pitch >> 5);
    a330_cs_emit_reg(cs, REG_RB_COPY_DEST_INFO,
                     RB_COPY_DEST_TILE(RB_TILE_LINEAR) |
                     RB_COPY_DEST_FMT(RB_R8G8B8A8_UNORM) |
                     RB_COPY_DEST_SWAP(0u) |
                     RB_COPY_DEST_WRITEMASK(0xfu));

    /* HLSQ & SP for passthrough VS + dummy FS (loaded directly via CP_LOAD_STATE) */
    a330_cs_emit_reg(cs, REG_HLSQ_CONTROL_0_REG, 0x24000250u);
    a330_cs_emit_reg(cs, REG_HLSQ_CONTROL_1_REG, 0x00000100u);
    a330_cs_emit_reg(cs, REG_HLSQ_CONTROL_2_REG, 0x7c000000u);
    a330_cs_emit_reg(cs, REG_HLSQ_CONTROL_3_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_HLSQ_VS_CONTROL_REG, (vs_units << 24));
    a330_cs_emit_reg(cs, REG_HLSQ_FS_CONTROL_REG, (fs_units << 24));

    a330_cs_emit_reg(cs, REG_SP_VS_CTRL_REG0, vs_ctrl0);
    a330_cs_emit_reg(cs, REG_SP_VS_CTRL_REG1, (4u << 24)); /* INITIALOUTSTANDING = 4 */
    a330_cs_emit_reg(cs, REG_SP_VS_PARAM_REG, (0xfcu << 8) | 0x00u); /* POS=r0.x, PSIZE=unused(0xfc), TOTALVSOUTVAR=0 */
    a330_cs_emit_reg(cs, REG_SP_VS_OUT_REG_0, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_VS_VPC_DST_REG_0, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_VS_OBJ_OFFSET_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_VS_OBJ_START_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_VS_LENGTH_REG, vs_units);

    a330_cs_emit_reg(cs, REG_SP_FS_CTRL_REG0, fs_ctrl0);
    a330_cs_emit_reg(cs, REG_SP_FS_CTRL_REG1, (0x3fu << 24));
    a330_cs_emit_reg(cs, REG_SP_FS_OBJ_OFFSET_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_OBJ_START_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_FLAT_SHAD_MODE_REG_0, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_FLAT_SHAD_MODE_REG_1, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_OUTPUT_REG, 0x00000000u);
    a330_cs_emit_reg(cs, REG_SP_FS_MRT_REG_0, 0x00000100u);
    a330_cs_emit_reg(cs, REG_SP_FS_IMAGE_OUTPUT_REG_0, RB_R8G8B8A8_UNORM);
    a330_cs_emit_reg(cs, REG_SP_FS_LENGTH_REG, fs_units);

    a330_cs_emit_reg(cs, REG_VPC_ATTR, (1u << 28) | (1u << 12));
    a330_cs_emit_reg(cs, REG_VPC_PACK, 0x00000000u);
    a330_cs_emit_reg(cs, REG_VPC_VARYING_INTERP_MODE_0, 0x00000000u);
    a330_cs_emit_reg(cs, REG_VPC_VARYING_PS_REPL_MODE_0, 0x00000000u);

    emit_load_state_direct(cs, vs_units, HLSQ_BLOCK_ID_SP_VS, 0u, vs_code, vs_insns);
    a330_cs_emit_wait_idle(cs);
    emit_load_state_direct(cs, fs_units, HLSQ_BLOCK_ID_SP_FS, 0u, fs_code, fs_insns);
    a330_cs_emit_wait_idle(cs);

    /* VFD matching a3xx.xml & oxili_calc_vfd_regs_clear_resolve: vec2 float32 (8 bytes) -> r0.xy (z=0, w=1 via CONSTFILL) */
    a330_cs_emit_reg(cs, REG_VFD_CONTROL_0, a330_vfd_control_0(4u, 2u, 1u, 1u));
    a330_cs_emit_reg(cs, REG_VFD_CONTROL_1, 0xfcfc0001u);
    a330_cs_emit_reg(cs, REG_VFD_INDEX_MIN, 0x00000000u);
    a330_cs_emit_reg(cs, REG_VFD_INDEX_MAX, 0x00000002u);
    a330_cs_emit_reg(cs, REG_VFD_INSTANCEID_OFFSET, 0x00000000u);
    a330_cs_emit_reg(cs, REG_VFD_INDEX_OFFSET, 0x00000000u);

    /* VFD_FETCH_INSTR_0_0: size=7 (8 bytes - 1), stride=8, steprate=1 (bits 31:24) */
    a330_cs_emit_reg(cs, REG_VFD_FETCH_INSTR_0_0, 0x01000000u | (8u << 7) | 7u);
    a330_cs_emit_reg(cs, REG_VFD_FETCH_INSTR_1_0, rect_vbo_gpuaddr);

    a330_cs_emit_reg(cs, REG_VFD_DECODE_INSTR_0,
                     a330_vfd_decode_instr(0xfu, 1u, VFMT_32_32_FLOAT, QGPU_REG(0, 0),
                                           0u, 0u, 8u, 1u, 0u));

    emit_sp_wa_before_draw(cs, vs_ctrl0, fs_ctrl0);
    emit_draw_indx(cs, 0u, a330_draw_initiator(DI_PT_RECTLIST, DI_SRC_SEL_AUTO_INDEX), 2u);
}

int a330_write_ppm(const char *path,
                   const uint32_t *rgba_pixels,
                   uint32_t width,
                   uint32_t height) {
    if (!path || !rgba_pixels || width == 0u || height == 0u) return -EINVAL;
    size_t count = (size_t)width * (size_t)height;
    uint8_t *rgb = (uint8_t *)malloc(count * 3u);
    if (!rgb) return -ENOMEM;

    a330_rgba8888_to_rgb888(rgb, rgba_pixels, count);

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        int err = -errno;
        free(rgb);
        return err;
    }
    fprintf(fp, "P6\n%u %u\n255\n", width, height);
    size_t wrote = fwrite(rgb, 1u, count * 3u, fp);
    fclose(fp);
    free(rgb);
    return (wrote == count * 3u) ? 0 : -EIO;
}

int a330_render_hw_clear_resolve(const a330_device_t *dev,
                                 uint32_t ctx_id,
                                 uint32_t width,
                                 uint32_t height,
                                 uint32_t clear_rgba) {
    a330_bo_t ib_bo, vbo_bo, vs_bo, fs_bo, scratch_bo, fb_bo;
    a330_cmdstream_t cs;
    uint32_t ts = 0u;
    uint32_t fb_bytes = width * height * 4u;
    int rc;

    if (!dev || dev->fd < 0 || width == 0u || height == 0u || (width & 31u) != 0u) {
        return -EINVAL;
    }

    memset(&ib_bo, 0, sizeof(ib_bo));
    memset(&vbo_bo, 0, sizeof(vbo_bo));
    memset(&vs_bo, 0, sizeof(vs_bo));
    memset(&fs_bo, 0, sizeof(fs_bo));
    memset(&scratch_bo, 0, sizeof(scratch_bo));
    memset(&fb_bo, 0, sizeof(fb_bo));

    if ((rc = a330_bo_alloc(dev, 8192u, KGSL_CACHEMODE_WRITECOMBINE, &ib_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &vbo_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &vs_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &fs_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, fb_bytes, KGSL_CACHEMODE_WRITECOMBINE, &scratch_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, fb_bytes, KGSL_CACHEMODE_WRITECOMBINE, &fb_bo)) < 0) {
        goto cleanup;
    }

    /* Poison destination framebuffer before GPU runs */
    a330_fill_dwords((uint32_t *)fb_bo.map, 0xdeadbeefu, fb_bytes / 4u);
    a330_fill_dwords((uint32_t *)scratch_bo.map, 0xbadc0de0u, fb_bytes / 4u);
    (void)a330_bo_sync(dev, &fb_bo, KGSL_GPUMEM_CACHE_FLUSH);
    (void)a330_bo_sync(dev, &scratch_bo, KGSL_GPUMEM_CACHE_FLUSH);

    static const float rect_verts[4] = { -1.0f, 1.0f, 1.0f, -1.0f };
    memcpy(vbo_bo.map, rect_verts, sizeof(rect_verts));
    (void)a330_bo_sync(dev, &vbo_bo, KGSL_GPUMEM_CACHE_TO_GPU);

    uint32_t vs_insns = 0u, fs_insns = 0u;
    build_passthrough_vs((a330_qgpu_insn_t *)vs_bo.map, &vs_insns);
    build_dummy_fs((a330_qgpu_insn_t *)fs_bo.map, &fs_insns);
    (void)a330_bo_sync(dev, &vs_bo, KGSL_GPUMEM_CACHE_TO_GPU);
    (void)a330_bo_sync(dev, &fs_bo, KGSL_GPUMEM_CACHE_TO_GPU);

    a330_cs_init(&cs, ib_bo.map, ib_bo.size);
    printf("[DEBUG] GMEM BASE: 0x%08x\n", dev->info.gmem_gpubaseaddr);
    /* IB 0: preamble (skipped by KGSL when drawctxt is already active) */
    emit_common_preamble(&cs);
    a330_cs_emit_wait_idle(&cs);
    uint32_t pre_dwords = (uint32_t)cs.len_dwords;

    /* IB 1: ensure preamble is applied even after non-3D Test 1, then Clear+Resolve */
    emit_common_preamble(&cs);

    /* Pass 1: Clear GMEM via hardware RB_COPY_CLEAR */
    emit_resolve_pass(&cs, dev->info.gmem_gpubaseaddr, scratch_bo.gpuaddr,
                      width, height, (const a330_qgpu_insn_t *)vs_bo.map, vs_insns,
                      (const a330_qgpu_insn_t *)fs_bo.map, fs_insns, vbo_bo.gpuaddr,
                      1, clear_rgba);
    a330_cs_emit_wait_idle(&cs);

    /* Pass 2: Pure resolve of GMEM -> fb_bo (no clear flag, proves GMEM holds pixels) */
    emit_resolve_pass(&cs, dev->info.gmem_gpubaseaddr, fb_bo.gpuaddr,
                      width, height, (const a330_qgpu_insn_t *)vs_bo.map, vs_insns,
                      (const a330_qgpu_insn_t *)fs_bo.map, fs_insns, vbo_bo.gpuaddr,
                      0, 0u);
    a330_cs_emit_wait_idle(&cs);
    (void)a330_bo_sync(dev, &ib_bo, KGSL_GPUMEM_CACHE_TO_GPU);

    a330_ib_desc_t ibs[2];
    ibs[0].bo = &ib_bo;
    ibs[0].offset_dwords = 0u;
    ibs[0].num_dwords = pre_dwords;
    ibs[0].ctrl = 0u;
    ibs[1].bo = &ib_bo;
    ibs[1].offset_dwords = pre_dwords;
    ibs[1].num_dwords = (uint32_t)cs.len_dwords - pre_dwords;
    ibs[1].ctrl = 0u;

    rc = a330_submit_ibs(dev, ctx_id, ibs, 2u, KGSL_CMD_FLAGS_NONE, &ts);
    if (rc < 0) goto cleanup;

    rc = a330_wait_timestamp(dev, ctx_id, ts, 3000u);
    if (rc < 0) goto cleanup;

    (void)a330_bo_sync(dev, &fb_bo, KGSL_GPUMEM_CACHE_FROM_GPU);
    (void)a330_bo_sync(dev, &scratch_bo, KGSL_GPUMEM_CACHE_FROM_GPU);

    const uint32_t *px = (const uint32_t *)fb_bo.map;
    const uint32_t *spx = (const uint32_t *)scratch_bo.map;
    uint32_t total = width * height;
    uint32_t match = 0u, poison = 0u;
    for (uint32_t i = 0; i < total; ++i) {
        if (px[i] == clear_rgba) match++;
        else if (px[i] == 0xdeadbeefu) poison++;
    }
    printf("[+] HW Clear+Resolve (%ux%u): exp=0x%08x fb0=0x%08x scr0=0x%08x match=%u/%u poison=%u\n",
           width, height, clear_rgba, px[0], spx[0], match, total, poison);

    rc = (match == total && poison == 0u) ? 0 : -EFAULT;

cleanup:
    a330_bo_free(dev, &fb_bo);
    a330_bo_free(dev, &scratch_bo);
    a330_bo_free(dev, &fs_bo);
    a330_bo_free(dev, &vs_bo);
    a330_bo_free(dev, &vbo_bo);
    a330_bo_free(dev, &ib_bo);
    return rc;
}

int a330_render_hw_triangle(const a330_device_t *dev,
                            uint32_t ctx_id,
                            uint32_t width,
                            uint32_t height,
                            const char *ppm_path) {
    a330_bo_t ib_bo, vbo_bo, tri_vs_bo, tri_fs_bo, rsv_vs_bo, rsv_fs_bo, scratch_bo, fb_bo;
    a330_cmdstream_t cs;
    uint32_t ts = 0u;
    uint32_t fb_bytes = width * height * 4u;
    uint32_t pitch = width * 4u;
    int rc;

    if (!dev || dev->fd < 0 || width == 0u || height == 0u || (width & 31u) != 0u) {
        return -EINVAL;
    }

    memset(&ib_bo, 0, sizeof(ib_bo));
    memset(&vbo_bo, 0, sizeof(vbo_bo));
    memset(&tri_vs_bo, 0, sizeof(tri_vs_bo));
    memset(&tri_fs_bo, 0, sizeof(tri_fs_bo));
    memset(&rsv_vs_bo, 0, sizeof(rsv_vs_bo));
    memset(&rsv_fs_bo, 0, sizeof(rsv_fs_bo));
    memset(&scratch_bo, 0, sizeof(scratch_bo));
    memset(&fb_bo, 0, sizeof(fb_bo));

    if ((rc = a330_bo_alloc(dev, 16384u, KGSL_CACHEMODE_WRITECOMBINE, &ib_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &vbo_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &tri_vs_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &tri_fs_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &rsv_vs_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, 4096u, KGSL_CACHEMODE_WRITECOMBINE, &rsv_fs_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, fb_bytes, KGSL_CACHEMODE_WRITECOMBINE, &scratch_bo)) < 0 ||
        (rc = a330_bo_alloc(dev, fb_bytes, KGSL_CACHEMODE_WRITECOMBINE, &fb_bo)) < 0) {
        goto cleanup;
    }

    a330_fill_dwords((uint32_t *)fb_bo.map, 0xdeadbeefu, fb_bytes / 4u);
    a330_fill_dwords((uint32_t *)scratch_bo.map, 0xbadc0de0u, fb_bytes / 4u);
    (void)a330_bo_sync(dev, &fb_bo, KGSL_GPUMEM_CACHE_FLUSH);
    (void)a330_bo_sync(dev, &scratch_bo, KGSL_GPUMEM_CACHE_FLUSH);

    /* VBO layout:
     *   +0x000: 3 vertices x 8 floats (pos.xyzw + col.rgba) = 96 bytes
     *   +0x100: rectlist 2 vertices x 2 floats = 16 bytes
     */
    struct tri_vtx {
        float x, y, z, w;
        float r, g, b, a;
    };
    static const struct tri_vtx tri[3] = {
        { -0.75f, -0.75f, 0.0f, 1.0f,   1.0f, 0.05f, 0.05f, 1.0f }, /* Bottom-left: Red */
        {  0.75f, -0.75f, 0.0f, 1.0f,   0.05f, 1.0f, 0.05f, 1.0f }, /* Bottom-right: Green */
        {  0.00f,  0.75f, 0.0f, 1.0f,   0.05f, 0.2f, 1.0f, 1.0f }, /* Top-center: Blue */
    };
    static const float rect_verts[4] = { -1.0f, 1.0f, 1.0f, -1.0f };
    memcpy((uint8_t *)vbo_bo.map + 0x000u, tri, sizeof(tri));
    memcpy((uint8_t *)vbo_bo.map + 0x100u, rect_verts, sizeof(rect_verts));
    (void)a330_bo_sync(dev, &vbo_bo, KGSL_GPUMEM_CACHE_TO_GPU);

    uint32_t tri_vs_insns = 0u, tri_fs_insns = 0u, rsv_vs_insns = 0u, rsv_fs_insns = 0u;
    build_tri_vs((a330_qgpu_insn_t *)tri_vs_bo.map, &tri_vs_insns);
    build_tri_fs((a330_qgpu_insn_t *)tri_fs_bo.map, &tri_fs_insns);
    build_passthrough_vs((a330_qgpu_insn_t *)rsv_vs_bo.map, &rsv_vs_insns);
    build_dummy_fs((a330_qgpu_insn_t *)rsv_fs_bo.map, &rsv_fs_insns);
    (void)a330_bo_sync(dev, &tri_vs_bo, KGSL_GPUMEM_CACHE_TO_GPU);
    (void)a330_bo_sync(dev, &tri_fs_bo, KGSL_GPUMEM_CACHE_TO_GPU);
    (void)a330_bo_sync(dev, &rsv_vs_bo, KGSL_GPUMEM_CACHE_TO_GPU);
    (void)a330_bo_sync(dev, &rsv_fs_bo, KGSL_GPUMEM_CACHE_TO_GPU);

    const uint32_t bg_rgba = 0xff301810u; /* Dark navy (R=0x10, G=0x18, B=0x30, A=0xff) */
    uint32_t tri_vs_units = (tri_vs_insns * 8u + 31u) / 32u;
    uint32_t tri_fs_units = (tri_fs_insns * 8u + 31u) / 32u;
    uint32_t tri_vs_ctrl0 = (tri_vs_units << 24) | (1u << 21) | (2u << 10) | (1u << 1);
    uint32_t tri_fs_ctrl0 = (tri_fs_units << 24) | (1u << 21) | (1u << 20) | (1u << 18) | (2u << 10) | (1u << 1);

    a330_cs_init(&cs, ib_bo.map, ib_bo.size);
    printf("[DEBUG] GMEM BASE: 0x%08x\n", dev->info.gmem_gpubaseaddr);
    /* IB 0: preamble (skipped by KGSL when drawctxt is already active) */
    emit_common_preamble(&cs);
    a330_cs_emit_wait_idle(&cs);
    uint32_t pre_dwords = (uint32_t)cs.len_dwords;

    /* IB 1: ensure preamble is applied, clear GMEM, draw triangle, resolve to fb_bo */
    emit_common_preamble(&cs);

    /* Step 1: Clear GMEM to dark navy background */
    emit_resolve_pass(&cs, dev->info.gmem_gpubaseaddr, scratch_bo.gpuaddr,
                      width, height, (const a330_qgpu_insn_t *)rsv_vs_bo.map, rsv_vs_insns,
                      (const a330_qgpu_insn_t *)rsv_fs_bo.map, rsv_fs_insns, vbo_bo.gpuaddr + 0x100u,
                      1, bg_rgba);
    a330_cs_emit_wait_idle(&cs);

    /* Step 2: Configure 3D render pass into GMEM and draw RGB triangle */
    emit_viewport_scissor(&cs, width, height, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_RB_MODE_CONTROL,
                     RB_MODE_MARB_CACHE_SPLIT | RB_MODE_RENDER_PASS | RB_MODE_GPR_MODE_LINEAR);
    a330_cs_emit_reg(&cs, REG_RB_RENDER_CONTROL,
                     RB_RENDER_ALPHA_TEST_FUNC(7u) | RB_RENDER_BIN_WIDTH(width));
    a330_cs_emit_reg(&cs, REG_RB_MSAA_CONTROL, 0xffff0400u);
    a330_cs_emit_reg(&cs, REG_RB_ALPHA_REF, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_GRAS_SC_CONTROL, GRAS_SC_RENDER_PASS);
    a330_cs_emit_reg(&cs, REG_GRAS_SU_MODE_CONTROL, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_RB_DEPTH_CONTROL, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_RB_STENCIL_CONTROL, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_PC_PRIM_VTX_CNTL, 0x02000240u | 4u); /* STRIDE_IN_VPC = 4 */

    a330_cs_emit_reg(&cs, REG_RB_MRT_CONTROL_0, RB_MRT_ROP_COPY | RB_MRT_COMPONENT_EN(0xfu));
    a330_cs_emit_reg(&cs, REG_RB_MRT_BUF_INFO_0,
                     a330_rb_mrt_buf_info(RB_R8G8B8A8_UNORM, RB_TILE_4X2, 0u, pitch));
    a330_cs_emit_reg(&cs, REG_RB_MRT_BUF_BASE_0, a330_rb_mrt_buf_base(dev->info.gmem_gpubaseaddr));
    a330_cs_emit_reg(&cs, REG_RB_MRT_BLEND_CONTROL_0, 0x20010001u);

    /* HLSQ + SP + VPC for 1 vec4 varying (r1.xyzw) */
    a330_cs_emit_reg(&cs, REG_HLSQ_CONTROL_0_REG, 0x24000250u);
    a330_cs_emit_reg(&cs, REG_HLSQ_CONTROL_1_REG, 0x00000100u); /* VSSUPERTHREADENABLE */
    a330_cs_emit_reg(&cs, REG_HLSQ_CONTROL_2_REG, 0x7c000000u);
    a330_cs_emit_reg(&cs, REG_HLSQ_CONTROL_3_REG, 0x00000000u); /* BARY ij_reg = r0.x */
    a330_cs_emit_reg(&cs, REG_HLSQ_VS_CONTROL_REG, (tri_vs_units << 24));
    a330_cs_emit_reg(&cs, REG_HLSQ_FS_CONTROL_REG, (tri_fs_units << 24));

    a330_cs_emit_reg(&cs, REG_SP_VS_CTRL_REG0, tri_vs_ctrl0);
    a330_cs_emit_reg(&cs, REG_SP_VS_CTRL_REG1, (8u << 24)); /* INITIALOUTSTANDING = 8 (2 vec4) */
    a330_cs_emit_reg(&cs, REG_SP_VS_PARAM_REG, (1u << 20) | (0xfcu << 8) | 0x00u); /* POS=r0.x, PSIZE=unused, TOTALVSOUTVAR=1 */
    a330_cs_emit_reg(&cs, REG_SP_VS_OUT_REG_0, (4u << 0) | (0xfu << 9)); /* REGID0=r1.x(4), COMPMASK0=0xf([12:9]) */
    a330_cs_emit_reg(&cs, REG_SP_VS_VPC_DST_REG_0, 8u); /* OUTLOC0 = 8 (first varying slot after pos/psize) */
    a330_cs_emit_reg(&cs, REG_SP_VS_OBJ_OFFSET_REG, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_SP_VS_OBJ_START_REG, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_SP_VS_LENGTH_REG, tri_vs_units);

    a330_cs_emit_reg(&cs, REG_SP_FS_CTRL_REG0, tri_fs_ctrl0);
    a330_cs_emit_reg(&cs, REG_SP_FS_CTRL_REG1, (0x3fu << 24) | (4u << 20)); /* HALFPRECVAROFFSET=0x3f, INITIALOUTSTANDING=4 */
    a330_cs_emit_reg(&cs, REG_SP_FS_OBJ_OFFSET_REG, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_SP_FS_OBJ_START_REG, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_SP_FS_FLAT_SHAD_MODE_REG_0, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_SP_FS_FLAT_SHAD_MODE_REG_1, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_SP_FS_OUTPUT_REG, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_SP_FS_MRT_REG_0, QGPU_REG(1, 0)); /* REGID=r1.x(4), full float */
    a330_cs_emit_reg(&cs, REG_SP_FS_IMAGE_OUTPUT_REG_0, RB_R8G8B8A8_UNORM);
    a330_cs_emit_reg(&cs, REG_SP_FS_LENGTH_REG, tri_fs_units);

    /* VPC: 4 scalar varying components at loc 8..11 (slot 0..3) */
    a330_cs_emit_reg(&cs, REG_VPC_ATTR, (1u << 28) | (1u << 12) | 4u);
    a330_cs_emit_reg(&cs, REG_VPC_PACK, (4u << 16) | (4u << 8));
    a330_cs_emit_reg(&cs, REG_VPC_VARYING_INTERP_MODE_0, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_VPC_VARYING_PS_REPL_MODE_0, 0x00000000u);

    emit_load_state_direct(&cs, tri_vs_units, HLSQ_BLOCK_ID_SP_VS, 0u,
                           (const a330_qgpu_insn_t *)tri_vs_bo.map, tri_vs_insns);
    a330_cs_emit_wait_idle(&cs);
    emit_load_state_direct(&cs, tri_fs_units, HLSQ_BLOCK_ID_SP_FS, 0u,
                           (const a330_qgpu_insn_t *)tri_fs_bo.map, tri_fs_insns);
    a330_cs_emit_wait_idle(&cs);

    /* VFD: 1 vertex buffer (stride 32), 2 attributes (pos=16B -> r0, col=16B -> r1) */
    a330_cs_emit_reg(&cs, REG_VFD_CONTROL_0, a330_vfd_control_0(8u, 2u, 2u, 1u));
    a330_cs_emit_reg(&cs, REG_VFD_CONTROL_1, 0xfcfc0002u);
    a330_cs_emit_reg(&cs, REG_VFD_INDEX_MIN, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_VFD_INDEX_MAX, 0x00000003u);
    a330_cs_emit_reg(&cs, REG_VFD_INSTANCEID_OFFSET, 0x00000000u);
    a330_cs_emit_reg(&cs, REG_VFD_INDEX_OFFSET, 0x00000000u);

    a330_cs_emit_reg(&cs, REG_VFD_FETCH_INSTR_0_0, 0x01000000u | (32u << 7) | 31u);
    a330_cs_emit_reg(&cs, REG_VFD_FETCH_INSTR_1_0, vbo_bo.gpuaddr);

    a330_cs_emit_reg(&cs, REG_VFD_DECODE_INSTR_0,
                     a330_vfd_decode_instr(0xfu, 0u, VFMT_32_32_32_32_FLOAT, QGPU_REG(0, 0),
                                           0u, 0u, 16u, 1u, 1u));
    a330_cs_emit_reg(&cs, REG_VFD_DECODE_INSTR_1,
                     a330_vfd_decode_instr(0xfu, 0u, VFMT_32_32_32_32_FLOAT, QGPU_REG(1, 0),
                                           0u, 0u, 16u, 1u, 0u));

    emit_sp_wa_before_draw(&cs, tri_vs_ctrl0, tri_fs_ctrl0);
    emit_draw_indx(&cs, 0u, a330_draw_initiator(DI_PT_TRILIST, DI_SRC_SEL_AUTO_INDEX), 3u);
    a330_cs_emit_wait_idle(&cs);

    /* Step 3: Resolve GMEM -> fb_bo (SYSMEM) */
    emit_resolve_pass(&cs, dev->info.gmem_gpubaseaddr, fb_bo.gpuaddr,
                      width, height, (const a330_qgpu_insn_t *)rsv_vs_bo.map, rsv_vs_insns,
                      (const a330_qgpu_insn_t *)rsv_fs_bo.map, rsv_fs_insns, vbo_bo.gpuaddr + 0x100u,
                      0, 0u);
    a330_cs_emit_wait_idle(&cs);
    (void)a330_bo_sync(dev, &ib_bo, KGSL_GPUMEM_CACHE_TO_GPU);

    a330_ib_desc_t ibs[2];
    ibs[0].bo = &ib_bo;
    ibs[0].offset_dwords = 0u;
    ibs[0].num_dwords = pre_dwords;
    ibs[0].ctrl = 0u;
    ibs[1].bo = &ib_bo;
    ibs[1].offset_dwords = pre_dwords;
    ibs[1].num_dwords = (uint32_t)cs.len_dwords - pre_dwords;
    ibs[1].ctrl = 0u;

    rc = a330_submit_ibs(dev, ctx_id, ibs, 2u, KGSL_CMD_FLAGS_NONE, &ts);
    if (rc < 0) goto cleanup;

    rc = a330_wait_timestamp(dev, ctx_id, ts, 3000u);
    if (rc < 0) goto cleanup;

    (void)a330_bo_sync(dev, &fb_bo, KGSL_GPUMEM_CACHE_FROM_GPU);

    const uint32_t *px = (const uint32_t *)fb_bo.map;
    uint32_t total = width * height;
    uint32_t bg_cnt = 0u, tri_cnt = 0u, poison = 0u;
    for (uint32_t i = 0; i < total; ++i) {
        if (px[i] == bg_rgba) bg_cnt++;
        else if (px[i] == 0xdeadbeefu) poison++;
        else tri_cnt++;
    }
    uint32_t center_px = px[(height / 2u) * width + (width / 2u)];
    printf("[+] HW 3D Triangle (%ux%u): bg=%u tri=%u poison=%u corner=0x%08x center=0x%08x\n",
           width, height, bg_cnt, tri_cnt, poison, px[0], center_px);

    if (ppm_path) {
        int wrc = a330_write_ppm(ppm_path, px, width, height);
        printf("[+] Wrote PPM %s (rc=%d)\n", ppm_path, wrc);
    }

    rc = (poison == 0u && bg_cnt > 1000u && tri_cnt > 1000u && center_px != bg_rgba) ? 0 : -EFAULT;

cleanup:
    a330_bo_free(dev, &fb_bo);
    a330_bo_free(dev, &scratch_bo);
    a330_bo_free(dev, &rsv_fs_bo);
    a330_bo_free(dev, &rsv_vs_bo);
    a330_bo_free(dev, &tri_fs_bo);
    a330_bo_free(dev, &tri_vs_bo);
    a330_bo_free(dev, &vbo_bo);
    a330_bo_free(dev, &ib_bo);
    return rc;
}
