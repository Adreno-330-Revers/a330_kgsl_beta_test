#ifndef A330_REG_H
#define A330_REG_H

#include <stdint.h>

/*
 * Open-source Adreno 330 (A3xx / Oxili, chip_id 0x03030001) hardware registers,
 * CP/PM4 descriptors, and QGPU shader instruction encoders.
 * Cross-verified against Linux msm a3xx.xml / adreno_pm4.xml, a330_pfp.fw,
 * a330_pm4.fw, and Nexus 5 stock libGLESv2_adreno.so.
 */

// Hardware register addresses (dword-addressed 16-bit offsets)
enum a330_reg {
    // SP / RB / context workarounds initialized in oxili_init_hw
    REG_RB_GMEM_BASE_ADDR               = 0x0cc0,

    // VSC (Visibility Stream Compressor) / Context misc
    REG_VSC_BIN_SIZE                    = 0x0c01,
    REG_VSC_SIZE_ADDRESS                = 0x0c02,
    REG_VSC_PIPE_CONFIG_0               = 0x0c06,
    REG_VSC_PIPE_DATA_ADDRESS_0         = 0x0c07,
    REG_VSC_PIPE_DATA_LENGTH_0          = 0x0c08,

    REG_GRAS_DEBUG_ECO                  = 0x0c3d,
    REG_GRAS_TSE_DEBUG_ECO              = 0x0c81,
    REG_UCHE_MODE_CONTROL               = 0x0e43,
    REG_UCHE_CACHE_INVALIDATE0_REG      = 0x0ea0,
    REG_UCHE_CACHE_INVALIDATE1_REG      = 0x0ea1,
    REG_SP_MODE_CONTROL                 = 0x0ea6,
    REG_TPL1_TP_MODE_CONTROL            = 0x0ee0,
    REG_HLSQ_TIMEOUT_THRESHOLD_0        = 0x0f03,

    /* GRAS (Geometry Rasterizer) */
    REG_GRAS_CL_CLIP_CNTL               = 0x2040,
    REG_GRAS_CL_GB_CLIP_ADJ             = 0x2044,
    REG_GRAS_CL_VPORT_XOFFSET_0         = 0x2048,
    REG_GRAS_CL_VPORT_XSCALE_0          = 0x2049,
    REG_GRAS_CL_VPORT_YOFFSET_0         = 0x204a,
    REG_GRAS_CL_VPORT_YSCALE_0          = 0x204b,
    REG_GRAS_CL_VPORT_ZOFFSET_0         = 0x204c,
    REG_GRAS_CL_VPORT_ZSCALE_0          = 0x204d,
    REG_GRAS_SU_POINT_MINMAX            = 0x2068,
    REG_GRAS_SU_POINT_SIZE              = 0x2069,
    REG_GRAS_SU_POLY_OFFSET_SCALE       = 0x206c,
    REG_GRAS_SU_POLY_OFFSET_OFFSET      = 0x206d,
    REG_GRAS_SU_MODE_CONTROL            = 0x2070,
    REG_GRAS_SC_CONTROL                 = 0x2072,
    REG_GRAS_SC_SCREEN_SCISSOR_TL       = 0x2074,
    REG_GRAS_SC_SCREEN_SCISSOR_BR       = 0x2075,
    REG_GRAS_SC_WINDOW_SCISSOR_TL       = 0x2079,
    REG_GRAS_SC_WINDOW_SCISSOR_BR       = 0x207a,

