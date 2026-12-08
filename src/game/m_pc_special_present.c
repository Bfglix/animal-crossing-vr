/* PC port: special gifts at the post office's e-Reader Transfer Machine.
 * Mails the e-Reader NES games (Ice Climber, Mario Bros., Super Mario Bros.,
 * The Legend of Zelda) to the player's house. The e-Reader link does not
 * exist in the port, and Tom Nook's code check refuses these for every code
 * type, so this is the way in. Secret-code items stay with Tom Nook.
 * The letter is built like the e-Reader letter in ac_pterminal.c, and the
 * machine's menus are port-only messages built here (see m_msg_main.c_inc). */
#ifdef TARGET_PC

#include "pc_special_present.h"

#include "m_common_data.h"
#include "m_house.h"
#include "m_item_name.h"
#include "m_mail.h"
#include "m_npc.h"
#include "m_post_office.h"
#include "m_private.h"
#include "m_room_type.h"
#include "m_scene_table.h"
#include "m_font.h"
#include "m_choice.h"
#include "m_msg.h"

#include <stdio.h>
#include <string.h>

#define PC_SP_MAX 32

static mActor_name_t pc_sp_items[PC_SP_MAX];
static int pc_sp_num = -1;

/* Only the e-Reader NES games: Tom Nook's code check refuses them for every
 * code type. Website NES games (FAMICOM_CODE) and Nintendo code items
 * (NINTENDO_CODE) stay redeemable with secret codes at Nook's, as on the GameCube. */
static int pc_sp_is_code_only(int birth) {
    return birth == mRmTp_BIRTH_TYPE_FAMICOM_EREADER;
}

static void pc_sp_build_list(void) {
    int i;

    if (pc_sp_num >= 0) {
        return;
    }

    pc_sp_num = 0;
    for (i = 0; i < FTR_NUM && pc_sp_num < PC_SP_MAX; i++) {
        if (pc_sp_is_code_only(mRmTp_FurnitureIdx2FurnitureKind(i))) {
            pc_sp_items[pc_sp_num] = mRmTp_FtrIdx2FtrItemNo(i, mRmTp_DIRECT_SOUTH);
            pc_sp_num++;
        }
    }
}

static int pc_sp_ready(void) {
    Private_c* priv;

    switch (Save_Get(scene_no)) {
        case SCENE_TITLE_DEMO:
        case SCENE_START_DEMO:
        case SCENE_START_DEMO2:
        case SCENE_PLAYERSELECT:
        case SCENE_PLAYERSELECT_2:
        case SCENE_PLAYERSELECT_3:
        case SCENE_PLAYERSELECT_SAVE:
        case SCENE_EVENT_ANNOUNCEMENT:
            return 0;
    }

    priv = Common_Get(now_private);
    if (priv == NULL || Common_Get(player_no) >= mPr_FOREIGNER) {
        return 0;
    }

    return !mPr_NullCheckPersonalID(&priv->player_ID);
}

int pc_sp_count(void) {
    pc_sp_build_list();
    return pc_sp_num;
}

static void pc_sp_put_text(u8* dst, int size, const char* text) {
    int i;

    for (i = 0; i < size && text[i] != '\0'; i++) {
        dst[i] = (text[i] == '\n') ? CHAR_NEW_LINE : (u8)text[i];
    }
}

static void pc_sp_make_mail(Mail_c* mail, mActor_name_t item) {
    static const char header[] = "Dear ,";
    static const char body[] = "Here is a special gift that\n"
                               "once came on an e-Reader\n"
                               "card.\n"
                               "Please take good care of it!";
    static const char footer[] = "Tom Nook";
    Private_c* priv = Common_Get(now_private);
    u8 sender[ANIMAL_NAME_LEN];

    mMl_clear_mail(mail);
    pc_sp_put_text(mail->content.header, MAIL_HEADER_LEN, header);
    pc_sp_put_text(mail->content.body, MAIL_BODY_LEN, body);
    pc_sp_put_text(mail->content.footer, MAIL_FOOTER_LEN, footer);
    mail->content.header_back_start = 5; /* the name goes after "Dear " */
    mail->content.paper_type = 0;
    mail->content.font = mMl_FONT_RECV;
    mail->content.mail_type = mMl_TYPE_SPNPC_PASSWORD;
    mail->present = item;

    memset(sender, CHAR_SPACE, sizeof(sender));
    mNpc_GetActorWorldName(sender, SP_NPC_SHOP_MASTER);
    mail->header.recipient.personalID = priv->player_ID;
    mail->header.recipient.type = mMl_NAME_TYPE_PLAYER;
    memcpy(mail->header.sender.personalID.player_name, sender, PLAYER_NAME_LEN);
    mail->header.sender.type = mMl_NAME_TYPE_NPC;
}

