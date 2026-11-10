/*
 * hal_flash on esp_partition for the "evlog" data partition (partitions.csv, design spec 3.1).
 * Offsets are relative to the partition start.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_partition.h"

#include "port_esp32.h"
#include "port_esp32_priv.h"

#define PORT_FLASH_LABEL "evlog"
#define PORT_FLASH_SUBTYPE 0x40 /* custom data subtype, partitions.csv */
#define PORT_FLASH_SECTOR_SIZE 4096U

static const esp_partition_t *s_part = NULL;

static bool flash_port_range_ok(uint32_t offset, size_t len)
{
    const uint32_t size = s_part->size;
    return (len <= size) && (offset <= (size - (uint32_t)len));
}

static hal_status_t flash_port_erase_sector(uint32_t sector_index)
{
    if ((s_part == NULL) || (sector_index >= (s_part->size / PORT_FLASH_SECTOR_SIZE))) {
        return HAL_ERR_PARAM;
    }
    return port_map_err(esp_partition_erase_range(s_part, sector_index * PORT_FLASH_SECTOR_SIZE,
                                                  PORT_FLASH_SECTOR_SIZE));
}

static hal_status_t flash_port_write(uint32_t offset, const uint8_t *data, size_t len)
{
    if ((s_part == NULL) || (data == NULL) || (len == 0U) || !flash_port_range_ok(offset, len)) {
        return HAL_ERR_PARAM;
    }
    return port_map_err(esp_partition_write(s_part, offset, data, len));
}

static hal_status_t flash_port_read(uint32_t offset, uint8_t *data, size_t len)
{
    if ((s_part == NULL) || (data == NULL) || (len == 0U) || !flash_port_range_ok(offset, len)) {
        return HAL_ERR_PARAM;
    }
    return port_map_err(esp_partition_read(s_part, offset, data, len));
}

/* Not const: sector_count is filled in once by port_flash_init(). */
static hal_flash_t s_flash = {
    .erase_sector = flash_port_erase_sector,
    .write = flash_port_write,
    .read = flash_port_read,
    .sector_size = PORT_FLASH_SECTOR_SIZE,
    .sector_count = 0U,
};

void port_flash_init(void)
{
    s_part = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, (esp_partition_subtype_t)PORT_FLASH_SUBTYPE, PORT_FLASH_LABEL);
    if (s_part != NULL) {
        s_flash.sector_count = s_part->size / PORT_FLASH_SECTOR_SIZE;
    }
}

const hal_flash_t *port_esp32_flash(void)
{
    return (s_part != NULL) ? &s_flash : NULL;
}