    // RB (Render Backend)
    REG_RB_MODE_CONTROL                 = 0x20c0,
    REG_RB_RENDER_CONTROL               = 0x20c1,
    REG_RB_MSAA_CONTROL                 = 0x20c2,
    REG_RB_ALPHA_REF                    = 0x20c3,
    REG_RB_MRT_CONTROL_0                = 0x20c4,
    REG_RB_MRT_BUF_INFO_0               = 0x20c5,
    REG_RB_MRT_BUF_BASE_0               = 0x20c6,
    REG_RB_MRT_BLEND_CONTROL_0          = 0x20c7,
    REG_RB_MRT_CONTROL_1                = 0x20c8,
    REG_RB_MRT_BUF_INFO_1               = 0x20c9,
    REG_RB_MRT_BUF_BASE_1               = 0x20ca,
    REG_RB_MRT_BLEND_CONTROL_1          = 0x20cb,
    REG_RB_MRT_CONTROL_2                = 0x20cc,
    REG_RB_MRT_BLEND_CONTROL_2          = 0x20cf,
    REG_RB_MRT_CONTROL_3                = 0x20d0,
    REG_RB_MRT_BLEND_CONTROL_3          = 0x20d3,
    REG_RB_BLEND_RED                    = 0x20e4,
    REG_RB_BLEND_GREEN                  = 0x20e5,
    REG_RB_BLEND_BLUE                   = 0x20e6,
    REG_RB_BLEND_ALPHA                  = 0x20e7,
    REG_RB_CLEAR_COLOR_DW0              = 0x20e8,
    REG_RB_CLEAR_COLOR_DW1              = 0x20e9,
    REG_RB_CLEAR_COLOR_DW2              = 0x20ea,
    REG_RB_CLEAR_COLOR_DW3              = 0x20eb,
    REG_RB_COPY_CONTROL                 = 0x20ec,
    REG_RB_COPY_DEST_BASE               = 0x20ed,
    REG_RB_COPY_DEST_PITCH              = 0x20ee,
    REG_RB_COPY_DEST_INFO               = 0x20ef,
    REG_RB_DEPTH_CONTROL                = 0x2100,
    REG_RB_DEPTH_INFO                   = 0x2102,
    REG_RB_DEPTH_PITCH                  = 0x2103,
    REG_RB_STENCIL_CONTROL              = 0x2104,
    REG_RB_STENCIL_INFO                 = 0x2106,
    REG_RB_STENCIL_REF_MASK             = 0x2108,
    REG_RB_WINDOW_OFFSET                = 0x210e,

    // PC (Primitive Controller)
    REG_PC_VSTREAM_CONTROL              = 0x21e4,
    REG_PC_VERTEX_REUSE_BLOCK_CNTL      = 0x21ea,
    REG_PC_PRIM_VTX_CNTL                = 0x21ec,
    REG_PC_RESTART_INDEX                = 0x21ed,

    // HLSQ (High-Level Sequencer)
    REG_HLSQ_CONTROL_0_REG              = 0x2200,
    REG_HLSQ_CONTROL_1_REG              = 0x2201,
    REG_HLSQ_CONTROL_2_REG              = 0x2202,
    REG_HLSQ_CONTROL_3_REG              = 0x2203,
    REG_HLSQ_VS_CONTROL_REG             = 0x2204,
    REG_HLSQ_FS_CONTROL_REG             = 0x2205,
    REG_HLSQ_CONST_VSPRESV_RANGE_REG    = 0x2206,
    REG_HLSQ_CONST_FSPRESV_RANGE_REG    = 0x2207,

    // VFD (Vertex Fetch Decoder)
    REG_VFD_CONTROL_0                   = 0x2240,
    REG_VFD_CONTROL_1                   = 0x2241,
    REG_VFD_INDEX_MIN                   = 0x2242,
    REG_VFD_INDEX_MAX                   = 0x2243,
    REG_VFD_INSTANCEID_OFFSET           = 0x2244,
    REG_VFD_INDEX_OFFSET                = 0x2245,
    REG_VFD_FETCH_INSTR_0_0             = 0x2246,
    REG_VFD_FETCH_INSTR_1_0             = 0x2247,
    REG_VFD_FETCH_INSTR_0_1             = 0x2248,
    REG_VFD_FETCH_INSTR_1_1             = 0x2249,
    REG_VFD_DECODE_INSTR_0              = 0x2266,
    REG_VFD_DECODE_INSTR_1              = 0x2267,
    REG_VFD_VS_THREADING_THRESHOLD      = 0x227e,

    // VPC (Varying Parameter Cache)
    REG_VPC_ATTR                        = 0x2280,
    REG_VPC_PACK                        = 0x2281,
    REG_VPC_VARYING_INTERP_MODE_0       = 0x2282,
    REG_VPC_VARYING_PS_REPL_MODE_0      = 0x2286,
    REG_VPC_VARY_CYLWRAP_ENABLE_0       = 0x228a,

