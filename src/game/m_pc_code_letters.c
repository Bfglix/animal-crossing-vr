/* PC port: secret codes by letter. On a player's second day (any later
 * calendar day than the first one this port saw them on), an anonymous
 * letter arrives with a friendly note, followed by letters holding Tom
 * Nook's secret codes, two per letter, for every code-only item: the website NES games
 * (FAMICOM codes) and the Nintendo items (e-Reader mini codes). The codes
 * are made with the game's own encoder for this player's own name and
 * town, so Nook accepts them as he would any code.
 *
 * The save has no "first day" per player, so it is kept beside the save, in
 * save/pc_code_letters.txt: one line per player (town id, player id, first
 * day as YYYYMMDD, sent flag). */
#ifdef TARGET_PC

#include "pc_special_present.h"

#include "m_common_data.h"
#include "m_field_info.h"
#include "m_item_name.h"
#include "m_mail.h"
#include "m_mail_password_check.h"
#include "m_private.h"
#include "m_room_type.h"
#include "m_scene_table.h"
#include "m_font.h"
#include "lb_rtc.h"

#include <stdio.h>
#include <string.h>

#define PC_CL_FILE "save/pc_code_letters.txt"
#define PC_CL_MAX_PLAYERS 64
#define PC_CL_MAX_CODES 32
/* A letter shows 6 body lines, 192 pixels wide. A whole code (28
 * characters) is wider than a line, so each code takes 3 lines: the item's
 * name and the code's two halves, as they are typed to Nook. */
#define PC_CL_LETTER_LINES 6
#define PC_CL_CODE_LINES 3
#define PC_CL_CODES_PER_LETTER (PC_CL_LETTER_LINES / PC_CL_CODE_LINES)

typedef struct {
    unsigned land_id;
    unsigned player_id;
    long first_day; /* YYYYMMDD */
    int sent;
} pc_cl_record_c;

static pc_cl_record_c pc_cl_records[PC_CL_MAX_PLAYERS];
static int pc_cl_record_num;

/* Checked once per player and day this session. */
static unsigned pc_cl_checked_land = 0xFFFFFFFF;
static unsigned pc_cl_checked_player = 0xFFFFFFFF;
static long pc_cl_checked_day = -1;

static long pc_cl_today(void) {
    const lbRTC_time_c* t = Common_GetPointer(time.rtc_time);

    return (long)t->year * 10000L + (long)t->month * 100L + (long)t->day;
}

static void pc_cl_load(void) {
    FILE* f = fopen(PC_CL_FILE, "r");
    char line[96];

    pc_cl_record_num = 0;
    if (f == NULL) {
        return;
    }
    while (pc_cl_record_num < PC_CL_MAX_PLAYERS && fgets(line, sizeof(line), f) != NULL) {
        pc_cl_record_c* r = &pc_cl_records[pc_cl_record_num];

        if (sscanf(line, "%x %x %ld %d", &r->land_id, &r->player_id, &r->first_day, &r->sent) == 4) {
            pc_cl_record_num++;
        }
    }
    fclose(f);
}

static void pc_cl_save(void) {
    FILE* f = fopen(PC_CL_FILE, "w");
    int i;

    if (f == NULL) {
        printf("[CodeLetters] cannot write %s\n", PC_CL_FILE);
        return;
    }
    for (i = 0; i < pc_cl_record_num; i++) {
        const pc_cl_record_c* r = &pc_cl_records[i];

        fprintf(f, "%04X %04X %ld %d\n", r->land_id, r->player_id, r->first_day, r->sent);
    }
    fclose(f);
}

/* --- Letter text --- */

typedef struct {
    u8* buf;
    int len;
    int max;
} pc_cl_writer_c;

static void pc_cl_bytes(pc_cl_writer_c* w, const u8* src, int n) {
    int i;

    for (i = 0; i < n && w->len < w->max; i++) {
        w->buf[w->len++] = src[i];
    }
}

static void pc_cl_text(pc_cl_writer_c* w, const char* text) {
    for (; *text != '\0' && w->len < w->max; text++) {
        w->buf[w->len++] = (*text == '\n') ? CHAR_NEW_LINE : (u8)*text;
    }
}

