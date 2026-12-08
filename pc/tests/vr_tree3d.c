/* Host test for the VR solid tree trunks (src/pc_tree3d.c_inc).
 * Builds tree lists in the game's own command format - material calls,
 * vertex loads, 5-bit strip triangles - with a synthetic bark sprite, under
 * a test tree table (vr_tree3d_kinds.c_inc), and checks the VR lists:
 * a standing broadleaf trunk and its stump become upright 8-sided trunks
 * spread into four roots at the ground (the trunk tapering), a falling
 * trunk piece a tapering trunk closed at both ends, a palm trunk 6-sided
 * stacked segments; every triangle indexes a loaded vertex and faces out
 * of the trunk, the bark band stays on the sprite, the material is kept.
 * Beyond the solid range (solid_ok off) trunks are the cheaper 6-sided
 * trunk, open at both ends (a stump keeps its top). Canopies are moved,
 * not reshaped, so they sit centred over the trunk (turned into the
 * animation frame for animated ones); broadleaf canopies also get a second
 * layer a quarter turn around the trunk at any distance, fruit does not.
 * Lists that cannot be read and lists not in the table stay as they are,
 * and results cache. Converted lists register their textures for the
 * upscaled texture path. */
#include "types.h"
#include "libultra/libultra.h"
#include "libforest/gbi_extensions.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

unsigned int pc_image_base = 0;
unsigned int pc_image_end = 0xFFFFFFFFu;

/* The fruit-facing code (pc_tree3d_fruit_facing) names the game's fruit lists
 * and its frame allocator; it is not under test here. */
typedef struct { int unused; } GRAPH;
#define GRAPH_ALLOC_TYPE(graph, type, n) ((type*)NULL)
Gfx obj_s_tree5_apple_appleT_gfx_model[1], obj_s_palm5_cocoT_gfx_model[1], obj_w_palm5_cocoT_gfx_model[1];

#define PC_T3D_KINDS_FILE "../pc/tests/vr_tree3d_kinds.c_inc"
#include "../../src/pc_tree3d.c_inc"

static int failures;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); failures++; } } while (0)

/* A 64x64 CI4 bark sprite in the GameCube tile layout: a 16-texel trunk
 * column in the middle, index 0 (the cut-out) around it. */
static u8 trunk_tex[64 * 64 / 2] __attribute__((aligned(32)));

static void put_texel(u8* tex, int x, int y, int idx) {
    int tile = (y / 8) * 8 + (x / 8);
    u8* p = &tex[tile * 32 + (y % 8) * 4 + (x % 8) / 2];

    *p = (x & 1) ? (u8)((*p & 0xF0) | idx) : (u8)((*p & 0x0F) | (idx << 4));
}

static void build_texture(void) {
    int x, y;

    for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) put_texel(trunk_tex, x, y, (x >= 24 && x < 40) ? 3 : 0);
    }
}

static void set_vtx(Vtx* v, int x, int y, int z, int s, int t) {
    memset(v, 0, sizeof(*v));
    v->v.ob[0] = (short)x; v->v.ob[1] = (short)y; v->v.ob[2] = (short)z;
    v->v.tc[0] = (short)s; v->v.tc[1] = (short)t;
    v->v.cn[0] = 0; v->v.cn[1] = 84; v->v.cn[2] = 84; v->v.cn[3] = 144;
}

/* A standing trunk card centred on x 2000 whose foot is at z 500: two
 * panels leaning back toward the old overhead camera, plus a root flap
 * (vertex 1) that leaves the card's plane and reaches the ground. 6000 wide:
 * s 0..2048 is the sprite's 64 texels. */
static Vtx trunk_v[7];
/* A stump: the same card, 1500 tall. */
static Vtx stump_v[4];
/* A falling trunk piece in the animations' frame: along x, 6000 wide in y. */
static Vtx log_v[4];
/* The canopy: a leaf card whose middle is at x -1000, z 300. */
static Vtx leaf_v[4];
/* An animated canopy, in the animations' frame. */
static Vtx fx_leaf_v[4];
static Vtx other_v[4];
/* Fruit on the canopy: only moved. */
static Vtx fruit_v[4];

