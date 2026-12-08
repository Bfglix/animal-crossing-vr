/* PC port, VR: NES games played in the room. On the GameCube, choosing to
 * play an NES console fades to black, tears the room scene down and runs
 * the emulator as its own game; quitting rebuilds the room. In VR that
 * leaves you in darkness with a floating screen. Here the room scene stays:
 * the emulator runs inside it, its picture on the floating UI panel (the
 * menus' place) through an old-TV look (pc_nes_fixnes.c), and the room
 * keeps rendering around it. Quitting (L+R+Z, or L+R+X+Y, as on the disc)
 * shuts the emulator down and hands the room back, which then saves the
 * NES data with its usual message.
 *
 * Flow: goto_emu_game -> pc_nes_room_start (instead of the fade). Each
 * play frame, pc_nes_room_update (play_main): audio hand-over, emulator
 * start, the quit check, and the pads kept from the room. Each rendered
 * frame, pc_nes_room_render (graph.c, after the 3D eye passes and before
 * the panel is composited): the NES frames due, drawn onto the panel. */
#ifdef TARGET_PC

#include "pc_nes_room.h"

#include "Famicom/famicom.h"
#include "Famicom/famicomPriv.h"
#include "audio.h"
#include "game.h"
#include "m_bgm.h"
#include "m_common_data.h"
#include "m_event.h"
#include "m_play.h"
#include "m_player.h"
#include "m_player_lib.h"
#include "m_name_table.h"
#include "m_private.h"
#include "m_scene_table.h"
#include "pc_fp_camera.h"
#include "pc_vr.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int g_pc_nes_active; /* pc_pause_menu.c: no pause menu while set */
int g_pc_nes_in_room = 0;   /* famicom.cpp: no video-mode switches or GX draw */

/* pc_nes_fixnes.c: real-time pacing and the last frame again */
extern int pc_fixnes_frames_due(int reset);
extern void pc_fixnes_render_last(void);

enum {
    PC_NR_IDLE,
    PC_NR_AUDIO, /* waiting for the audio to switch to the NES */
    PC_NR_RUN,
};

static int pc_nr_state = PC_NR_IDLE;
static int pc_nr_rom;
static int pc_nr_audio_wait;

/* --- The emulator's own memory: the room keeps the game's heaps. --- */

#define PC_NR_HEAP_BUDGET 0x800000 /* what the emulator is told is free */

typedef struct {
    void* block; /* what malloc returned */
    int size;
} pc_nr_hdr_c;

static int pc_nr_used;

static void* pc_nr_malloc_align(size_t size, u32 align) {
    u8* block;
    uintptr_t p;
    pc_nr_hdr_c* h;

    if (align < 16) align = 16;
    block = (u8*)malloc(size + align + sizeof(pc_nr_hdr_c));
    if (block == NULL) return NULL;
    p = ((uintptr_t)block + sizeof(pc_nr_hdr_c) + align - 1) & ~(uintptr_t)(align - 1);
    h = (pc_nr_hdr_c*)p - 1;
    h->block = block;
    h->size = (int)size;
    pc_nr_used += (int)size;
    memset((void*)p, 0xFF, size); /* as the game's allocator */
    return (void*)p;
}

static void pc_nr_free(void* ptr) {
    pc_nr_hdr_c* h;

    if (ptr == NULL) return;
    h = (pc_nr_hdr_c*)ptr - 1;
    pc_nr_used -= h->size;
    free(h->block);
}

static int pc_nr_block_size(void* ptr) {
    return ptr != NULL ? ((pc_nr_hdr_c*)ptr - 1)->size : 0;
}

static int pc_nr_total_free(void) {
    return PC_NR_HEAP_BUDGET - pc_nr_used;
}

static Famicom_MallocInfo pc_nr_malloc = {
    pc_nr_malloc_align,
    pc_nr_free,
    pc_nr_block_size,
    pc_nr_total_free,
};

/* --- --- */

int pc_nes_room_active(void) {
    return pc_nr_state != PC_NR_IDLE;
}

int pc_nes_room_start(GAME* game, int rom) {
    (void)game;
    if (!pc_vr_active() || pc_nr_state != PC_NR_IDLE) {
        return FALSE;
    }
    pc_nr_rom = rom;
    pc_nr_audio_wait = 0;
    pc_nr_state = PC_NR_AUDIO;
    g_pc_nes_active = 1;
    g_pc_nes_in_room = 1;
    sAdo_SubGameStart(); /* on the disc, the room's teardown does this */
    printf("[NESRoom] starting NES game %d in the room\n", rom);
    return TRUE;
}

