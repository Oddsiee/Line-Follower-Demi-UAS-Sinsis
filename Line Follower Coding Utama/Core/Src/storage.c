#include "storage.h"
#include "config.h"
#include "stm32f4xx_hal.h"
#include <stddef.h>
#include <string.h>

typedef struct {
    uint32_t magic;
    int16_t  base_speed;
    int16_t  max_speed;
    uint16_t cal_min[SENSOR_COUNT];
    uint16_t cal_max[SENSOR_COUNT];
    uint8_t  invert;
    uint8_t  turn_slow_code;
    uint8_t  arena_side;
    uint8_t  start_cp;
    uint32_t checksum;
} ParamsV2_t;

static uint32_t compute_checksum_bytes(const void *data, size_t len)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t hash = 2166136261UL; /* FNV-1a 32-bit */
    for (size_t i = 0U; i < len; i++) {
        hash ^= (uint32_t)bytes[i];
        hash *= 16777619UL;
    }
    return hash;
}

bool Storage_Load(Params_t *p)
{
    if (p == NULL) {
        return false;
    }

    Params_t tmp;
    memcpy(&tmp, (const void *)FLASH_PARAMS_ADDR, sizeof(Params_t));

    if ((tmp.magic == PARAMS_MAGIC) &&
        (tmp.checksum == compute_checksum_bytes(&tmp, offsetof(Params_t, checksum)))) {
        memcpy(p, &tmp, sizeof(Params_t));
        return true;
    }

    ParamsV2_t v2;
    memcpy(&v2, (const void *)FLASH_PARAMS_ADDR, sizeof(ParamsV2_t));
    if ((v2.magic == PARAMS_MAGIC_V2) &&
        (v2.checksum == compute_checksum_bytes(&v2, offsetof(ParamsV2_t, checksum)))) {
        Params_SetDefaults(p);
        p->base_speed     = v2.base_speed;
        p->max_speed      = v2.max_speed;
        memcpy(p->cal_min, v2.cal_min, sizeof(p->cal_min));
        memcpy(p->cal_max, v2.cal_max, sizeof(p->cal_max));
        p->invert         = v2.invert;
        p->turn_slow_code = v2.turn_slow_code;
        p->arena_side     = v2.arena_side;
        p->start_cp       = v2.start_cp;

        if ((p->base_speed != DEFAULT_BASE_SPEED) ||
            (p->max_speed  != DEFAULT_MAX_SPEED)  ||
            (Params_GetTurnSlow(p) != (uint8_t)DEFAULT_TURN_SLOW)) {
            Params_MarkCustom(p);
        }
        return true;
    }

    return false;
}

bool Storage_Save(Params_t *p)
{
    if (p == NULL) {
        return false;
    }

    p->magic    = PARAMS_MAGIC;
    p->checksum = compute_checksum_bytes(p, offsetof(Params_t, checksum));

    if (HAL_FLASH_Unlock() != HAL_OK) {
        return false;
    }

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP    | FLASH_FLAG_OPERR  |
                           FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR |
                           FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);

    FLASH_EraseInitTypeDef erase = {0};
    uint32_t sector_err = 0U;
    erase.TypeErase    = FLASH_TYPEERASE_SECTORS;
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    erase.Sector       = FLASH_PARAMS_SECTOR;
    erase.NbSectors    = 1U;

    if (HAL_FLASHEx_Erase(&erase, &sector_err) != HAL_OK) {
        HAL_FLASH_Lock();
        return false;
    }

    const uint8_t *bytes = (const uint8_t *)p;
    size_t total = sizeof(Params_t);
    uint32_t addr = FLASH_PARAMS_ADDR;
    bool ok = true;

    for (size_t off = 0U; off < total; off += 4U) {
        uint32_t word = 0xFFFFFFFFUL;
        size_t chunk = ((total - off) >= 4U) ? 4U : (total - off);
        memcpy(&word, bytes + off, chunk);
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr + (uint32_t)off, word) != HAL_OK) {
            ok = false;
            break;
        }
    }

    HAL_FLASH_Lock();

    if (!ok) {
        return false;
    }

    return (memcmp((const void *)FLASH_PARAMS_ADDR, p, sizeof(Params_t)) == 0);
}