int pc_sp_deliver_mail(Mail_c* mail) {
    mHm_hs_c* home = Save_GetPointer(homes[mHS_get_arrange_idx(Common_Get(player_no) & 3)]);
    int slot = mMl_chk_mail_free_space(home->mailbox, HOME_MAILBOX_SIZE);

    if (slot != -1) {
        mMl_copy_mail(&home->mailbox[slot], mail);
        return PC_SP_MAILBOX;
    }
    /* Mailbox full: the post office keeps it and delivers it later. */
    if (mPO_receipt_proc(mail, mPO_SENDTYPE_MAIL)) {
        return PC_SP_POST_OFFICE;
    }
    return PC_SP_FULL;
}

int pc_sp_send(int index) {
    static Mail_c mail;
    int res;

    pc_sp_build_list();
    if (index < 0 || index >= pc_sp_num || !pc_sp_ready()) {
        return PC_SP_NOT_READY;
    }

    pc_sp_make_mail(&mail, pc_sp_items[index]);
    res = pc_sp_deliver_mail(&mail);
    if (res == PC_SP_MAILBOX) {
        printf("[SpecialPresent] mailed item %04X to the house mailbox\n", pc_sp_items[index]);
    } else if (res == PC_SP_POST_OFFICE) {
        printf("[SpecialPresent] mailbox full, item %04X held at the post office\n", pc_sp_items[index]);
    } else {
        printf("[SpecialPresent] mailbox and post office full, item %04X not sent\n", pc_sp_items[index]);
    }
    return res;
}

/* --- Gift list paging: 4 gifts per page, then "More..." and "Quit". --- */

#define PC_SP_PAGE_SIZE 4

static int pc_sp_page = 0;
static int pc_sp_page_items[PC_SP_PAGE_SIZE];
static int pc_sp_page_item_num = 0;
static int pc_sp_page_has_more = FALSE;

void pc_sp_list_reset(void) {
    pc_sp_page = 0;
}

void pc_sp_list_next_page(void) {
    int pages;

    pc_sp_build_list();
    pages = (pc_sp_num + PC_SP_PAGE_SIZE - 1) / PC_SP_PAGE_SIZE;
    pc_sp_page = (pages > 0) ? (pc_sp_page + 1) % pages : 0;
}

int pc_sp_list_pick(int choice) {
    if (choice >= 0 && choice < pc_sp_page_item_num) {
        return pc_sp_page_items[choice];
    }

    if (pc_sp_page_has_more && choice == pc_sp_page_item_num) {
        return PC_SP_PICK_MORE;
    }

    return PC_SP_PICK_QUIT;
}

void pc_sp_set_item_str(int index) {
    u8 name[mIN_ITEM_NAME_LEN];

    pc_sp_build_list();
    if (index < 0 || index >= pc_sp_num) {
        return;
    }

    memset(name, CHAR_SPACE, sizeof(name));
    mIN_copy_name_str(name, pc_sp_items[index]);
    mMsg_SET_ITEM_STR(mMsg_ITEM_STR0, name, mIN_ITEM_NAME_LEN);
}

/* --- Port-only messages, in the disc's message format: game charset text
 * (printable ASCII matches it), 0xCD for a new line, 0x7F + code for
 * control codes. Layout copied from the machine's own message 15854. --- */

typedef struct {
    u8* buf;
    int len;
    int max;
} pc_sp_writer_c;

static void pc_sp_byte(pc_sp_writer_c* w, u8 c) {
    if (w->len < w->max) {
        w->buf[w->len] = c;
    }
    w->len++;
}