    // SP (Shader Processor)
    REG_SP_SP_CTRL_REG                  = 0x22c0,
    REG_SP_VS_CTRL_REG0                 = 0x22c4,
    REG_SP_VS_CTRL_REG1                 = 0x22c5,
    REG_SP_VS_PARAM_REG                 = 0x22c6,
    REG_SP_VS_OUT_REG_0                 = 0x22c7,
    REG_SP_VS_OUT_REG_1                 = 0x22c8,
    REG_SP_VS_VPC_DST_REG_0             = 0x22d0,
    REG_SP_VS_OBJ_OFFSET_REG            = 0x22d4,
    REG_SP_VS_OBJ_START_REG             = 0x22d5,
    REG_SP_VS_PVT_MEM_PARAM_REG         = 0x22d6,
    REG_SP_VS_PVT_MEM_ADDR_REG          = 0x22d7,
    REG_SP_VS_PVT_MEM_SIZE_REG          = 0x22d8,
    REG_SP_VS_LENGTH_REG                = 0x22df,
    REG_SP_FS_CTRL_REG0                 = 0x22e0,
    REG_SP_FS_CTRL_REG1                 = 0x22e1,
    REG_SP_FS_OBJ_OFFSET_REG            = 0x22e2,
    REG_SP_FS_OBJ_START_REG             = 0x22e3,
    REG_SP_FS_PVT_MEM_PARAM_REG         = 0x22e4,
    REG_SP_FS_PVT_MEM_ADDR_REG          = 0x22e5,
    REG_SP_FS_PVT_MEM_SIZE_REG          = 0x22e6,
    REG_SP_FS_FLAT_SHAD_MODE_REG_0      = 0x22e8,
    REG_SP_FS_FLAT_SHAD_MODE_REG_1      = 0x22e9,
    REG_SP_FS_OUTPUT_REG                = 0x22ec,
    REG_SP_FS_MRT_REG_0                 = 0x22f0,
    REG_SP_FS_IMAGE_OUTPUT_REG_0        = 0x22f4,
    REG_SP_FS_LENGTH_REG                = 0x22ff,

    // TPL1
    REG_TPL1_TP_VS_TEX_OFFSET           = 0x2340,
    REG_TPL1_TP_FS_TEX_OFFSET           = 0x2342,
};

// RB & VFD Formats (verified from a3xx.xml & oxili_calc_vfd_regs)
#define RB_R8G8B8A8_UNORM       8u
#define SP_R8G8B8A8_UNORM       8u

#define VFMT_32_FLOAT           0x0u
#define VFMT_32_32_FLOAT        0x1u
#define VFMT_32_32_32_FLOAT     0x2u
#define VFMT_32_32_32_32_FLOAT  0x3u

// Tile modes verified from oxili_context_setrendertarget_registers
#define RB_TILE_LINEAR          0u
#define RB_TILE_4X4             1u
#define RB_TILE_4X2             2u

// RB_MODE_CONTROL (0x20c0)
#define RB_MODE_RENDER_PASS         (0u << 8)
#define RB_MODE_RESOLVE_PASS        (2u << 8)
#define RB_MODE_GPR_MODE_LINEAR     (0u << 10)
#define RB_MODE_MARB_CACHE_SPLIT    (1u << 15)

// RB_RENDER_CONTROL (0x20c1)
#define RB_RENDER_FACENESS           (1u << 3)
#define RB_RENDER_BIN_WIDTH(w)       ((((uint32_t)(w) >> 5) & 0x3fu) << 4)
#define RB_RENDER_DISABLE_COLOR_PIPE (1u << 12)
#define RB_RENDER_ENABLE_GMEM        (1u << 13)
#define RB_RENDER_ALPHA_TEST_FUNC(f) (((uint32_t)(f) & 0x7u) << 24)

// RB_MRT_CONTROL_0 (0x20c4)
#define RB_MRT_ROP_COPY         (0xcu << 8)
#define RB_MRT_COMPONENT_EN(m)  (((uint32_t)(m) & 0xfu) << 24)

// RB_MRT_BUF_INFO_0 (0x20c5) verified at 0xa6978..0xa6998
static inline uint32_t a330_rb_mrt_buf_info(uint32_t fmt, uint32_t tile_mode,
                                            uint32_t swap, uint32_t pitch_bytes) {
    return (fmt & 0x3fu) |
           ((tile_mode & 0x3u) << 6) |
           ((swap & 0x3u) << 10) |
           (((pitch_bytes >> 5) & 0x3fffu) << 17);
}

static inline uint32_t a330_rb_mrt_buf_base(uint32_t gmem_or_sys_addr) {
    return (gmem_or_sys_addr >> 5) << 4;
}

// RB_COPY_CONTROL (0x20ec)
#define RB_COPY_RESOLVE         (1u << 4)
#define RB_COPY_CLEAR           (2u << 4)
#define RB_COPY_CLEAR_MASK(m)   (((uint32_t)(m) & 0xfu) << 8)
#define RB_COPY_GMEM_BASE(addr) ((uint32_t)(addr) & 0xffffc000u)

