/*
 * schedule_storage.c
 *
 *  Created on: Dec 4, 2026
 *      Author: tient
 */
#include "schedule_storage.h"
#include <string.h>

#define FLASH_SECTOR       FLASH_SECTOR_5
typedef struct
{
    uint32_t magic;
    uint32_t version;
    uint32_t count;
    uint32_t checksum;

} Schedule_Header_t;

static uint32_t Schedule_Checksum(uint8_t *data, uint32_t length)
{
    uint32_t checksum = 0;

    for(uint32_t i = 0; i < length; i++)
    {
        checksum = (checksum << 5) |
                   (checksum >> 27);

        checksum ^= data[i];
    }

    return checksum;
}
uint8_t Schedule_Flash_Save(void)
{
    HAL_StatusTypeDef status;
    FLASH_EraseInitTypeDef erase;
    uint32_t error = 0;

    Schedule_Header_t header;

    uint32_t total_size =
        sizeof(header) +
        sizeof(Schedule_t) * schedule_manager.schedule_count;

    uint32_t padded_size =
        (total_size + 3) & ~3U;

    static uint8_t buffer[
        sizeof(Schedule_Header_t) +
        sizeof(Schedule_t) * MAX_SCHEDULE + 4
    ];

    memset(buffer, 0xFF, sizeof(buffer));

    header.magic = SCHEDULE_MAGIC;
    header.version = 1;
    header.count = schedule_manager.schedule_count;

    memcpy(buffer + sizeof(header),
           schedule_manager.schedule_list,
           sizeof(Schedule_t) * schedule_manager.schedule_count);

    header.checksum = Schedule_Checksum(
        buffer + sizeof(header),
        sizeof(Schedule_t) * schedule_manager.schedule_count
    );

    memcpy(buffer, &header, sizeof(header));

    HAL_FLASH_Unlock();

    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.Sector = FLASH_SECTOR;
    erase.NbSectors = 1;
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;

    status = HAL_FLASHEx_Erase(&erase, &error);

    if(status != HAL_OK)
    {
        HAL_FLASH_Lock();
        return 0;
    }

    for(uint32_t i = 0; i < padded_size; i += 4)
    {
        uint32_t data;

        memcpy(&data, &buffer[i], 4);

        status = HAL_FLASH_Program(
            FLASH_TYPEPROGRAM_WORD,
            SCHEDULE_FLASH_ADDR + i,
            data
        );

        if(status != HAL_OK)
        {
            HAL_FLASH_Lock();
            return 0;
        }
    }

    HAL_FLASH_Lock();

    return 1;
}
uint8_t Schedule_Flash_Load(void)
{
    Schedule_Header_t header;

    uint32_t address = SCHEDULE_FLASH_ADDR;

    memcpy(&header, (void *)address, sizeof(header));

    if(header.magic != SCHEDULE_MAGIC)
        return 0;

    if(header.version != 1)
        return 0;

    if(header.count > MAX_SCHEDULE)
        return 0;

    memcpy(schedule_manager.schedule_list,
           (void *)(address + sizeof(header)),
           sizeof(Schedule_t) * header.count);

    uint32_t checksum = Schedule_Checksum(
        (uint8_t *)schedule_manager.schedule_list,
        sizeof(Schedule_t) * header.count
    );

    if(checksum != header.checksum)
        return 0;

    schedule_manager.schedule_count = header.count;

    return 1;
}
