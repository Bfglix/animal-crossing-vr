/* fixNES integration for Animal Crossing PC port.
 *
 * Based on fixNES by FIX94 (https://github.com/FIX94/fixNES)
 * MIT License. Stripped of GLUT/OpenAL, adapted as a library with
 * init/frame/render/cleanup API for the game's famicom.cpp integration.
 *
 * Produces a 256x240 RGB565 framebuffer uploaded as a GL texture.
 * Audio samples are pushed to the game's audio system via AIInitDMA. */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Include fixNES headers BEFORE any game headers to avoid BUTTON_A etc conflicts */
#include "mapper.h"
#include "cpu.h"
#include "ppu.h"
#include "apu.h"
#include "mem.h"
#include "input.h"

/* Undef fixNES button defines before game headers clobber them */
#undef BUTTON_A
#undef BUTTON_B
#undef BUTTON_SELECT
#undef BUTTON_START
#undef BUTTON_UP
#undef BUTTON_DOWN
#undef BUTTON_LEFT
#undef BUTTON_RIGHT

/* Now include GL via SDL2 (avoid pc_platform.h which pulls in game types.h) */
#include <SDL.h>
#include "pc_gl.h"
#include "fm2play.h"
#include "audio.h"
#include "pc_vr.h"

/* From pc_gx.c — restore game's GL state after NES emulation */
extern void pc_gx_restore_after_nes(void);
extern void pc_gx_draw_pending(void);

/* Externed directly (not via headers) to avoid fixNES symbol clashes. */
extern int g_pc_window_w;
extern int g_pc_target_w;
extern int g_pc_target_h;
extern int g_pc_window_h;
extern int pc_settings_get_nes_aspect(void);
extern int g_pc_profile_enabled;
extern void pc_profiler_add_count_texture_bind_slow(void);

/* ======================================================================
 * Global variables required by fixNES modules (normally in main.c)
 * ====================================================================== */

/* Framebuffer — fixNES PPU writes pixels here */
uint16_t textureImage[VISIBLE_DOTS * VISIBLE_LINES];

/* Global state flags */
bool nesPAL = false;
bool nesPause = false;
bool ppuDebugPauseFrame = false;
bool doOverscan = false;
bool nesEmuNSFPlayback = false;
uint8_t emuInitialNT = NT_UNKNOWN;
bool emuSaveEnabled = false;
bool emuFdsHasSideB = false;
bool emuSkipFrame = false;

/* Cycle timers */
uint32_t cpuCycleTimer;
uint32_t vrc7CycleTimer;

/* ROM data pointers (fixNES modules reference these) */
uint8_t *emuNesROM = NULL;
uint32_t emuNesROMsize = 0;
uint8_t *emuPrgRAM = NULL;
uint32_t emuPrgRAMsize = 0;

/* Mapper special-case flags (defined in mapper .c files, referenced here) */
extern bool m30_flashable;
extern bool m30_singlescreen;
extern bool m32_singlescreen;
extern bool m78_m78a;
extern bool ppuMapper5;

/* Input state — written by set_input, read by fixNES input.c */
extern uint8_t inValReads[8];

/* Audio output to game engine */
extern void AIInitDMA(uint32_t addr, uint32_t size);

/* ======================================================================
 * GL rendering state
 * ====================================================================== */
static GLuint fixnes_shader = 0;
static GLuint fixnes_vao = 0;
static GLuint fixnes_vbo = 0;
static GLuint fixnes_texture = 0;
static GLint fixnes_tex_uniform = -1;
static int fixnes_initialized = 0;

/* VR room: the NES seen on an old TV (pc_nes_room.c) */
extern int g_pc_nes_in_room;
static GLuint fixnes_crt_shader = 0;
static GLint fixnes_crt_tex = -1;
static GLint fixnes_crt_out = -1;

static GLuint fixnes_compile_shader(GLenum type, const char *src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char buf[512];
        glGetShaderInfoLog(s, sizeof(buf), NULL, buf);
        printf("[fixNES] Shader error: %s\n", buf);
    }
    return s;
}