/* The emulator is gone: give the room back. */
static void pc_nr_finish(GAME* game) {
    sAdo_SubGameEnd();
    /* the room's own music again (m_field_make.c) */
    mBGMPsComp_scene_mode(mEv_CheckFirstIntro() == TRUE ? 10 : 2);
    {
        PLAYER_ACTOR* player = GET_PLAYER_ACTOR((GAME_PLAY*)game);
        int before = mPlib_get_player_actor_main_index(game);

        /* The room held the player (refuse, request priority 34) when the
         * game started; that hold keeps its priority until the scene ends,
         * which on the disc it did. The room stays here: let the hold go,
         * so the player can stand again (and take the save message). */
        if (player != NULL && before == mPlayer_INDEX_REFUSE) {
            player->requested_main_index_priority = mPlayer_REQUEST_PRIORITY_NONE;
            player->requested_main_index_changed = FALSE;
        }
        mPlib_request_main_wait_type3(game);
    }
    g_pc_nes_active = 0;
    g_pc_nes_in_room = 0;
    pc_nr_state = PC_NR_IDLE;
    printf("[NESRoom] back to the room\n");
}

static void pc_nr_stop(GAME* game) {
    if (famicom_cleanup() != 0) {
        Common_Set(my_room_message_control_flags, Common_Get(my_room_message_control_flags) | 2);
    }
    pc_nr_finish(game);
}

void pc_nes_room_update(GAME* game) {
    int i;

    if (pc_nr_state == PC_NR_IDLE) {
        return;
    }

    /* the TV stays in front of you: no turning with the right stick */
    {
        PLAYER_ACTOR* player = GET_PLAYER_ACTOR((GAME_PLAY*)game);

        if (player != NULL) {
            pc_fp_lock_turning(player->actor_class.shape_info.rotation.y);
        }
    }

    switch (pc_nr_state) {

        case PC_NR_AUDIO:
            /* famicom_emu_init waits up to 120 audio frames */
            if (sAdo_SubGameOK() == FALSE && ++pc_nr_audio_wait < 120) {
                break;
            }
            save_game_image = FALSE;
            if (famicom_init(pc_nr_rom, &pc_nr_malloc, Common_Get(player_no)) != 0) {
                printf("[NESRoom] the emulator did not start\n");
                famicom_cleanup();
                Common_Set(my_room_message_control_flags, Common_Get(my_room_message_control_flags) | 1);
                pc_nr_finish(game);
                return;
            }
            pc_fixnes_frames_due(TRUE);
            pc_nr_state = PC_NR_RUN;
            break;

        case PC_NR_RUN:
            /* as famicom_emu_main: the ROM is loaded here (the first time),
             * and the game ends if it cannot be */
            if (famicom_rom_load_check() < 0) {
                printf("[NESRoom] the game could not be loaded\n");
                Common_Set(my_room_message_control_flags, Common_Get(my_room_message_control_flags) | 1);
                pc_nr_stop(game);
                return;
            }
            /* quit, as famicom_emu_main: exactly L+R+Z, or L+R+X+Y */
            for (i = 0; i < 4; i++) {
                u32 combo = game->pads[i].now.button | game->pads[i].on.button;

                if (combo == (BUTTON_L | BUTTON_R | BUTTON_Z) || combo == (BUTTON_L | BUTTON_R | BUTTON_X | BUTTON_Y)) {
                    printf("[NESRoom] quit\n");
                    pc_nr_stop(game);
                    return;
                }
            }
            break;
    }

    /* the NES has the controller: the room sees no input */
    for (i = 0; i < 4; i++) {
        memset(&game->pads[i].now, 0, sizeof(game->pads[i].now));
        memset(&game->pads[i].on, 0, sizeof(game->pads[i].on));
        memset(&game->pads[i].off, 0, sizeof(game->pads[i].off));
        game->pads[i].last = game->pads[i].now;
    }
}

void pc_nes_room_render(void) {
    int n;

    if (pc_nr_state != PC_NR_RUN) {
        return;
    }
    /* the NES runs at its own 60 Hz, whatever the headset's rate; the
     * panel is cleared every frame, so the last picture is drawn again
     * when no NES frame is due */
    n = pc_fixnes_frames_due(FALSE);
    if (n == 0) {
        pc_fixnes_render_last();
        return;
    }
    while (n-- > 0) {
        famicom_1frame();
    }
}

#endif /* TARGET_PC */