static void pc_sp_text(pc_sp_writer_c* w, const char* text) {
    for (; *text != '\0'; text++) {
        pc_sp_byte(w, (*text == '\n') ? CHAR_NEW_LINE : (u8)*text);
    }
}

static void pc_sp_code(pc_sp_writer_c* w, u8 code) {
    pc_sp_byte(w, CHAR_CONTROL_CODE);
    pc_sp_byte(w, code);
}

static void pc_sp_pause(pc_sp_writer_c* w, u8 frames) {
    pc_sp_code(w, mFont_CONT_CODE_CURSOR_SET_TIME);
    pc_sp_byte(w, frames);
}

/* "e-Reader Transfer Machine" in the machine's own highlight colour. */
static void pc_sp_machine_name(pc_sp_writer_c* w) {
    static const char name[] = "e-Reader Transfer Machine";

    pc_sp_code(w, mFont_CONT_CODE_SET_COLOR_CHAR);
    pc_sp_byte(w, 0xE1);
    pc_sp_byte(w, 0x1E);
    pc_sp_byte(w, 0xD7);
    pc_sp_byte(w, (u8)(sizeof(name) - 1));
    pc_sp_text(w, name);
}

/* Shows the choices set at load time, no B, then continues straight on. */
static void pc_sp_open_choice(pc_sp_writer_c* w) {
    pc_sp_code(w, mFont_CONT_CODE_SELECT_NO_B);
    pc_sp_code(w, mFont_CONT_CODE_BUTTON);
    pc_sp_code(w, mFont_CONT_CODE_SET_SELECT_WINDOW);
    pc_sp_code(w, mFont_CONT_CODE_SET_FORCE_NEXT);
    pc_sp_byte(w, CHAR_NEW_LINE);
    pc_sp_code(w, mFont_CONT_CODE_CONTINUE);
}

static void pc_sp_custom_choice(u8* dst, const char* text) {
    int i;

    memset(dst, CHAR_SPACE, mChoice_CHOICE_STRING_LEN);
    for (i = 0; i < mChoice_CHOICE_STRING_LEN && text[i] != '\0'; i++) {
        dst[i] = (u8)text[i];
    }
}

static void pc_sp_set_choices(u8 (*str)[mChoice_CHOICE_STRING_LEN], int num) {
    mChoice_c* choice = mChoice_Get_base_window_p();
    u8* p[mChoice_CHOICE_NUM];
    int i;

    for (i = 0; i < mChoice_CHOICE_NUM; i++) {
        p[i] = (i < num) ? str[i] : NULL;
    }

    mChoice_Set_choice_data(choice, p[0], mChoice_CHOICE_STRING_LEN, p[1], mChoice_CHOICE_STRING_LEN, p[2],
                            mChoice_CHOICE_STRING_LEN, p[3], mChoice_CHOICE_STRING_LEN, p[4],
                            mChoice_CHOICE_STRING_LEN, p[5], mChoice_CHOICE_STRING_LEN);
}

static void pc_sp_menu_choices(void) {
    static u8 str[4][mChoice_CHOICE_STRING_LEN];
    mChoice_c* choice = mChoice_Get_base_window_p();

    pc_sp_custom_choice(str[PC_SP_MENU_GIFTS], "Special gifts");
    mChoice_Load_ChoseStringFromRom(choice, str[PC_SP_MENU_READ_CARD], 0x243, NULL);    /* Read card */
    mChoice_Load_ChoseStringFromRom(choice, str[PC_SP_MENU_PREP_EREADER], 0x245, NULL); /* Prep e-Reader */
    mChoice_Load_ChoseStringFromRom(choice, str[PC_SP_MENU_QUIT], 0x29, NULL);          /* Maybe not... */
    pc_sp_set_choices(str, 4);
}