/* An early-1990s TV, as the VR room's NES screen. The viewport holds the
 * whole set's front: a dark plastic bezel with rounded corners (outside it,
 * transparent: the room shows) around a curved glass tube. On the tube:
 * soft, slightly blurred pixels; a bright beam per NES line with dark gaps
 * (wider when brighter); an RGB phosphor pattern per NES pixel (tied to the
 * picture, so no shimmer in the headset); glow; darker corners; the gray of
 * unlit glass; and a lamp's reflection on the glass. Premultiplied alpha,
 * as the UI panel is composited. */
#ifdef __ANDROID__
#define FIXNES_SWZ ".bgr" /* see fixnes_init_gl */
#else
#define FIXNES_SWZ ".rgb"
#endif

static void fixnes_init_crt(const char *vs) {
    const char *fs =
        PC_GLSL_HEADER
        "in vec2 v_uv;\n"
        "out vec4 fragColor;\n"
        "uniform sampler2D tex;\n"
        "uniform vec2 out_px;\n" /* viewport size in pixels */
        "const vec2 SRC = vec2(256.0, 224.0);\n"
        "const float SCREEN = 0.885;\n" /* the tube's share of the set's front */
        "float box(vec2 p, vec2 b, float r) {\n"
        "    vec2 q = abs(p) - b + r;\n"
        "    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;\n"
        "}\n"
        /* crisp NES pixels with soft edges; a TV blurs more across than down */
        "vec3 nes(vec2 uv) {\n"
        "    vec2 p = uv * SRC;\n"
        "    vec2 i = floor(p);\n"
        "    vec2 f = clamp((p - i - 0.5) * vec2(1.6, 3.0), -0.5, 0.5);\n"
        "    vec3 c = texture(tex, (i + 0.5 + f) / SRC)" FIXNES_SWZ ";\n"
        "    return c * c;\n" /* about linear light */
        "}\n"
        "void main() {\n"
        "    vec2 c = v_uv * 2.0 - 1.0;\n" /* the set's front, -1..1, y down */
        "    float px = 2.0 / min(out_px.x, out_px.y);\n"
        "    float set_d = box(c, vec2(1.0), 0.16);\n"
        "    float set_a = 1.0 - smoothstep(-px, px, set_d);\n"
        /* the tube: curved glass bulging out */
        "    vec2 s = c / SCREEN;\n"
        "    s *= 1.0 + vec2(0.035, 0.05) * (s.yx * s.yx);\n"
        "    float tube_d = box(s, vec2(1.0), 0.13);\n"
        "    float tube_a = 1.0 - smoothstep(-px, px, tube_d);\n"
        "    vec2 su = clamp(s * 0.5 + 0.5, 0.0, 1.0);\n"
        "    vec3 col = nes(su);\n"
        "    vec2 o = 1.25 / SRC;\n"
        "    vec3 glow = (nes(su + vec2(o.x, 0.0)) + nes(su - vec2(o.x, 0.0))\n"
        "               + nes(su + vec2(0.0, o.y)) + nes(su - vec2(0.0, o.y))) * 0.25;\n"
        /* one beam per NES line, wider when brighter */
        "    float lum = dot(col, vec3(0.3, 0.6, 0.1));\n"
        "    float w = mix(0.22, 0.42, sqrt(lum));\n"
        "    float l = fract(su.y * SRC.y) - 0.5;\n"
        "    float beam = exp(-0.5 * (l * l) / (w * w));\n"
        /* phosphor stripes, three per NES pixel */
        "    float ph = su.x * SRC.x * 6.2831853;\n"
        "    vec3 mask = 0.8 + 0.2 * cos(ph - vec3(0.0, 2.0943951, 4.1887902));\n"
        "    col = col * mask * beam * 1.7 + glow * 0.22;\n"
        /* darker toward the corners, and in the tube's rim */
        "    float v = su.x * su.y * (1.0 - su.x) * (1.0 - su.y);\n"
        "    col *= pow(clamp(16.0 * v, 0.0, 1.0), 0.22);\n"
        "    col *= mix(0.45, 1.0, smoothstep(0.0, 0.07, -tube_d));\n"
        "    col = sqrt(col);\n"
        /* unlit glass is gray-green, not black */
        "    col += vec3(0.020, 0.026, 0.024);\n"
        /* a lamp behind you, reflected on the glass: a soft glare at the top
         * left and a faint streak across it */
        "    float glare = smoothstep(0.75, 0.0, length((s - vec2(-0.5, -0.62)) * vec2(0.85, 1.5)));\n"
        "    float streak = smoothstep(0.09, 0.0, abs(dot(s, vec2(0.74, 0.67)) + 0.78))\n"
        "                 * smoothstep(0.3, -0.5, s.y);\n"
        "    col += vec3(0.95, 0.97, 1.0) * (glare * 0.075 + streak * 0.05);\n"
        /* the plastic bezel: dark, lit from above, with a lip at the glass */
        "    float shade = 0.85 + 0.3 * (0.5 - 0.5 * c.y);\n"
        "    vec3 bezel = vec3(0.085, 0.08, 0.075) * shade;\n"
        "    bezel += vec3(0.05) * smoothstep(0.05, 0.0, tube_d) * (1.0 - tube_a);\n"
        "    bezel *= mix(0.6, 1.0, smoothstep(0.0, -0.03, set_d));\n"
        "    vec3 rgb = mix(bezel, col, tube_a);\n"
        "    fragColor = vec4(rgb * set_a, set_a);\n"
        "}\n";

    GLuint v = fixnes_compile_shader(GL_VERTEX_SHADER, vs);
    GLuint f = fixnes_compile_shader(GL_FRAGMENT_SHADER, fs);
    GLint ok = 0;

    fixnes_crt_shader = glCreateProgram();
    glAttachShader(fixnes_crt_shader, v);
    glAttachShader(fixnes_crt_shader, f);
    glLinkProgram(fixnes_crt_shader);
    glDeleteShader(v);
    glDeleteShader(f);
    glGetProgramiv(fixnes_crt_shader, GL_LINK_STATUS, &ok);
    if (!ok) {
        char buf[512];
        glGetProgramInfoLog(fixnes_crt_shader, sizeof(buf), NULL, buf);
        printf("[fixNES] TV shader link error: %s\n", buf);
        glDeleteProgram(fixnes_crt_shader);
        fixnes_crt_shader = 0; /* the plain picture instead */
        return;
    }
    fixnes_crt_tex = glGetUniformLocation(fixnes_crt_shader, "tex");
    fixnes_crt_out = glGetUniformLocation(fixnes_crt_shader, "out_px");
}

