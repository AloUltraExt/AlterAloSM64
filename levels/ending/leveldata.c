#include <PR/ultratypes.h>
#include <PR/gbi.h>

#include "macros.h"
#include "types.h"

#include "make_const_nonconst.h"

#ifdef VERSION_EU
#include "levels/ending/cake_eu.inc.c"

// 0x07023000 - 0x07023FFF
ALIGNED8 static const Texture cake_end_texture_eu_35[] = {
#include "levels/ending/eu_023000.rgba16.inc.c"
};

// 0x07026000 - 0x07026FFF
ALIGNED8 static const Texture cake_end_texture_eu_38[] = {
#include "levels/ending/eu_026000.rgba16.inc.c"
};

#define CAKE_EU_TEX_WIDTH  64
#define CAKE_EU_TEX_HEIGHT 32
#define CAKE_EU_OFFSET_Y   8

#define CAKE_EU_RECT(tex, x, y) \
    gsDPSetTextureImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, tex), \
    gsDPLoadSync(), \
    gsDPLoadBlock(G_TX_LOADTILE, 0, 0, CAKE_EU_TEX_WIDTH * CAKE_EU_TEX_HEIGHT - 1, CALC_DXT(CAKE_EU_TEX_WIDTH, G_IM_SIZ_16b_BYTES)), \
    gsSPTextureRectangle((x) << 2, (y) << 2, ((x) + CAKE_EU_TEX_WIDTH - 1) << 2, ((y) + CAKE_EU_TEX_HEIGHT - 1) << 2, G_TX_RENDERTILE, 0, 0, 4 << 10, 1 << 10)

#define CAKE_EU_TILE(idx, col, row) \
    CAKE_EU_RECT(cake_end_texture_eu_##idx, (col) * CAKE_EU_TEX_WIDTH, CAKE_EU_OFFSET_Y + (row) * CAKE_EU_TEX_HEIGHT)

#define CAKE_EU_ROW(row, i0, i1, i2, i3, i4) \
    CAKE_EU_TILE(i0, 0, row), \
    CAKE_EU_TILE(i1, 1, row), \
    CAKE_EU_TILE(i2, 2, row), \
    CAKE_EU_TILE(i3, 3, row), \
    CAKE_EU_TILE(i4, 4, row)

// 0x07029000 - 0x070296D8
const Gfx dl_cake_end_screen[] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_COPY),
    gsDPSetTexturePersp(G_TP_NONE),
    gsDPSetRenderMode(G_RM_NOOP, G_RM_NOOP2),
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOLOD, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOLOD),
    gsDPTileSync(),
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, 5, G_TX_NOLOD, G_TX_CLAMP, 6, G_TX_NOLOD),
    gsDPSetTileSize(0, 0, 0, (CAKE_EU_TEX_WIDTH - 1) << G_TEXTURE_IMAGE_FRAC, (CAKE_EU_TEX_HEIGHT - 1) << G_TEXTURE_IMAGE_FRAC),

    CAKE_EU_ROW(0,  0,  1,  2,  3,  4),
    CAKE_EU_ROW(1,  5,  6,  7,  8,  9),
    CAKE_EU_ROW(2, 10, 11, 12, 13, 14),
    CAKE_EU_ROW(3, 15, 16, 17, 18, 19),
    CAKE_EU_ROW(4, 20, 21, 22, 23, 24),
    CAKE_EU_ROW(5, 25, 26, 27, 28, 29),
    CAKE_EU_ROW(6, 30, 31, 32, 33, 34),

    gsSPEndDisplayList(),
};

// 0x070296D8 - 0x070296F8
static const Gfx dl_cake_end_eu_070296D8[] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTexturePersp(G_TP_PERSP),
    gsSPEndDisplayList(),
};

// 0x070296F8 - 0x07029768
const Gfx dl_cake_end_screen_eu_070296F8[] = {
    CAKE_EU_TILE(38, 2, 6),
    CAKE_EU_RECT(cake_end_texture_eu_35, 2 * CAKE_EU_TEX_WIDTH, 125),
    gsSPDisplayList(dl_cake_end_eu_070296D8),
    gsSPEndDisplayList(),
};

// VERSION_EU
#else

#ifdef VERSION_CN
#include "levels/ending/cake_cn.inc.c"
#else
#include "levels/ending/cake.inc.c"
#endif

#define NUM_CAKE_TEXTURES 40
#define NUM_CAKE_TEXTURES_X 5
#define NUM_CAKE_TEXTURES_Y (NUM_CAKE_TEXTURES / NUM_CAKE_TEXTURES_X)
#define CAKE_TEX_WIDTH (320 / NUM_CAKE_TEXTURES_X)
#define CAKE_TEX_HEIGHT (240 / NUM_CAKE_TEXTURES_Y)