/* RB_COPY_DEST_INFO (0x20ef) */
#define RB_COPY_DEST_TILE(t)      ((uint32_t)(t) & 0x3u)
#define RB_COPY_DEST_FMT(f)       (((uint32_t)(f) & 0x3fu) << 2)
#define RB_COPY_DEST_SWAP(s)      (((uint32_t)(s) & 0x3u) << 8)
#define RB_COPY_DEST_WRITEMASK(m) (((uint32_t)(m) & 0xfu) << 14)

/* GRAS_SC_CONTROL (0x2072) */
#define GRAS_SC_RENDER_PASS     0x00001000u
#define GRAS_SC_RESOLVE_PASS    0x00001020u

/* VFD_CONTROL_0 (0x2240) & VFD_DECODE_INSTR (0x2266) helpers */
static inline uint32_t a330_vfd_control_0(uint32_t total_attr_to_vs,
                                          uint32_t packet_size,
                                          uint32_t decode_cnt,
                                          uint32_t fetch_cnt) {
    return (total_attr_to_vs & 0x3ffffu) |
           ((packet_size & 0xfu) << 18) |
           ((decode_cnt & 0x1fu) << 22) |
           ((fetch_cnt & 0x1fu) << 27);
}

static inline uint32_t a330_vfd_decode_instr(uint32_t writemask,
                                             uint32_t constfill,
                                             uint32_t fmt,
                                             uint32_t regid,
                                             uint32_t is_int,
                                             uint32_t swap,
                                             uint32_t shift_cnt,
                                             uint32_t last_comp_valid,
                                             uint32_t switch_next) {
    return (writemask & 0xfu) |
           ((constfill ? 1u : 0u) << 4) |
           ((fmt & 0x3fu) << 6) |
           ((regid & 0xffu) << 12) |
           ((is_int ? 1u : 0u) << 20) |
           ((swap & 0x3u) << 22) |
           ((shift_cnt & 0x1fu) << 24) |
           ((last_comp_valid ? 1u : 0u) << 29) |
           ((switch_next ? 1u : 0u) << 30);
}

/* CP_DRAW_INDX / CP_DRAW_INDX_2 initiator (verified in libGLESv2_adreno.so) */
#define DI_PT_TRILIST           4u
#define DI_PT_RECTLIST          8u
#define DI_FACENESS_CULL_ALL    0u
#define DI_SRC_SEL_DMA          0u
#define DI_SRC_SEL_IMMEDIATE    1u
#define DI_SRC_SEL_AUTO_INDEX   2u
#define DI_INDEX_SIZE_16        0u
#define DI_INDEX_SIZE_32        1u
#define DI_SMALL_INDEX          (1u << 13)
#define DI_PRE_DRAW_INIT        (1u << 14)
#define DI_MODE_ALL             (1u << 11)

static inline uint32_t a330_draw_initiator(uint32_t prim_type, uint32_t src_sel) {
    uint32_t init = (prim_type & 0x1fu) |
                    ((src_sel & 0x3u) << 6) |
                    DI_PRE_DRAW_INIT;
    if (src_sel != DI_SRC_SEL_AUTO_INDEX) {
        init |= DI_MODE_ALL;
    }
    return init;
}

/* CP_LOAD_STATE (0x30) helpers (verified in oxili_cmdbuffer_insert_hlsqloadcmd) */
#define HLSQ_STAGE_VS           0u
#define HLSQ_STAGE_FS           1u
#define HLSQ_DIRECT             0u
#define HLSQ_INDIRECT           4u
#define HLSQ_BLOCK_ID_SP_VS     4u
#define HLSQ_BLOCK_ID_SP_FS     6u

static inline uint32_t a330_load_state_w1(uint32_t size_units,
                                          uint32_t block_id,
                                          uint32_t source_type,
                                          uint32_t dst_off_units) {
    return ((size_units & 0x3ffu) << 22) |
           ((block_id & 0x7u) << 19) |
           ((source_type & 0x7u) << 16) |
           (dst_off_units & 0xffffu);
}

static inline uint32_t a330_load_state_w2(uint32_t state_type, uint32_t gpuaddr) {
    return (gpuaddr & ~0x3u) | (state_type & 0x3u);
}

/* --- QGPU Shader Instruction Encoders (64-bit little-endian {dw0, dw1}) --- */
typedef struct a330_qgpu_insn {
    uint32_t lo;
    uint32_t hi;
} a330_qgpu_insn_t;