static void fixnes_init_gl(void) {
    const char *vs =
        PC_GLSL_HEADER
        "layout(location=0) in vec2 pos;\n"
        "layout(location=1) in vec2 uv;\n"
        "out vec2 v_uv;\n"
        "void main() { gl_Position = vec4(pos, 0, 1); v_uv = uv; }\n";
    const char *fs =
        PC_GLSL_HEADER
        "in vec2 v_uv;\n"
        "out vec4 fragColor;\n"
        "uniform sampler2D tex;\n"
#ifdef __ANDROID__
        /* GLES lacks UNSIGNED_SHORT_5_6_5_REV. Upload the same 16-bit pixels
         * as ordinary 565 and reverse red/blue in the sampler, without a
         * per-frame CPU conversion or changing fixNES's framebuffer. */
        "void main() { fragColor = texture(tex, v_uv).bgra; }\n";
#else
        "void main() { fragColor = texture(tex, v_uv); }\n";
#endif

    GLuint v = fixnes_compile_shader(GL_VERTEX_SHADER, vs);
    GLuint f = fixnes_compile_shader(GL_FRAGMENT_SHADER, fs);
    fixnes_shader = glCreateProgram();
    glAttachShader(fixnes_shader, v);
    glAttachShader(fixnes_shader, f);
    glLinkProgram(fixnes_shader);
    glDeleteShader(v);
    glDeleteShader(f);

    float quad[] = {
        -1, -1,  0, 1,
         1, -1,  1, 1,
         1,  1,  1, 0,
        -1, -1,  0, 1,
         1,  1,  1, 0,
        -1,  1,  0, 0,
    };
    glGenVertexArrays(1, &fixnes_vao);
    glGenBuffers(1, &fixnes_vbo);
    glBindVertexArray(fixnes_vao);
    glBindBuffer(GL_ARRAY_BUFFER, fixnes_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (void*)8);
    glBindVertexArray(0);

    fixnes_tex_uniform = glGetUniformLocation(fixnes_shader, "tex");

    fixnes_init_crt(vs);

    glGenTextures(1, &fixnes_texture);
    glBindTexture(GL_TEXTURE_2D, fixnes_texture);
    if (g_pc_profile_enabled) pc_profiler_add_count_texture_bind_slow();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

/* ======================================================================
 * Audio buffer capture — convert fixNES APU output to stereo s16 for
 * the game's audio system
 * ====================================================================== */
#define FIXNES_AUDIO_BUF_SIZE 2048
static int16_t fixnes_audio_buf[FIXNES_AUDIO_BUF_SIZE * 2]; /* stereo */
static int fixnes_audio_pos = 0;

static void fixnes_capture_audio(void) {
    uint32_t buf_size = apuGetBufSize();
    if (buf_size == 0) return;

    uint8_t *raw = apuGetBuf();
    if (!raw) return;

    /* fixNES APU outputs stereo int16_t samples (L,R interleaved).
     * curBufPos advances by 2 per sample, so buf_size = curBufPos * 2 bytes.
     * Total stereo frames = buf_size / (2 * sizeof(int16_t)). */
    int16_t *src = (int16_t *)raw;
    int num_frames = buf_size / (2 * sizeof(int16_t)); /* stereo frames */

    /* Downsample from fixNES APU frequency to game's 32kHz audio output */
    #define FIXNES_OUTPUT_RATE 32000
    int target_frames = FIXNES_OUTPUT_RATE / 60;
    if (target_frames > FIXNES_AUDIO_BUF_SIZE)
        target_frames = FIXNES_AUDIO_BUF_SIZE;

    fixnes_audio_pos = 0;
    if (num_frames > 0) {
        for (int i = 0; i < target_frames; i++) {
            int src_frame = (int)((int64_t)i * num_frames / target_frames);
            if (src_frame >= num_frames) src_frame = num_frames - 1;
            fixnes_audio_buf[fixnes_audio_pos * 2 + 0] = src[src_frame * 2 + 0]; /* L */
            fixnes_audio_buf[fixnes_audio_pos * 2 + 1] = src[src_frame * 2 + 1]; /* R */
            fixnes_audio_pos++;
        }
    }

    if (fixnes_audio_pos > 0) {
        AIInitDMA((uint32_t)(uintptr_t)fixnes_audio_buf, fixnes_audio_pos * 4);
    }
}

/* ======================================================================
 * Public API
 * ====================================================================== */

void pc_fixnes_init(uint8_t *ines_data, int ines_size) {
    /* Reset all state */
    nesPAL = false;
    nesPause = false;
    nesEmuNSFPlayback = false;
    emuSaveEnabled = false;
    emuFdsHasSideB = false;
    emuSkipFrame = false;
    m30_flashable = false;
    m30_singlescreen = false;
    m32_singlescreen = false;
    m78_m78a = false;
    ppuMapper5 = false;
    emuInitialNT = NT_UNKNOWN;
    fixnes_initialized = 0;

    /* Free any previous allocation */
    if (emuPrgRAM) {
        free(emuPrgRAM);
        emuPrgRAM = NULL;
    }

    /* Store ROM pointer */
    emuNesROM = ines_data;
    emuNesROMsize = (uint32_t)ines_size;

    /* Parse iNES header */
    if (ines_size < 16)
        return;

    uint8_t mapper = ((emuNesROM[6] & 0xF0) >> 4) | ((emuNesROM[7] & 0xF0));
    emuSaveEnabled = (emuNesROM[6] & (1<<1)) != 0;
    bool trainer = (emuNesROM[6] & (1<<2)) != 0;
    uint32_t ROMsize = emuNesROMsize - 16;
    uint32_t prgROMsize = emuNesROM[4] * 0x4000;
    if (prgROMsize > ROMsize)
        prgROMsize = ROMsize;
    ROMsize -= prgROMsize;
    uint32_t chrROMsize = emuNesROM[5] * 0x2000;
    if (prgROMsize == 0) {
        prgROMsize = ROMsize;
        if (chrROMsize)
            chrROMsize = 0;
    } else if (chrROMsize > ROMsize) {
        chrROMsize = ROMsize;
    }

    /* Allocate PRG RAM */
    if (mapper == 5)
        emuPrgRAMsize = 0x10000;
    else {
        emuPrgRAMsize = emuNesROM[8] * 0x2000;
        if (emuPrgRAMsize == 0) emuPrgRAMsize = 0x2000;
    }
    emuPrgRAM = malloc(emuPrgRAMsize);
    memset(emuPrgRAM, 0, emuPrgRAMsize);

    uint8_t *prgROM = emuNesROM + 16;
    if (trainer) prgROM += 512;

    uint8_t *chrROM = NULL;
    if (chrROMsize) {
        chrROM = emuNesROM + 16 + prgROMsize;
        if (trainer) chrROM += 512;
    }

    /* Initialize fixNES subsystems */
    apuInitBufs();
    cpuInit();
    ppuInit();
    memInit();
    apuInit();
    inputInit();

    /* Set nametable mirroring */
    if (emuNesROM[6] & 8) {
        emuInitialNT = NT_4SCREEN;
        ppuSetNameTbl4Screen();
    } else if (emuNesROM[6] & 1) {
        emuInitialNT = NT_VERTICAL;
        ppuSetNameTblVertical();
    } else {
        emuInitialNT = NT_HORIZONTAL;
        ppuSetNameTblHorizontal();
    }

    if (mapper == 5)
        ppuMapper5 = true;

    /* Initialize mapper */
    if (!mapperInit(mapper, prgROM, prgROMsize, emuPrgRAM, emuPrgRAMsize, chrROM, chrROMsize))
        return;

    cpuCycleTimer = nesPAL ? 16 : 12;
    vrc7CycleTimer = 432 / cpuCycleTimer;
    fixnes_initialized = 1;

    memset(textureImage, 0, sizeof(textureImage));
    fixnes_audio_pos = 0;
}

void pc_fixnes_write_wram(unsigned int ofs, const uint8_t *data, unsigned int size) {
    /* Targeted write to fixNES internal RAM — used by update_highscore_raw
     * to inject saved high scores into the running NES game. */
    uint8_t *mem = memGetMainMem();
    if (mem && data && ofs + size <= 0x800)
        memcpy(mem + ofs, data, size);
}

void pc_fixnes_sync_wram(uint8_t *dst_wram) {
    /* Copy fixNES internal 2KB RAM → ksNes sp->wram so
     * nesinfo_update_highscore can detect high-score changes. */
    uint8_t *src = memGetMainMem();
    if (src && dst_wram)
        memcpy(dst_wram, src, 0x800);
}

void pc_fixnes_reset(void) {
    // Console soft reset (L+R+Start)
    if (fixnes_initialized)
        ppuSoftReset();
}

void pc_fixnes_set_input(uint8_t buttons) {
    /* buttons: bit0=A, bit1=B, bit2=Select, bit3=Start,
     *          bit4=Up, bit5=Down, bit6=Left, bit7=Right
     * fixNES inValReads[]: index 0=A, 1=B, 2=Select, ... 7=Right */
    for (int i = 0; i < 8; i++)
        inValReads[i] = (buttons >> i) & 1;
}

uint16_t *pc_fixnes_frame(void) {
    if (!fixnes_initialized) return textureImage;

    /* Run one full NES frame: cycle CPU/PPU/APU until ppuDrawDone() */
    while (1) {
        if (!cpuCycle())
            break; /* CPU halted */
        ppuCycle();
        apuCycle();
        mapperCycle();
        if (ppuDrawDone()) {
            /* Frame complete — capture audio BEFORE apuUpdate resets curBufPos */
            fixnes_capture_audio();
            apuUpdate();
            break;
        }
    }

    return textureImage;
}

void pc_fixnes_cleanup(void) {
    /* Free APU output buffers */
    apuDeinitBufs();

    /* Free PRG RAM */
    if (emuPrgRAM) {
        free(emuPrgRAM);
        emuPrgRAM = NULL;
    }

    /* Don't free emuNesROM — it's owned by the famicom system, not us. famicom_cleanup frees this, this is NOT a memory leak. */
    emuNesROM = NULL;
    emuNesROMsize = 0;

    fixnes_initialized = 0;

    /* Restore game's GL state — NES emulator used its own shader/VAO */
    pc_gx_restore_after_nes();
}

void pc_fixnes_render_frame(uint16_t *fb) {
    pc_gx_draw_pending(); /* NES uses its own GL pipeline */
    if (!fixnes_shader) fixnes_init_gl();

    /* VR: the NES frame becomes the UI panel content */
    pc_vr_nes_begin_draw();

    /* Upload framebuffer — fixNES outputs RGB565 with COL_TEX_BSWAP
     * (R in low bits) — upload with GL_UNSIGNED_SHORT_5_6_5_REV.
     * Skip top 8 rows (often garbage), show 224 lines. */
    glBindTexture(GL_TEXTURE_2D, fixnes_texture);
    if (g_pc_profile_enabled) pc_profiler_add_count_texture_bind_slow();
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 256, 224, 0,
#ifdef __ANDROID__
                 GL_RGB, GL_UNSIGNED_SHORT_5_6_5, fb + 256 * 8);
#else
                 GL_RGB, GL_UNSIGNED_SHORT_5_6_5_REV, fb + 256 * 8);
