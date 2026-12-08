/* Special gifts at the post office's e-Reader Transfer Machine: mails the
 * e-Reader NES games (no secret code can give them) to the player's house.
 * Game side: src/game/m_pc_special_present.c, used by src/actor/ac_pterminal.c
 * and the message loader (m_msg_main.c_inc). */
#ifndef PC_SPECIAL_PRESENT_H
#define PC_SPECIAL_PRESENT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Port-only message ids, above the disc's MSG_MAX (0x3F91). */
#define PC_MSG_BASE 0x7000
#define PC_MSG_IS_PORT(idx) ((idx) >= PC_MSG_BASE && (idx) < PC_MSG_BASE + 0x100)

enum {
    PC_MSG_TERM_MENU = PC_MSG_BASE, /* machine welcome + first choice */
    PC_MSG_TERM_LIST,               /* one page of gifts */
    PC_MSG_TERM_SENT,               /* mailed to the house */
    PC_MSG_TERM_LATER,              /* mailbox full, post office keeps it */
    PC_MSG_TERM_FULL,               /* mailbox and post office full */
};

/* First-menu choices on the machine. */
enum {
    PC_SP_MENU_GIFTS = 0,
    PC_SP_MENU_READ_CARD,
    PC_SP_MENU_PREP_EREADER,
    PC_SP_MENU_QUIT,
};

enum {
    PC_SP_NOT_READY = 0,   /* no town loaded or no house */
    PC_SP_MAILBOX = 1,     /* in the house mailbox now */
    PC_SP_POST_OFFICE = 2, /* mailbox full: the post office delivers it later */
    PC_SP_FULL = 3,        /* mailbox and post office full: not sent */
};

/* pc_sp_list_pick results besides an item index. */
#define PC_SP_PICK_MORE (-1)
#define PC_SP_PICK_QUIT (-2)

int pc_sp_count(void);
int pc_sp_send(int index);

/* Puts a letter in the current player's house mailbox, or with the post
 * office when it is full: PC_SP_MAILBOX, PC_SP_POST_OFFICE or PC_SP_FULL. */
struct mail_s; /* Mail_c, m_mail.h */
int pc_sp_deliver_mail(struct mail_s* mail);

/* Secret codes by letter (src/game/m_pc_code_letters.c): on the player's
 * second day, an anonymous note and letters with Tom Nook's codes for this
 * player and town. Call every player update; it does its work once a day. */
void pc_code_letters_update(void);

/* Gift list paging for the machine. */
void pc_sp_list_reset(void);
void pc_sp_list_next_page(void);
int pc_sp_list_pick(int choice); /* item index, PC_SP_PICK_MORE or PC_SP_PICK_QUIT */
void pc_sp_set_item_str(int index); /* item name into the message's ITEM0 slot */

/* Builds a port-only message into buf, and sets its choices.
 * Returns the byte count, or 0 if the id is unknown. */
int pc_sp_msg_load(int index, unsigned char* buf, int max);

#ifdef __cplusplus
}
#endif

#endif /* PC_SPECIAL_PRESENT_H */