/* A space-padded game name without its trailing spaces. */
static int pc_cl_name_len(const u8* name, int size) {
    while (size > 0 && name[size - 1] == CHAR_SPACE) size--;
    return size;
}

static void pc_cl_start_mail(Mail_c* mail) {
    static const char header[] = "Dear ,";
    static const char footer[] = "Your secret friend";
    static const u8 sender[] = { '?', '?', '?' };
    Private_c* priv = Common_Get(now_private);
    int i;

    mMl_clear_mail(mail);
    memcpy(mail->content.header, header, sizeof(header) - 1);
    mail->content.header_back_start = 5; /* the player's name goes after "Dear " */
    memcpy(mail->content.footer, footer, sizeof(footer) - 1);
    mail->content.paper_type = 0;
    mail->content.font = mMl_FONT_RECV;
    mail->content.mail_type = mMl_TYPE_MAIL;
    mail->present = EMPTY_NO;

    mail->header.recipient.personalID = priv->player_ID;
    mail->header.recipient.type = mMl_NAME_TYPE_PLAYER;
    /* anonymous: no one's name */
    for (i = 0; i < PLAYER_NAME_LEN; i++) {
        mail->header.sender.personalID.player_name[i] = i < (int)sizeof(sender) ? sender[i] : CHAR_SPACE;
    }
    mail->header.sender.type = mMl_NAME_TYPE_NPC;
}

static void pc_cl_intro(Mail_c* mail) {
    Private_c* priv = Common_Get(now_private);
    pc_cl_writer_c w = { mail->content.body, 0, MAIL_BODY_LEN };
    const u8* town = priv->player_ID.land_name;

    pc_cl_start_mail(mail);
    pc_cl_text(&w, "Welcome to ");
    pc_cl_bytes(&w, town, pc_cl_name_len(town, LAND_NAME_SIZE));
    /* a letter shows 6 body lines of 192 pixels: each of these fits, even
     * with the widest town name */
    pc_cl_text(&w, "!\n"
                   "I hope your first day was fun.\n"
                   "I found secret codes made just\n"
                   "for you. Tell them to Tom Nook\n"
                   "and he'll have a surprise!\n"
                   "They're in my next letters.");
}

/* --- The codes --- */

typedef struct {
    mActor_name_t item;
    u8 code[mMpswd_PASSWORD_STR_LEN];
} pc_cl_code_c;

/* Every code-only item, with this player's code for it. Only codes the
 * game's own check would accept are kept. */
static int pc_cl_make_codes(pc_cl_code_c* codes, int max) {
    Private_c* priv = Common_Get(now_private);
    int pass, i, n = 0;

    /* the NES games first, then the Nintendo items */
    for (pass = 0; pass < 2; pass++) {
        int birth = pass == 0 ? mRmTp_BIRTH_TYPE_FAMICOM_CODE : mRmTp_BIRTH_TYPE_NINTENDO_CODE;
        int type = pass == 0 ? mMpswd_CODETYPE_FAMICOM : mMpswd_CODETYPE_CARD_E_MINI;

        for (i = 0; i < FTR_NUM && n < max; i++) {
            mActor_name_t item;
            u8 data[mMpswd_PASSWORD_DATA_LEN + 3];
            mMpswd_password_c check;

            if (mRmTp_FurnitureIdx2FurnitureKind(i) != birth) continue;
            item = mRmTp_FtrIdx2FtrItemNo(i, mRmTp_DIRECT_SOUTH);
            mMpswd_make_password(codes[n].code, type, 1, priv->player_ID.player_name, priv->player_ID.land_name,
                                 item, 0, 0xFF);
            memset(data, 0, sizeof(data));
            if (!mMpswd_decode_code(data, codes[n].code)) continue;
            mMpswd_password(data, &check);
            if (mMpswd_password_zuru_check(&check) || !mMpswd_check_present(&check) || check.item != item ||
                check.type != type || check.hit_rate_index != 1) {
                printf("[CodeLetters] skipped %04X: its code does not check out\n", item);
                continue;
            }
            codes[n].item = item;
            n++;
        }
    }
    return n;
}

/* One code as it goes in a letter: the item's name, then the code's two
 * lines of 14 characters, as they are typed to Nook. */
