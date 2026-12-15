#include "gt2_config.h"
#include "gt2_timing.h"
#include "arcade_hooks.h"
#include "screen_transition.h"

extern unsigned char g_race_block_base;
extern struct RecordView *g_record_view;
extern void applyFontStyle(void *, void *);
extern void drawSpacedTextCentered(void *, char *, int, int, int);
extern void set_sound_mode(int);
extern void initKeyText(void *, int);
extern unsigned char g_arcadeRecordDefaultPromptText[], g_arcadeEmptyGarageMessage[], g_arcadeRecordLoadedRecordsPromptText[];
unsigned char *card_get_saved_best_records(void *, void *);
void slot_menu_open(void *);

extern unsigned char g_arcadeRecordConfirmLoadPromptText[];
void slot_menu_begin_close(void *);

int arcade_record_confirm_load(int phase)
{
    unsigned char *state = (unsigned char *)g_record_view;
    int confirmationSelection = *(short *)(836 + state);
    int nextState = -1;

    switch (phase) {
    case 0: {
        unsigned char *confirmationMenu = state + 688;
        slot_menu_open(confirmationMenu);
        confirmationMenu[125] = 1;
        *(unsigned char **)(40 + state) = g_arcadeRecordConfirmLoadPromptText;
        *(unsigned char **)(state + 44) = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case 1: {
        short *table = *(short **)(state + 12);
        table += *(short *)(state + 16);
        if (*table != 0) {
            slot_menu_begin_close(state + 688);
            nextState = 3;
        } else {
            switch (confirmationSelection) {
            case -1:
                set_sound_mode(2);
                nextState = 2;
                break;
            case 0:
                set_sound_mode(1);
                nextState = 7;
                break;
            case 1:
                set_sound_mode(1);
                nextState = 2;
                break;
            }
        }
        break;
    }
    case 2:
        break;
    }
    return nextState;
}

extern unsigned char g_arcadeRecordCardReadErrorText[], g_arcadeRecordInvalidBlockErrorText[], g_arcadeRecordLoadingPromptText[];
extern int g_cardTransferProgress;
extern unsigned int card_start_block_read(void *, int, void *);
extern unsigned int GetCardTransferTotal();
extern void menu_reset_meter_slots(void *);
extern void level_meter_update(void *, int);
extern void level_meter_draw(void *, unsigned int *);
extern int card_poll_operation_status(void);
extern int card_validate_read_block(int, unsigned char *);
extern void card_copy_saved_best_records(int, unsigned char *);

int arcade_record_read_card_block(int phase, unsigned int *orderingTable)
{
    struct LoadMeter {
        char pad[12];
        int field_c;
        int size;
    };
    unsigned char *state = (unsigned char *)g_record_view;
    unsigned char *cardBlock;
    int nextState = -1;

    switch (phase) {
    case 0:
        cardBlock = *(unsigned char **)(896 + state);
        if (card_start_block_read(cardBlock, *(short *)(16 + state), cardBlock)) {
            *(unsigned char **)(state + 36) = g_arcadeRecordCardReadErrorText;
            apply_single_screen_transition();
            nextState = 1;
        } else {
            int size = GetCardTransferTotal(*(void **)(state + 896));
            struct LoadMeter *transferMeter = (struct LoadMeter *)(state + 840);
            unsigned char *loadingPrompt;
            transferMeter->size = size;
            transferMeter->field_c = 0x90500c;
            menu_reset_meter_slots(transferMeter);
            loadingPrompt = g_arcadeRecordLoadingPromptText;
            *(unsigned char **)(state + 40) = loadingPrompt;
            *(unsigned char **)(state + 44) = loadingPrompt - 337;
            apply_paired_screen_transition();
        }
        break;
    case 1:
        switch (card_poll_operation_status()) {
        case 1:
            level_meter_update(state + 840, g_cardTransferProgress);
            break;
        case 0:
            *(short *)(state + 892) = -1;
            cardBlock = *(unsigned char **)(state + 896);
            if (card_validate_read_block((int)cardBlock, cardBlock)) {
                cardBlock = *(unsigned char **)(state + 896);
                card_copy_saved_best_records((int)cardBlock, cardBlock);
                nextState = 8;
            } else {
                *(unsigned char **)(state + 36) = g_arcadeRecordInvalidBlockErrorText;
                apply_single_screen_transition();
                nextState = 1;
            }
            break;
        default:
            *(short *)(state + 892) = -1;
            *(unsigned char **)(state + 36) = g_arcadeRecordCardReadErrorText;
            apply_single_screen_transition();
            nextState = 1;
            break;
        }
        break;
    case 2:
        level_meter_draw(state + 840, orderingTable);
        break;
    }
    return nextState;
}

int arcade_record_handle_load_result(int phase)
{
    unsigned char *state = (unsigned char *)g_record_view;
    int resultSelection = *(short *)(684 + state);
    int nextState = -1;

    switch (phase) {
    case 0: {
        unsigned char *resultMenu = state + 536;
        void *cardBlock;
        slot_menu_open(resultMenu);
        resultMenu[125] = 1;
        cardBlock = *(void **)(896 + state);
        *(unsigned char **)(state + 40) = *(short *)card_get_saved_best_records(cardBlock, cardBlock) > 0 ? g_arcadeRecordLoadedRecordsPromptText : g_arcadeEmptyGarageMessage;
        *(unsigned char **)(state + 44) = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case 1:
        switch (resultSelection) {
        case -1:
        case 1:
            nextState = 10;
            break;
        case 0:
            set_sound_mode(1);
            nextState = 2;
            break;
        }
        break;
    case 2:
        break;
    }
    return nextState;
}

int arcade_record_wait_initial_delay(int phase)
{
    short *delayFrames = (short *)((unsigned char *)g_record_view + 50);
    int nextState = -1;

    switch (phase) {
    case 0:
        *delayFrames = GT2_MENU_DELAY_FRAMES;
        break;
    case 1:
        if (--*delayFrames < 0)
            nextState = 2;
        break;
    case 2:
        break;
    }
    return nextState;
}

extern unsigned char g_arcadeRecordSelectCardPortPromptText[];

int arcade_record_handle_error_prompt(int phase, unsigned long *orderingTable)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct RecordViewEntry g_record_third;
    unsigned char *state = (unsigned char *)g_record_view;
    int errorPromptSelection = *(short *)(228 + state);
    int nextState = -1;
    struct KeyText {
        Vec3 font;
        unsigned int flags;
        void *orderingTable;
        unsigned int color;
        int pad;
        unsigned char enabled;
    } text, *t;

    switch (phase) {
    case 0: {
        unsigned char *errorMenu;
        set_sound_mode(0);
        errorMenu = state + 80;
        slot_menu_open(errorMenu);
        errorMenu[125] = 0;
        *(unsigned char **)(40 + state) = g_arcadeRecordDefaultPromptText;
        *(unsigned char **)(state + 44) = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case 1:
        switch (errorPromptSelection) {
        case -1:
        case 1:
            nextState = 10;
            break;
        case 0:
            set_sound_mode(1);
            nextState = 2;
            break;
        }
        break;
    case 2:
        initKeyText(&text, *(short *)(state + 48));
        applyFontStyle(&text.font, &g_record_third);
        t = &text;
        t->enabled = 1;
        t->orderingTable = orderingTable;
        t->color = 0x6f6f6f;
        if (!g_race_block_base)
            ArcadeDrawAlignedText(orderingTable, *(unsigned char **)(state + 36), 176, 234, 1, 0x606060);
        else
            drawSpacedTextCentered(t, *(char **)(state + 36), 176, 250, 1);
        break;
    }
    return nextState;
}

struct ArcadeRecordMenuPanel {
    unsigned char pad_00[4];
    unsigned short field_04;
    unsigned char pad_06[18];
    short panelState;
};

int arcade_record_select_card_port(int phase)
{
    unsigned char *state = (unsigned char *)g_record_view;
    int portSelection = *(short *)(380 + state);
    int nextState = -1;

    switch (phase) {
    case 0: {
        struct ArcadeRecordMenuPanel *cardMenuPanel = (struct ArcadeRecordMenuPanel *)(52 + state);
        if (cardMenuPanel->panelState >= 0)
            cardMenuPanel->panelState = ~cardMenuPanel->field_04;
        slot_menu_open(state + 232);
        *(unsigned char **)(state + 40) = g_arcadeRecordSelectCardPortPromptText;
        *(unsigned char **)(state + 44) = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case 1:
        switch (portSelection) {
        case -1:
            nextState = 10;
            break;
        case 0:
        case 1:
            set_sound_mode(1);
            *(short *)(state + 16) = portSelection;
            nextState = 3;
            break;
        }
        break;
    case 2:
        break;
    }
    return nextState;
}

extern unsigned char g_arcadeRecordUnavailableCardPromptText[];

extern unsigned char g_arcadeRecordCheckingCardPromptText[], g_arcadeRecordCardStatusErrorText[];
extern unsigned int card_has_save_block(void *, int);

struct ArcadeRecordCardState {
    unsigned char pad_00[12];
    short *cardPortStatuses;
    short selectedPort;
    unsigned char pad_12[18];
    unsigned char *errorMessage;
    unsigned char *primaryPrompt;
    unsigned char *secondaryPrompt;
    unsigned char pad_30[28];
    short panelState;
    unsigned char pad_4e[306];
    unsigned char unavailableCardMenu;
    unsigned char pad_181[147];
    short unavailableCardSelection;
    unsigned char pad_216[362];
    void *cardBlock;
};

int arcade_record_check_card_status(int phase)
{
    struct ArcadeRecordCardState *state = (struct ArcadeRecordCardState *)(g_record_view);
    int nextState = -1;

    switch (phase) {
    case 0:
        state->panelState = 0;
        state->primaryPrompt = g_arcadeRecordCheckingCardPromptText;
        state->secondaryPrompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
    case 1: {
        short *table = state->cardPortStatuses;
        int port = state->selectedPort;
        table += port;
        switch (*table) {
        case 1:
            break;
        case 2:
            nextState = 4;
            break;
        case 4:
            state->errorMessage = g_arcadeRecordCardStatusErrorText;
            apply_single_screen_transition();
            nextState = 1;
            break;
        case 0:
            nextState = 6;
            if (!card_has_save_block(state->cardBlock, port))
                nextState = 5;
            break;
        default:
            nextState = 5;
            break;
        }
        break;
    }
    case 2:
        break;
    }
    return nextState;
}

int arcade_record_handle_unavailable_card(int phase)
{
    struct ArcadeRecordCardState *state = (struct ArcadeRecordCardState *)(g_record_view);
    int selection = state->unavailableCardSelection;
    int nextState = -1;

    switch (phase) {
    case 0:
        slot_menu_open(&state->unavailableCardMenu);
        state->primaryPrompt = g_arcadeRecordUnavailableCardPromptText;
        state->secondaryPrompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    case 1: {
        short *table = state->cardPortStatuses;
        table += state->selectedPort;
        if (*table != 2) {
            slot_menu_begin_close(&state->unavailableCardMenu);
            nextState = 3;
        } else {
            switch (selection) {
            case -1:
            case 1:
                nextState = 10;
                break;
            case 0:
                set_sound_mode(1);
                nextState = 2;
                break;
            }
        }
        break;
    }
    case 2:
        break;
    }
    return nextState;
}

extern unsigned char g_arcadeRecordMissingSavePromptText[];

int arcade_record_handle_missing_save(int phase)
{
    unsigned char *state = (unsigned char *)g_record_view;
    int missingSaveSelection = *(short *)(228 + state);
    int nextState = -1;

    switch (phase) {
    case 0: {
        unsigned char *missingSaveMenu;
        set_sound_mode(0);
        missingSaveMenu = state + 80;
        slot_menu_open(missingSaveMenu);
        missingSaveMenu[125] = 0;
        *(unsigned char **)(40 + state) = g_arcadeRecordMissingSavePromptText;
        *(unsigned char **)(state + 44) = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case 1: {
        short *table = *(short **)(state + 12);
        table += *(short *)(state + 16);
        if (*table == 2 || *table == 4) {
            slot_menu_begin_close(state + 80);
            nextState = 3;
            break;
        }
        switch (missingSaveSelection) {
        case -1:
        case 1:
            nextState = 10;
            break;
        case 0:
            set_sound_mode(1);
            nextState = 2;
            break;
        }
        break;
    }
    case 2:
        break;
    }
    return nextState;
}