static Gfx trunk_mat[] = {
    gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_ON),
    gsDPSetTextureImage_Dolphin(G_IM_FMT_CI, G_IM_SIZ_4b, 64, 64, trunk_tex),
    gsDPSetTile_Dolphin(G_DOLPHIN_TLUT_DEFAULT_MODE, 0, 15, GX_CLAMP, GX_CLAMP, 0, 0),
    gsSPEndDisplayList(),
};

/* The effect models set their material inside the card list. */
Gfx t3d_test_trunk[] = {
    gsSPDisplayList(trunk_mat),
    gsSPVertex(trunk_v, 7, 0),
    gsSPNTrianglesInit_5b(6, 0, 1, 2, 1, 3, 2, 4, 2, 5),
    gsSPNTriangles_5b(4, 0, 2, 5, 2, 6, 2, 3, 6, 0, 0, 0),
    gsSPEndDisplayList(),
};

Gfx t3d_test_stump[] = {
    gsSPVertex(stump_v, 4, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSPEndDisplayList(),
};

Gfx t3d_test_log[] = {
    gsSPDisplayList(trunk_mat),
    gsSPVertex(log_v, 4, 0),
    gsSPNTrianglesInit_5b(2, 0, 1, 2, 0, 2, 3, 0, 0, 0),
    gsSPEndDisplayList(),
};

Gfx t3d_test_leaf[] = {
    gsDPSetPrimColor(0, 128, 255, 255, 255, 255),
    gsSPVertex(leaf_v, 4, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSPEndDisplayList(),
};

Gfx t3d_test_fx_leaf[] = {
    gsSPVertex(fx_leaf_v, 4, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSPEndDisplayList(),
};

Gfx t3d_test_fruit[] = {
    gsSPVertex(fruit_v, 4, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSPEndDisplayList(),
};

/* A palm trunk: the trunk card again, as a palm. */
Gfx t3d_test_palm[] = {
    gsSPDisplayList(trunk_mat),
    gsSPVertex(trunk_v, 7, 0),
    gsSPNTrianglesInit_5b(6, 0, 1, 2, 1, 3, 2, 4, 2, 5),
    gsSPNTriangles_5b(4, 0, 2, 5, 2, 6, 2, 3, 6, 0, 0, 0),
    gsSPEndDisplayList(),
};

/* Two loads: not one card, so it is left as it is. */
Gfx t3d_test_two_loads[] = {
    gsSPVertex(trunk_v, 4, 0),
    gsSP2Triangles(0, 2, 3, 0, 0, 3, 1, 0),
    gsSPVertex(trunk_v + 3, 4, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSPEndDisplayList(),
};

/* Not in the table. */
static Gfx other_dl[] = {
    gsSPVertex(other_v, 4, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSPEndDisplayList(),
};

static void build_vertices(void) {
    int i;

    set_vtx(&trunk_v[0], -1000, 250, 500, 0, 1792);
    set_vtx(&trunk_v[1], 2000, 0, 5000, 1024, 2432); /* the root flap */
    set_vtx(&trunk_v[2], 2000, 250, 500, 1024, 1792);
    set_vtx(&trunk_v[3], 5000, 250, 500, 2048, 1792);
    set_vtx(&trunk_v[4], -1000, 8000, -1500, 0, 0);
    set_vtx(&trunk_v[5], 2000, 8000, -1500, 1024, 0);
    set_vtx(&trunk_v[6], 5000, 8000, -1500, 2048, 0);

    set_vtx(&stump_v[0], -1000, 0, 500, 0, 1792);
    set_vtx(&stump_v[1], 5000, 0, 500, 2048, 1792);
    set_vtx(&stump_v[2], 5000, 1500, 100, 2048, 1408);
    set_vtx(&stump_v[3], -1000, 1500, 100, 0, 1408);

    set_vtx(&log_v[0], 0, -3000, 0, 0, 1792);
    set_vtx(&log_v[1], 0, 3000, 0, 2048, 1792);
    set_vtx(&log_v[2], 5000, 3000, 0, 2048, 0);
    set_vtx(&log_v[3], 5000, -3000, 0, 0, 0);

    set_vtx(&leaf_v[0], -4000, 8000, -200, 0, 2048);
    set_vtx(&leaf_v[1], 2000, 8000, -200, 2048, 2048);
    set_vtx(&leaf_v[2], 2000, 14000, 800, 2048, 0);
    set_vtx(&leaf_v[3], -4000, 14000, 800, 0, 0);

    for (i = 0; i < 4; i++) {
        set_vtx(&fx_leaf_v[i], 4000 + (i / 2) * 6000, (i % 2) * 6000 - 3000, 300, (i % 2) * 2048, (i / 2) * 2048);
        set_vtx(&other_v[i], i * 1000, (i % 2) * 1000, 0, i * 300, (i % 2) * 300);
        set_vtx(&fruit_v[i], -2000 + (i % 2) * 1000, 9000 + (i / 2) * 1000, 900, (i % 2) * 1024, (i / 2) * 1024);
    }
}

typedef struct {
    int vtx_loads, tris, bad_index, bad_facing, bad_tc, bad_out, ended, material_calls;
    double lo[3], hi[3];
} walk_c;

/* Walk a solid trunk list: every triangle on the converter's own vertices,
 * wound like the card's front faces with its front outside, around the
 * axis through (ax, az) along y (axis 1) or x (axis 0). */
static void walk(Gfx* solid, const Vtx* card_vtx, int s_lo, int s_hi, int t_lo, int t_hi, int axis, double c0,
                 double c1, walk_c* w) {
    const Vtx* loaded = NULL;
    int nloaded = 0, steps, k;
    Gfx* g;

    memset(w, 0, sizeof(*w));
    for (k = 0; k < 3; k++) { w->lo[k] = 1e30; w->hi[k] = -1e30; }
    for (g = solid, steps = 0; steps < 4096; g++, steps++) {
        u8 op = (u8)(g->words.w0 >> 24);

        if (op == G_ENDDL) { w->ended = 1; break; }
        if (op == G_DL) w->material_calls++;
        if (op == G_VTX) {
            CHECK(pc_t3d_vtx_ptr(g, &loaded, &nloaded), "vertex load resolves");
            CHECK(loaded != card_vtx, "the card's own vertices are not drawn");
            w->vtx_loads++;
            continue;
        }
        if (pc_t3d_is_tri(op)) {
            u8 t[64][3];
            int nt = 0, i;

            g += pc_t3d_decode_tris(g, t, &nt, 64) - 1;
            for (i = 0; i < nt; i++) {
                double p[3][3], e1[3], e2[3], cr[3], nrm[3] = { 0, 0, 0 }, mid[3] = { 0, 0, 0 }, rad[3];

                w->tris++;
                if (t[i][0] >= nloaded || t[i][1] >= nloaded || t[i][2] >= nloaded) { w->bad_index++; continue; }
                for (k = 0; k < 3; k++) {
                    const Vtx* v = &loaded[t[i][k]];
                    int a;

                    for (a = 0; a < 3; a++) {
                        p[k][a] = v->v.ob[a];
                        mid[a] += v->v.ob[a] / 3.0;
                        nrm[a] += (s8)v->v.cn[a];
                        if (v->v.ob[a] < w->lo[a]) w->lo[a] = v->v.ob[a];
                        if (v->v.ob[a] > w->hi[a]) w->hi[a] = v->v.ob[a];
                    }
                    if (v->v.tc[0] < s_lo - 32 || v->v.tc[0] > s_hi + 32 || v->v.tc[1] < t_lo - 32 ||
                        v->v.tc[1] > t_hi + 32) {
                        w->bad_tc++;
                    }
                }
                for (k = 0; k < 3; k++) { e1[k] = p[1][k] - p[0][k]; e2[k] = p[2][k] - p[0][k]; }
                pc_t3d_cross(e1, e2, cr);
                if (cr[0] * nrm[0] + cr[1] * nrm[1] + cr[2] * nrm[2] < -1e-3) w->bad_facing++;
                /* side faces point away from the axis (caps along it) */
                rad[0] = axis == 0 ? 0 : mid[0] - c0;
                rad[1] = axis == 1 ? 0 : mid[1] - (axis == 0 ? c0 : 0);
                rad[2] = mid[2] - c1;
                if (fabs(nrm[axis]) * 2 < sqrt(nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2]) &&
                    rad[0] * nrm[0] + rad[1] * nrm[1] + rad[2] * nrm[2] < 0) {
                    w->bad_out++;
                }
            }
        }
    }
}

/* The vertices a list loads, in order, and its other commands. */
static int loaded_vertices(Gfx* dl, Vtx* out, int max, Gfx* others, int* nothers) {
    int n = 0, steps;
    Gfx* g;

    *nothers = 0;
    for (g = dl, steps = 0; steps < 64; g++, steps++) {
        u8 op = (u8)(g->words.w0 >> 24);

        if (op == G_VTX) {
            const Vtx* v;
            int c, i;

            pc_t3d_vtx_ptr(g, &v, &c);
            for (i = 0; i < c && n < max; i++) out[n++] = v[i];
            continue;
        }
        if (pc_t3d_is_tri(op)) {
            /* a packed list's later words are part of it, not commands */
            u8 t[64][3];
            int nt = 0, packets = pc_t3d_decode_tris(g, t, &nt, 64), i;

            for (i = 0; i < packets; i++) others[(*nothers)++] = g[i];
            g += packets - 1;
            continue;
        }
        others[(*nothers)++] = *g;
        if (op == G_ENDDL) break;
    }
    return n;
}

/* Fruit is the same list with every vertex moved by d. */
static void check_moved(Gfx* card, const Vtx* card_v, int n, const double d[3], const char* what) {
    Gfx* moved = pc_tree3d_mesh(card, NULL, FALSE);
    Vtx got[16];
    Gfx a[16], b[16];
    Vtx dummy[16];
    int na, nb, ng, i, k, bad = 0;
    char msg[128];

    snprintf(msg, sizeof(msg), "%s: moved", what);
    CHECK(moved != card, msg);
    ng = loaded_vertices(moved, got, 16, b, &nb);
    loaded_vertices(card, dummy, 16, a, &na);
    snprintf(msg, sizeof(msg), "%s: same vertex count and commands", what);
    CHECK(ng == n && na == nb && memcmp(a, b, sizeof(Gfx) * na) == 0, msg);
    for (i = 0; i < n && i < ng; i++) {
        for (k = 0; k < 3; k++) {
            if (fabs(got[i].v.ob[k] - (card_v[i].v.ob[k] + d[k])) > 1.0) bad++;
        }
        if (memcmp(got[i].v.tc, card_v[i].v.tc, sizeof(got[i].v.tc)) || memcmp(got[i].v.cn, card_v[i].v.cn, 4)) bad++;
    }
    snprintf(msg, sizeof(msg), "%s: every vertex moved by (%.0f, %.0f, %.0f), texture and normals kept", what, d[0],
             d[1], d[2]);
    CHECK(bad == 0, msg);
    printf("%s: moved by (%.0f, %.0f, %.0f)\n", what, got[0].v.ob[0] - (double)card_v[0].v.ob[0],
           got[0].v.ob[1] - (double)card_v[0].v.ob[1], got[0].v.ob[2] - (double)card_v[0].v.ob[2]);
}

/* A broadleaf canopy, near or far: the list moved by d, then its geometry
 * again a quarter turn about the up axis (h0, h1: the other two) through
 * the middle of the moved vertices. */
static void check_layers(Gfx* card, const Vtx* card_v, int n, const double d[3], int h0, int h1, const char* what) {
    Gfx* near = pc_tree3d_mesh(card, NULL, TRUE);
    Vtx got[16];
    Gfx others[32];
    double lo0 = 1e30, hi0 = -1e30, lo1 = 1e30, hi1 = -1e30, m0, m1;
    int ng, no, i, bad = 0, tris = 0;
    char msg[128];

    ng = loaded_vertices(near, got, 16, others, &no);
    {
        /* triangles, decoded (a packed list's later words are not commands) */
        Gfx* g;
        int steps, loads = 0;

        for (g = near, steps = 0; steps < 64 && (u8)(g->words.w0 >> 24) != G_ENDDL; g++, steps++) {
            u8 op = (u8)(g->words.w0 >> 24);

            if (op == G_VTX) loads++;
            if (pc_t3d_is_tri(op)) {
                u8 t[64][3];
                int nt = 0;

                g += pc_t3d_decode_tris(g, t, &nt, 64) - 1;
                tris += nt;
            }
        }
        snprintf(msg, sizeof(msg), "%s: both layers from one load", what);
        CHECK(loads == 1, msg);
    }
    snprintf(msg, sizeof(msg), "%s: two layers, near and far alike", what);
    CHECK(ng == 2 * n && tris == 4 && pc_tree3d_mesh(card, NULL, FALSE) == near, msg);
    for (i = 0; i < n; i++) {
        int k;

        for (k = 0; k < 3; k++) {
            if (fabs(got[i].v.ob[k] - (card_v[i].v.ob[k] + d[k])) > 1.0) bad++;
        }
    }
    snprintf(msg, sizeof(msg), "%s: the first layer moved by (%.0f, %.0f, %.0f)", what, d[0], d[1], d[2]);
    CHECK(bad == 0, msg);
    bad = 0;
    for (i = 0; i < n; i++) {
        double p0 = card_v[i].v.ob[h0] + d[h0], p1 = card_v[i].v.ob[h1] + d[h1];

        if (p0 < lo0) lo0 = p0;
        if (p0 > hi0) hi0 = p0;
        if (p1 < lo1) lo1 = p1;
        if (p1 > hi1) hi1 = p1;
    }
    m0 = (lo0 + hi0) / 2;
    m1 = (lo1 + hi1) / 2;
    for (i = 0; i < n && n + i < ng; i++) {
        const Vtx* a = &got[i];
        const Vtx* b = &got[n + i];
        double a0 = a->v.ob[h0] - m0, a1 = a->v.ob[h1] - m1;

        if (fabs(b->v.ob[h0] - (m0 - a1)) > 1.0 || fabs(b->v.ob[h1] - (m1 + a0)) > 1.0) bad++;
        if (memcmp(a->v.tc, b->v.tc, sizeof(a->v.tc))) bad++;
    }
    snprintf(msg, sizeof(msg), "%s: the second layer is the first a quarter turn about the trunk", what);
    CHECK(bad == 0, msg);
}

int main(void) {
    walk_c w;
    Gfx* solid;
    /* the band of sprite columns wrapped around: 1024 +- 15% of 2048 */
    const int s_lo = 1024 - 308, s_hi = 1024 + 308;
    const double r0 = 0.17 * 6000;
    /* standing: 3 bands of 8 quads and the top cap; falling piece: 1 band
     * and two caps; palm (2 segments here): 4 bands of 6 quads and the top */
    const int standing_tris = 3 * 8 * 2 + 8, log_tris = 8 * 2 + 2 * 8, palm_tris = 4 * 6 * 2 + 6;
    /* the roots: every other side, out to r0 * (1 + flare) * (1 + root), at 45 degrees to the axes */
    const double roots = 2 * r0 * (1.0 + PC_T3D_FLARE) * (1.0 + PC_T3D_ROOT) * cos(3.14159265358979 / 4);

    build_texture();
    build_vertices();

    /* beyond the solid range: the cheaper trunk, one band of 6 sides, no caps */
    solid = pc_tree3d_mesh(t3d_test_trunk, NULL, FALSE);
    CHECK(solid != t3d_test_trunk, "far trunk converted");
    walk(solid, trunk_v, s_lo, s_hi, 0, 1792, 1, 2000, 500, &w);
    CHECK(w.ended && w.vtx_loads == 1 && w.tris == 12, "far trunk: one band of 6 sides");
    CHECK(w.bad_index == 0 && w.bad_facing == 0 && w.bad_out == 0 && w.bad_tc == 0, "far trunk triangles valid");
    CHECK(fabs(w.lo[1]) < 2 && fabs(w.hi[1] - 8000) < 2, "far trunk from the ground to the card's top");
    CHECK(pc_tree3d_hq_texture(trunk_tex) && !pc_tree3d_hq_texture(leaf_v), "trunk texture registered for upscaling");

    /* standing trunk: upright through the foot of the card (2000, 500),
     * down to the ground (the root flap's 0), up to the card's top (8000),
     * spread into roots at the base */
    solid = pc_tree3d_mesh(t3d_test_trunk, NULL, TRUE);
    CHECK(solid != t3d_test_trunk, "trunk converted");
    walk(solid, trunk_v, s_lo, s_hi, 0, 1792, 1, 2000, 500, &w);
    CHECK(w.ended, "trunk list ends");
    CHECK(w.material_calls == 1, "trunk material call kept");
    CHECK(w.vtx_loads == 4 && w.tris == standing_tris, "trunk: 3 bands and a top cap");
    CHECK(w.bad_index == 0 && w.bad_facing == 0 && w.bad_out == 0, "trunk triangles valid and facing out");
    CHECK(w.bad_tc == 0, "trunk bark stays on the sprite's column");
    CHECK(fabs(w.lo[1]) < 2 && fabs(w.hi[1] - 8000) < 2, "trunk from the ground to the card's top");
    CHECK(fabs((w.lo[0] + w.hi[0]) / 2 - 2000) < 2 && fabs((w.lo[2] + w.hi[2]) / 2 - 500) < 2,
          "trunk upright over the card's foot");
    CHECK(fabs(w.hi[0] - w.lo[0] - roots) < 4 && fabs(w.hi[2] - w.lo[2] - roots) < 4,
          "trunk round, spread into roots at the ground");
    printf("trunk: %d triangles, x %.0f..%.0f, y %.0f..%.0f, z %.0f..%.0f\n", w.tris, w.lo[0], w.hi[0], w.lo[1],
           w.hi[1], w.lo[2], w.hi[2]);
    CHECK(pc_tree3d_mesh(t3d_test_trunk, NULL, TRUE) == solid, "trunk cached");
    CHECK(pc_tree3d_mesh(t3d_test_trunk, NULL, FALSE) != solid &&
          pc_tree3d_mesh(t3d_test_trunk, NULL, FALSE) != t3d_test_trunk, "near and far trunks cached apart");

    /* stump: the same rule, its material passed in */
    solid = pc_tree3d_mesh(t3d_test_stump, trunk_mat, TRUE);
    CHECK(solid != t3d_test_stump, "stump converted");
    walk(solid, stump_v, s_lo, s_hi, 1408, 1792, 1, 2000, 500, &w);
    CHECK(w.ended && w.vtx_loads == 4 && w.tris == standing_tris, "stump: 3 bands and a top cap");
    CHECK(w.bad_index == 0 && w.bad_facing == 0 && w.bad_out == 0 && w.bad_tc == 0, "stump triangles valid");
    CHECK(fabs(w.lo[1]) < 2 && fabs(w.hi[1] - 1500) < 2, "stump from the ground to its top");
    CHECK(fabs(w.hi[0] - w.lo[0] - roots) < 4, "stump's roots as wide as the trunk's");
    walk(pc_tree3d_mesh(t3d_test_stump, trunk_mat, FALSE), stump_v, s_lo, s_hi, 1408, 1792, 1, 2000, 500, &w);
    CHECK(w.ended && w.vtx_loads == 2 && w.tris == 12 + 6, "far stump: one band and its cut top");

    /* falling piece: along x, r0 at the cut, tapering, closed at both ends */
    solid = pc_tree3d_mesh(t3d_test_log, NULL, TRUE);
    CHECK(solid != t3d_test_log, "falling piece converted");
    walk(solid, log_v, s_lo, s_hi, 0, 1792, 0, 0, 0, &w);
    CHECK(w.ended && w.vtx_loads == 2 && w.tris == log_tris, "falling piece: one band and two caps");
    CHECK(w.bad_index == 0 && w.bad_facing == 0 && w.bad_out == 0 && w.bad_tc == 0, "falling piece triangles valid");
    CHECK(fabs(w.lo[0]) < 2 && fabs(w.hi[0] - 5000) < 2, "falling piece as long as its card");
    CHECK(fabs(w.hi[1] - w.lo[1] - 2 * r0) < 4 && fabs(w.hi[2] - w.lo[2] - 2 * r0) < 4,
          "falling piece as thick at the cut as the trunk above the roots");

    /* palm: 6 sides, stacked segments wider at their feet, swollen at the
     * ground, bowed sideways (along x) with its foot and top on the axis */
    solid = pc_tree3d_mesh(t3d_test_palm, NULL, TRUE);
    CHECK(solid != t3d_test_palm, "palm trunk converted");
    walk(solid, trunk_v, s_lo, s_hi, 0, 1792, 1, 2000, 500, &w);
    CHECK(w.ended && w.vtx_loads == 5 && w.tris == palm_tris, "palm trunk: 2 segments of 2 bands and a top cap");
    CHECK(w.bad_index == 0 && w.bad_facing == 0 && w.bad_tc == 0, "palm trunk triangles valid");
    CHECK(fabs(w.lo[1]) < 2 && fabs(w.hi[1] - 8000) < 2, "palm trunk from the ground to the card's top");
    CHECK(w.hi[0] - w.lo[0] > w.hi[2] - w.lo[2] + r0 * 0.5, "palm trunk bowed sideways");
    printf("palm: %d triangles, x %.0f..%.0f, z %.0f..%.0f\n", w.tris, w.lo[0], w.hi[0], w.lo[2], w.hi[2]);

    /* canopies: moved so their middle is over the trunk's foot; the
     * animation frame has x up and y the standing -x */
    {
        const double d[3] = { 2000 - -1000, 0, 500 - 300 };
        const double e[3] = { 0, -d[0], d[2] };

        check_moved(t3d_test_fruit, fruit_v, 4, d, "fruit");
        check_layers(t3d_test_leaf, leaf_v, 4, d, 0, 2, "canopy");
        check_layers(t3d_test_fx_leaf, fx_leaf_v, 4, e, 1, 2, "animated canopy");
        CHECK(pc_tree3d_mesh(t3d_test_fruit, NULL, TRUE) == pc_tree3d_mesh(t3d_test_fruit, NULL, FALSE),
              "fruit has no extra layer");
        CHECK(pc_tree3d_mesh(t3d_test_leaf, NULL, TRUE) == pc_tree3d_mesh(t3d_test_leaf, NULL, TRUE), "canopy cached");
    }

    /* the move onto the tile's centre: every part of the tree type by its
     * trunk's foot (2000, 500), the stump by its own (the same here); a
     * falling piece, an unreadable trunk and other lists have none */
    {
        float s[2] = { 0, 0 };
        Gfx* const parts[] = { t3d_test_trunk, t3d_test_leaf, t3d_test_fx_leaf, t3d_test_fruit, t3d_test_stump };
        const char* const names[] = { "trunk", "canopy", "animated canopy", "fruit", "stump" };
        char msg[96];
        int i;

        for (i = 0; i < 5; i++) {
            s[0] = s[1] = 0;
            snprintf(msg, sizeof(msg), "%s moves by its trunk's foot onto the tile's centre", names[i]);
            CHECK(pc_tree3d_tile_shift(parts[i], s) && fabs(s[0] + 2000) < 2 && fabs(s[1] + 500) < 2, msg);
        }
        printf("tile shift: (%.0f, %.0f)\n", s[0], s[1]);
        CHECK(!pc_tree3d_tile_shift(t3d_test_log, s), "a falling piece goes with its animated canopy");
        CHECK(!pc_tree3d_tile_shift(t3d_test_two_loads, s), "an unreadable trunk does not move");
        CHECK(!pc_tree3d_tile_shift(other_dl, s) && !pc_tree3d_tile_shift(NULL, s), "other lists do not move");
    }

    CHECK(pc_tree3d_mesh(t3d_test_two_loads, NULL, TRUE) == t3d_test_two_loads, "a list that is not one card stays");
    CHECK(pc_tree3d_mesh(other_dl, NULL, TRUE) == other_dl, "a list not in the table stays");
    CHECK(pc_tree3d_mesh(NULL, NULL, TRUE) == NULL, "null passes through");

    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("vr_tree3d: all checks passed\n");
    return 0;
}
