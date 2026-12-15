/*
 * schedule_storage.h
 *
 *  Created on: Dec 4, 2026
 *      Author: tient
 */

#ifndef INC_SCHEDULE_STORAGE_H_
#define INC_SCHEDULE_STORAGE_H_

#include "schedule.h"
#define SCHEDULE_FLASH_ADDR  0x08020000
#define SCHEDULE_MAGIC       0x53434844

uint8_t Schedule_Flash_Save(void);

uint8_t Schedule_Flash_Load(void);

void Schedule_Flash_Reset(void);

#endif /* INC_SCHEDULE_STORAGE_H_ */
