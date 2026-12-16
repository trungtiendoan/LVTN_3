/*
 * schedule.h
 *
 *  Created on: Dec 4, 2026
 *      Author: tient
 */

#ifndef INC_SCHEDULE_H_
#define INC_SCHEDULE_H_

#include "main.h"

#define MAX_SCHEDULE 32

typedef struct
{
    uint8_t id;

    uint8_t device_id;
    uint8_t action;

    uint8_t hour;
    uint8_t minute;

    uint8_t enabled;
    uint8_t day_mask;

} Schedule_t;
typedef enum
{
	schedule_add = 1,
	schedule_delete,
	schedule_update
};

typedef struct{
	Schedule_t schedule_list[MAX_SCHEDULE];
	uint8_t schedule_count;
	uint16_t schdule_due_id;
	uint8_t schedule_flag;
}schedule_manager_t;
extern schedule_manager_t schedule_manager;
typedef enum
{
    DEVICE_LIGHT = 1,
    DEVICE_FAN   = 2

} Device_ID_t;

typedef enum
{
    ACTION_OFF = 0,
    ACTION_ON  = 1

} Device_Action_t;

// Khởi tạo Schedule Manager
void Schedule_Init(Schedule_t *ss);

// Thêm lịch
uint8_t Schedule_Add(Schedule_t *schedule);

// Xóa lịch theo ID
uint8_t Schedule_Delete(uint16_t id);

// Sửa lịch theo ID
uint8_t Schedule_Update(uint16_t id, Schedule_t *schedule);

uint8_t Schedule_ClearbyDeviceId(uint8_t device_id);
// Kiểm tra và thực thi lịch
void Schedule_Process(void);

// Lấy danh sách lịch
Schedule_t *Schedule_GetList(uint8_t *count);
void Schedule_Task(void);
void Schedule_Clear(void);
void Schedule_SetNextAlarm(void);

#endif /* INC_SCHEDULE_H_ */