static int pc_cl_code_text(const pc_cl_code_c* c, u8* out) {
    u8 name[mIN_ITEM_NAME_LEN];
    int len, n = 0, half = mMpswd_PASSWORD_STR_LEN / 2;

    memset(name, CHAR_SPACE, sizeof(name));
    mIN_copy_name_str(name, c->item);
    len = pc_cl_name_len(name, mIN_ITEM_NAME_LEN);
    memcpy(out, name, len);
    n += len;
    out[n++] = CHAR_NEW_LINE;
    memcpy(out + n, c->code, half);
    n += half;
    out[n++] = CHAR_NEW_LINE;
    memcpy(out + n, c->code + half, half);
    n += half;
    return n;
}

/* --- Delivery --- */

static int pc_cl_ready(void) {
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
            return FALSE;
    }
    /* outdoors in the player's own town */
    if (Common_Get(field_type) != mFI_FIELDTYPE2_FG || mFI_GET_TYPE(mFI_GetFieldId()) != mFI_FIELD_FG) {
        return FALSE;
    }
    priv = Common_Get(now_private);
    if (priv == NULL || Common_Get(player_no) >= mPr_FOREIGNER) {
        return FALSE;
    }
    return !mPr_NullCheckPersonalID(&priv->player_ID);
}

/* Mails the note and the code letters. FALSE if nothing could be sent. */
static int pc_cl_send_all(void) {
    static Mail_c mail;
    static pc_cl_code_c codes[PC_CL_MAX_CODES];
    int num = pc_cl_make_codes(codes, PC_CL_MAX_CODES);
    int i = 0, letters = 0, res;

    pc_cl_intro(&mail);
    res = pc_sp_deliver_mail(&mail);
    if (res == PC_SP_FULL) {
        return FALSE;
    }
    letters++;

    /* two codes per letter */
    while (i < num) {
        pc_cl_writer_c w;
        int first = i;

        pc_cl_start_mail(&mail);
        w.buf = mail.content.body;
        w.len = 0;
        w.max = MAIL_BODY_LEN;
        while (i < num && i - first < PC_CL_CODES_PER_LETTER) {
            u8 text[mIN_ITEM_NAME_LEN + mMpswd_PASSWORD_STR_LEN + 3];
            int n = pc_cl_code_text(&codes[i], text);

            if (i > first) pc_cl_text(&w, "\n");
            pc_cl_bytes(&w, text, n);
            i++;
        }
        if (pc_sp_deliver_mail(&mail) == PC_SP_FULL) {
            printf("[CodeLetters] mailbox and post office full after %d letters\n", letters);
            break;
        }
        letters++;
    }
    printf("[CodeLetters] mailed %d letters with %d codes\n", letters, i);
    return TRUE;
}

void pc_code_letters_update(void) {
    Private_c* priv;
    unsigned land, player;
    long today;
    int i;

    if (!pc_cl_ready()) {
        return;
    }
    priv = Common_Get(now_private);
    land = priv->player_ID.land_id;
    player = priv->player_ID.player_id;
    today = pc_cl_today();
    if (land == pc_cl_checked_land && player == pc_cl_checked_player && today == pc_cl_checked_day) {
        return;
    }
    pc_cl_checked_land = land;
    pc_cl_checked_player = player;
    pc_cl_checked_day = today;

    pc_cl_load();
    for (i = 0; i < pc_cl_record_num; i++) {
        if (pc_cl_records[i].land_id == land && pc_cl_records[i].player_id == player) break;
    }
    if (i == pc_cl_record_num) {
        /* day one: remember it */
        if (pc_cl_record_num < PC_CL_MAX_PLAYERS) {
            pc_cl_records[i].land_id = land;
            pc_cl_records[i].player_id = player;
            pc_cl_records[i].first_day = today;
            pc_cl_records[i].sent = 0;
            pc_cl_record_num++;
            pc_cl_save();
            printf("[CodeLetters] first day for player %04X of town %04X: %ld\n", player, land, today);
        }
        return;
    }
    if (pc_cl_records[i].sent || today <= pc_cl_records[i].first_day) {
        return;
    }
    if (pc_cl_send_all()) {
        pc_cl_records[i].sent = 1;
        pc_cl_save();
    }
}

#endif /* TARGET_PC */
