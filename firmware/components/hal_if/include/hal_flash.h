/*
 * Flash interface for the event log partition (design spec section 3.1).
 * Offsets are relative to the log partition.
 */
#ifndef HAL_FLASH_H
#define HAL_FLASH_H

#include <stddef.h>
#include <stdint.h>

#include "hal_status.h"

typedef struct {
    hal_status_t (*erase_sector)(uint32_t sector_index);
    hal_status_t (*write)(uint32_t offset, const uint8_t *data, size_t len);
    hal_status_t (*read)(uint32_t offset, uint8_t *data, size_t len);
    uint32_t sector_size;  /* 4096 on ESP32 */
    uint32_t sector_count; /* 4 for the log partition */
} hal_flash_t;

#endif /* HAL_FLASH_H */