#define MAKE_RECT_VERTICES(i, startX, startY, dx, dy, starts, startt) \
    {{{2 + (((i) % NUM_CAKE_TEXTURES_X) * (CAKE_TEX_WIDTH - 1) + startX +  0), 240 - 6 - (((i) / NUM_CAKE_TEXTURES_X) * (CAKE_TEX_HEIGHT - 1) + startY +  0), -1}, 0, {(starts +  0) << 5, (startt +  0) << 5}, {0xFF, 0xFF, 0xFF, 0xFF}}},\
    {{{2 + (((i) % NUM_CAKE_TEXTURES_X) * (CAKE_TEX_WIDTH - 1) + startX + dx), 240 - 6 - (((i) / NUM_CAKE_TEXTURES_X) * (CAKE_TEX_HEIGHT - 1) + startY +  0), -1}, 0, {(starts + dx) << 5, (startt +  0) << 5}, {0xFF, 0xFF, 0xFF, 0xFF}}},\
    {{{2 + (((i) % NUM_CAKE_TEXTURES_X) * (CAKE_TEX_WIDTH - 1) + startX +  0), 240 - 6 - (((i) / NUM_CAKE_TEXTURES_X) * (CAKE_TEX_HEIGHT - 1) + startY + dy), -1}, 0, {(starts +  0) << 5, (startt + dy) << 5}, {0xFF, 0xFF, 0xFF, 0xFF}}},\
    {{{2 + (((i) % NUM_CAKE_TEXTURES_X) * (CAKE_TEX_WIDTH - 1) + startX + dx), 240 - 6 - (((i) / NUM_CAKE_TEXTURES_X) * (CAKE_TEX_HEIGHT - 1) + startY + dy), -1}, 0, {(starts + dx) << 5, (startt + dy) << 5}, {0xFF, 0xFF, 0xFF, 0xFF}}}

#define MAKE_TEXT_VERTICES(i) \
    MAKE_RECT_VERTICES(i, 0, 0, CAKE_TEX_WIDTH - 1, CAKE_TEX_HEIGHT - 1, 0, 0)

#define MAKE_ROW_VERTICES(row) \
    MAKE_TEXT_VERTICES(row * NUM_CAKE_TEXTURES_X + 0), \
    MAKE_TEXT_VERTICES(row * NUM_CAKE_TEXTURES_X + 1), \
    MAKE_TEXT_VERTICES(row * NUM_CAKE_TEXTURES_X + 2), \
    MAKE_TEXT_VERTICES(row * NUM_CAKE_TEXTURES_X + 3), \
    MAKE_TEXT_VERTICES(row * NUM_CAKE_TEXTURES_X + 4)

const Vtx cake_verts[] = {
    MAKE_ROW_VERTICES(0),
    MAKE_ROW_VERTICES(1),
    MAKE_ROW_VERTICES(2),
    MAKE_ROW_VERTICES(3),
    MAKE_ROW_VERTICES(4),
    MAKE_ROW_VERTICES(5),
    MAKE_ROW_VERTICES(6),
    MAKE_ROW_VERTICES(7),
};

#define LOAD_CAKE_TEXTURE(i) \
    gsDPSetTextureImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, cake_end_texture_data + (CAKE_TEX_WIDTH * CAKE_TEX_HEIGHT * 2 * (i))), \
    gsDPLoadSync(), \
    gsDPLoadBlock(G_TX_LOADTILE, 0, 0, \
        (((CAKE_TEX_WIDTH)*(CAKE_TEX_HEIGHT) + G_IM_SIZ_16b_INCR) >> G_IM_SIZ_16b_SHIFT)-1, \
        CALC_DXT(CAKE_TEX_WIDTH, G_IM_SIZ_16b_BYTES))

#define LOAD_CAKE_VERTICES(i) \
    gsSPVertex(cake_verts + 4 * (i), 4, 0)

#define CAKE_TRIS(i) \
    LOAD_CAKE_TEXTURE(i), \
    gsSP2Triangles(0,  2,  1, 0x0,  1,  2,  3, 0x0)

#define CAKE_RECT(i) \
    LOAD_CAKE_VERTICES(i), \
    CAKE_TRIS(i) \

#define CAKE_ROW(row) \
    CAKE_RECT((row) * NUM_CAKE_TEXTURES_X + 0),\
    CAKE_RECT((row) * NUM_CAKE_TEXTURES_X + 1),\
    CAKE_RECT((row) * NUM_CAKE_TEXTURES_X + 2),\
    CAKE_RECT((row) * NUM_CAKE_TEXTURES_X + 3),\
    CAKE_RECT((row) * NUM_CAKE_TEXTURES_X + 4)

// 0x07026400 - 0x07027350
const Gfx dl_cake_end_screen[] = {
    gsDPPipeSync(),
    gsDPSetCombineMode(G_CC_DECALRGB, G_CC_DECALRGB),
    gsDPSetRenderMode(G_RM_AA_OPA_SURF, G_RM_AA_OPA_SURF2),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),

    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b_LOAD_BLOCK, 0, 0,
        G_TX_LOADTILE, 0,
        G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD,
        G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD),
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, (((CAKE_TEX_WIDTH * G_IM_SIZ_16b_LINE_BYTES)+7)>>3), 0,
        G_TX_RENDERTILE, 0,
        G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD,
        G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0,
        (CAKE_TEX_WIDTH - 1) << G_TEXTURE_IMAGE_FRAC,
        (CAKE_TEX_HEIGHT - 1) << G_TEXTURE_IMAGE_FRAC),

    CAKE_ROW(0),
    CAKE_ROW(1),
    CAKE_ROW(2),
    CAKE_ROW(3),
    CAKE_ROW(4),
    CAKE_ROW(5),
    CAKE_ROW(6),
    CAKE_ROW(7),

    gsDPPipeSync(),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF),
    gsSPSetGeometryMode(G_LIGHTING),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsSPEndDisplayList(),
};
#endif