static void pc_sp_list_choices(void) {
    static u8 str[mChoice_CHOICE_NUM][mChoice_CHOICE_STRING_LEN];
    int first;
    int num = 0;
    int i;

    pc_sp_build_list();
    first = pc_sp_page * PC_SP_PAGE_SIZE;
    if (first >= pc_sp_num) {
        pc_sp_page = 0;
        first = 0;
    }

    pc_sp_page_item_num = 0;
    for (i = first; i < pc_sp_num && pc_sp_page_item_num < PC_SP_PAGE_SIZE; i++) {
        memset(str[num], CHAR_SPACE, mChoice_CHOICE_STRING_LEN);
        mIN_copy_name_str(str[num], pc_sp_items[i]);
        pc_sp_page_items[pc_sp_page_item_num++] = i;
        num++;
    }

    pc_sp_page_has_more = pc_sp_num > PC_SP_PAGE_SIZE;
    if (pc_sp_page_has_more) {
        pc_sp_custom_choice(str[num++], "More...");
    }
    pc_sp_custom_choice(str[num++], "Quit");
    pc_sp_set_choices(str, num);
}

int pc_sp_msg_load(int index, unsigned char* buf, int max) {
    pc_sp_writer_c w;

    w.buf = buf;
    w.len = 0;
    w.max = max;

    switch (index) {
        case PC_MSG_TERM_MENU:
            pc_sp_text(&w, "Welcome, ");
            pc_sp_code(&w, mFont_CONT_CODE_PUT_STRING_PLAYER_NAME);
            pc_sp_text(&w, ".");
            pc_sp_pause(&w, 0x0C);
            pc_sp_text(&w, "\nThank you for using the\n");
            pc_sp_machine_name(&w);
            pc_sp_text(&w, ".");
            pc_sp_code(&w, mFont_CONT_CODE_BUTTON);
            pc_sp_byte(&w, CHAR_NEW_LINE);
            pc_sp_code(&w, mFont_CONT_CODE_CLEAR);
            pc_sp_text(&w, "Special gifts that once came\non e-Reader cards can be\nsent to your home.");
            pc_sp_pause(&w, 0x08);
            pc_sp_text(&w, "\nWhat would you like to do?");
            pc_sp_open_choice(&w);
            pc_sp_menu_choices();
            break;

        case PC_MSG_TERM_LIST:
            pc_sp_text(&w, "Which special gift should\nI send to your home?");
            pc_sp_open_choice(&w);
            pc_sp_list_choices();
            break;

        case PC_MSG_TERM_SENT:
            pc_sp_text(&w, "I have mailed the\n");
            pc_sp_code(&w, mFont_CONT_CODE_PUT_STRING_ITEM0);
            pc_sp_text(&w, " to your\nhome.");
            pc_sp_pause(&w, 0x0C);
            pc_sp_text(&w, " Please check your\nmailbox.");
            pc_sp_byte(&w, CHAR_NEW_LINE);
            pc_sp_code(&w, mFont_CONT_CODE_CONTINUE);
            break;

        case PC_MSG_TERM_LATER:
            pc_sp_text(&w, "Your mailbox is full,");
            pc_sp_pause(&w, 0x08);
            pc_sp_text(&w, " so the\npost office will deliver the\n");
            pc_sp_code(&w, mFont_CONT_CODE_PUT_STRING_ITEM0);
            pc_sp_text(&w, " later.");
            pc_sp_byte(&w, CHAR_NEW_LINE);
            pc_sp_code(&w, mFont_CONT_CODE_CONTINUE);
            break;

        case PC_MSG_TERM_FULL:
            pc_sp_text(&w, "Unfortunately,");
            pc_sp_pause(&w, 0x04);
            pc_sp_text(&w, " your mailbox and\nthe post office are both full.");
            pc_sp_code(&w, mFont_CONT_CODE_BUTTON);
            pc_sp_byte(&w, CHAR_NEW_LINE);
            pc_sp_code(&w, mFont_CONT_CODE_CLEAR);
            pc_sp_text(&w, "Please come back");
            pc_sp_pause(&w, 0x08);
            pc_sp_text(&w, " after you\nhave cleaned out your\nmailbox.");
            pc_sp_byte(&w, CHAR_NEW_LINE);
            pc_sp_code(&w, mFont_CONT_CODE_LAST);
            break;

        default:
            return 0;
    }

    if (w.len > max) {
        printf("[SpecialPresent] message %04X too long (%d bytes)\n", index, w.len);
        return 0;
    }

    return w.len;
}

#endif /* TARGET_PC */
