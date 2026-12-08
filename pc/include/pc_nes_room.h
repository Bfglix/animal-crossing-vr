/* VR: NES games played in the room, on the floating panel, instead of a
 * separate emulator scene. src/game/m_pc_nes_room.c. */
#ifndef PC_NES_ROOM_H
#define PC_NES_ROOM_H

#include "game.h"

#ifdef __cplusplus
extern "C" {
#endif

/* goto_emu_game: start the NES in the room (VR only). FALSE: use the
 * disc's way (fade out to the emulator scene). */
int pc_nes_room_start(GAME* game, int rom);
/* Every play frame, before the room moves. */
void pc_nes_room_update(GAME* game);
/* Every rendered frame, after the 3D eye passes, before the panel is shown. */
void pc_nes_room_render(void);
/* An NES game is starting, running or stopping in the room. */
int pc_nes_room_active(void);

extern int g_pc_nes_in_room;

#ifdef __cplusplus
}
#endif

#endif /* PC_NES_ROOM_H */