#endif

    /* VR room: the TV, over the room (the panel stays see-through around it) */
    if (g_pc_nes_in_room && fixnes_crt_shader && pc_vr_active()) {
        int ui_w = g_pc_target_w;
        int ui_h = g_pc_target_h;
        int tv_w = ui_w * 94 / 100;
        int tv_h = tv_w * 3 / 4;

        if (tv_h > ui_h * 94 / 100) {
            tv_h = ui_h * 94 / 100;
            tv_w = tv_h * 4 / 3;
        }
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glDisable(GL_SCISSOR_TEST);
        glViewport((ui_w - tv_w) / 2, (ui_h - tv_h) / 2, tv_w, tv_h);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glUseProgram(fixnes_crt_shader);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fixnes_texture); /* the upload used whatever unit was active */
        glUniform1i(fixnes_crt_tex, 0);
        glUniform2f(fixnes_crt_out, (float)tv_w, (float)tv_h);
        glBindVertexArray(fixnes_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        pc_vr_nes_end_draw();
        pc_gx_restore_after_nes(); /* the room's GX draws on after this */
        return;
    }

    /* 0 = stretch to window, 1 = centered 4:3 with pillar/letterbox. */
    int win_w = g_pc_target_w;
    int win_h = g_pc_target_h;
    int vp_w, vp_h, vp_x, vp_y;
    if (pc_settings_get_nes_aspect() == 0) {
        vp_w = win_w; vp_h = win_h; vp_x = 0; vp_y = 0;
    } else if (win_w * 3 > win_h * 4) {
        vp_h = win_h;
        vp_w = (win_h * 4) / 3;
        vp_x = (win_w - vp_w) / 2;
        vp_y = 0;
    } else {
        vp_w = win_w;
        vp_h = (win_w * 3) / 4;
        vp_x = 0;
        vp_y = (win_h - vp_h) / 2;
    }

    /* Clear full window first so the bars are black, not stale pixels. */
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, win_w, win_h);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glViewport(vp_x, vp_y, vp_w, vp_h);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUseProgram(fixnes_shader);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fixnes_texture);
    if (g_pc_profile_enabled) pc_profiler_add_count_texture_bind_slow();
    glUniform1i(fixnes_tex_uniform, 0);
    glBindVertexArray(fixnes_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glViewport(0, 0, win_w, win_h);

    pc_vr_nes_end_draw();
}

/* VR room (pc_nes_room.c): the NES keeps its own 60.1 Hz while the headset
 * runs at its rate. How many NES frames are due since the last call; reset
 * starts the clock. Behind by more than a few frames (a hitch, a loading
 * pause), the NES skips ahead instead of rushing to catch up. */
int pc_fixnes_frames_due(int reset) {
    static Uint64 last;
    static double owed;
    const double nes_hz = 60.0988;
    Uint64 now = SDL_GetPerformanceCounter();
    int n;

    if (reset || last == 0) {
        last = now;
        owed = 1.0; /* a picture at once */
    } else {
        owed += (double)(now - last) * nes_hz / (double)SDL_GetPerformanceFrequency();
        last = now;
    }
    if (owed > 4.0) owed = 1.0;
    n = (int)owed;
    owed -= n;
    return n;
}

/* The panel is cleared every headset frame: draw the last NES picture again
 * when no NES frame was due. */
void pc_fixnes_render_last(void) {
    if (fixnes_initialized) pc_fixnes_render_frame(textureImage);
}
