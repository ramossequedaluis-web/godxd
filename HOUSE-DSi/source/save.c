#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <fat.h>
#include "save.h"

#define SAVE_PATH "fat:/HOUSEDSI.SAV"
#define SAVE_TEMP "fat:/HOUSEDSI.TMP"
#define SAVE_MAGIC 0x48534453u
#define SAVE_VERSION 1u

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t record_size;
    Game game;
    uint32_t checksum;
} SaveRecord;

static bool filesystem_ready = false;
static bool filesystem_checked = false;

static uint32_t checksum_bytes(const uint8_t *bytes, size_t count) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < count; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

bool Save_Init(void) {
    if (!filesystem_checked) {
        filesystem_ready = fatInitDefault();
        filesystem_checked = true;
    }
    return filesystem_ready;
}

bool Save_HasData(void) {
    if (!Save_Init()) return false;
    FILE *file = fopen(SAVE_PATH, "rb");
    if (!file) return false;
    SaveRecord record;
    size_t read_count = fread(&record, 1, sizeof(record), file);
    int extra = fgetc(file);
    fclose(file);
    if (read_count != sizeof(record) || extra != EOF) return false;
    if (record.magic != SAVE_MAGIC || record.version != SAVE_VERSION ||
        record.record_size != sizeof(record)) return false;
    return record.checksum ==
        checksum_bytes((const uint8_t *)&record, offsetof(SaveRecord, checksum));
}

bool Save_Write(const Game *game) {
    if (!game || !Save_Init()) return false;

    SaveRecord record;
    memset(&record, 0, sizeof(record));
    record.magic = SAVE_MAGIC;
    record.version = SAVE_VERSION;
    record.record_size = (uint16_t)sizeof(record);
    record.game = *game;
    record.game.state = STATE_GAMEPLAY;
    record.game.diary_open = false;
    record.game.scene_timer = 0;
    record.checksum =
        checksum_bytes((const uint8_t *)&record, offsetof(SaveRecord, checksum));

    FILE *file = fopen(SAVE_TEMP, "wb");
    if (!file) return false;
    bool ok = fwrite(&record, 1, sizeof(record), file) == sizeof(record);
    if (fclose(file) != 0) ok = false;
    if (!ok) {
        remove(SAVE_TEMP);
        return false;
    }

    remove(SAVE_PATH);
    if (rename(SAVE_TEMP, SAVE_PATH) != 0) {
        remove(SAVE_TEMP);
        return false;
    }
    return true;
}

bool Save_Load(Game *game) {
    if (!game || !Save_Init()) return false;
    FILE *file = fopen(SAVE_PATH, "rb");
    if (!file) return false;

    SaveRecord record;
    size_t read_count = fread(&record, 1, sizeof(record), file);
    int extra = fgetc(file);
    fclose(file);
    if (read_count != sizeof(record) || extra != EOF) return false;
    if (record.magic != SAVE_MAGIC || record.version != SAVE_VERSION ||
        record.record_size != sizeof(record)) return false;
    if (record.checksum !=
        checksum_bytes((const uint8_t *)&record, offsetof(SaveRecord, checksum)))
        return false;

    *game = record.game;
    game->state = STATE_GAMEPLAY;
    game->diary_open = false;
    game->scene_timer = 0;
    if (game->clock.hour >= 24 || game->clock.minute >= 60) return false;
    if (game->inventory.count > HOUSE_MAX_ITEMS) return false;
    if (game->current_room > 1) return false;
    if (game->player_x < 3 || game->player_x > 231) game->player_x = 112;
    game->player_y = 143;
    if (game->inventory.selected < -1 ||
        game->inventory.selected >= (int8_t)game->inventory.count)
        game->inventory.selected = -1;
    return true;
}