/* Reg ID helper: (gpr_num << 2) | component (0=x, 1=y, 2=z, 3=w) */
#define QGPU_REG(num, comp) (((uint32_t)(num) << 2) | ((uint32_t)(comp) & 0x3u))

/* Type IDs for cat1 mov/cov (verified from libGLESv2_adreno.so @ 0xe6414) */
#define QGPU_TYPE_F16           0u
#define QGPU_TYPE_U16           1u
#define QGPU_TYPE_S16           2u
#define QGPU_TYPE_U8            3u
#define QGPU_TYPE_F32           4u
#define QGPU_TYPE_U32           5u
#define QGPU_TYPE_S32           6u
#define QGPU_TYPE_U8_32         7u

/* cat0: end / nop */
static inline a330_qgpu_insn_t qgpu_nop(uint32_t repeat) {
    a330_qgpu_insn_t insn = { 0u, (repeat & 0x7u) << 8 };
    return insn;
}

static inline a330_qgpu_insn_t qgpu_end(void) {
    /* Verified in libGLESv2_adreno.so @ 0xe6434, 0xe71f4 */
    a330_qgpu_insn_t insn = { 0x00000000u, 0x03000000u };
    return insn;
}

/* cat1: mov/cov reg -> reg */
static inline a330_qgpu_insn_t qgpu_mov_reg(uint32_t dst_reg,
                                            uint32_t src_reg,
                                            uint32_t src_type,
                                            uint32_t dst_type,
                                            uint32_t ss) {
    a330_qgpu_insn_t insn;
    insn.lo = (src_reg & 0x7ffu);
    insn.hi = (1u << 29) |
              ((ss ? 1u : 0u) << 28) |
              ((src_type & 0x7u) << 22) |
              ((dst_type & 0x7u) << 19) |
              (dst_reg & 0xffu);
    return insn;
}

/* cat1: mov/cov imm32 -> reg */
static inline a330_qgpu_insn_t qgpu_mov_imm32(uint32_t dst_reg,
                                              uint32_t imm32,
                                              uint32_t src_type,
                                              uint32_t dst_type,
                                              uint32_t ss) {
    a330_qgpu_insn_t insn;
    insn.lo = imm32;
    insn.hi = (1u << 29) |
              ((ss ? 1u : 0u) << 28) |
              ((src_type & 0x7u) << 22) |
              ((dst_type & 0x7u) << 19) |
              (1u << 15) | /* src_im */
              (dst_reg & 0xffu);
    return insn;
}

/* cat1: mov/cov const[c] -> reg */
static inline a330_qgpu_insn_t qgpu_mov_const(uint32_t dst_reg,
                                              uint32_t const_reg,
                                              uint32_t src_type,
                                              uint32_t dst_type,
                                              uint32_t ss) {
    a330_qgpu_insn_t insn;
    insn.lo = (const_reg & 0x7ffu);
    insn.hi = (1u << 29) |
              ((ss ? 1u : 0u) << 28) |
              ((src_type & 0x7u) << 22) |
              ((dst_type & 0x7u) << 19) |
              (1u << 14) | /* src_c */
              (dst_reg & 0xffu);
    return insn;
}

/* cat2: bary.f (ei)(rptN) dst, imm_inloc, ij_reg (verified @ 0xe71dc: 0x00002000, 0x57309902 for rpt=1) */
static inline a330_qgpu_insn_t qgpu_bary_f_rpt(uint32_t dst_reg,
                                               uint32_t inloc,
                                               uint32_t ij_reg,
                                               uint32_t ei,
                                               uint32_t ss,
                                               uint32_t rpt) {
    a330_qgpu_insn_t insn;
    insn.lo = ((inloc & 0x7ffu) << 0) | (1u << 13) | ((ij_reg & 0xffu) << 16);
    insn.hi = (2u << 29) |
              (0x2eu << 23) |
              (1u << 21) | (1u << 20) |
              ((ss ? 1u : 0u) << 19) |
              ((ei ? 1u : 0u) << 15) |
              (1u << 12) | (1u << 11) | ((rpt & 0x3u) << 8) |
              (dst_reg & 0xffu);
    return insn;
}

static inline a330_qgpu_insn_t qgpu_bary_f(uint32_t dst_reg,
                                           uint32_t inloc,
                                           uint32_t ij_reg,
                                           uint32_t ei,
                                           uint32_t ss) {
    return qgpu_bary_f_rpt(dst_reg, inloc, ij_reg, ei, ss, 0u);
}

#endif /* A330_REG_H */
