/*
 * schedule.c
 *
 *  Created on: Dec 4, 2026
 *      Author: tient
 */

#include "schedule.h"
#include "schedule_storage.h"
#include "string.h"

schedule_manager_t schedule_manager = {0};

void Schedule_Init(Schedule_t *ss)
{
    if(!Schedule_Flash_Load())
    {
    	schedule_manager.schedule_count = 0;
    }
}

static uint8_t Schedule_Validate(Schedule_t *s)
{
    if(s == NULL)
        return 0;

    if(s->hour > 23 || s->minute > 59)
        return 0;

    if(s->device_id != DEVICE_LIGHT &&
       s->device_id != DEVICE_FAN)
        return 0;

    if(s->action > ACTION_ON)
        return 0;

    if(s->enabled > 1)
        return 0;

    if(s->day_mask == 0 || (s->day_mask & 0x80))
        return 0;

    return 1;
}
uint8_t Schedule_Add(Schedule_t *schedule)
{
    if(!Schedule_Validate(schedule))
        return 0;
    // Kiem tra lich da ton tai
    for(uint8_t i = 0; i < schedule_manager.schedule_count; i++)
    {
        Schedule_t *old = &schedule_manager.schedule_list[i];

        if(old->device_id == schedule->device_id &&
           old->hour == schedule->hour &&
           old->minute == schedule->minute)
        {
            // Lich giong het nhau
            if(old->action == schedule->action &&
               old->enabled == schedule->enabled)
            {
                schedule->id = old->id;
                return 1;
            }

            // Cung thoi diem nhung khac action
            return 0;
        }
    }
    if(schedule_manager.schedule_count >= MAX_SCHEDULE)
        return 0;

    Schedule_t temp = *schedule;

    temp.id = 1;

    for(uint8_t i = 0; i < schedule_manager.schedule_count; i++)
    {
        if(schedule_manager.schedule_list[i].id >= temp.id)
            temp.id = schedule_manager.schedule_list[i].id + 1;
    }

    schedule_manager.schedule_list[schedule_manager.schedule_count] = temp;
    schedule_manager.schedule_count++;

    if(!Schedule_Flash_Save())
    {
    	schedule_manager.schedule_count--;
        return 0;
    }

    *schedule = temp;

    return 1;
}
uint8_t Schedule_Delete(uint16_t id)
{
    uint8_t index = 0;

    while(index < schedule_manager.schedule_count)
    {
        if(schedule_manager.schedule_list[index].id == id)
            break;

        index++;
    }

    if(index == schedule_manager.schedule_count)
        return 0;

    Schedule_t backup[MAX_SCHEDULE];

    memcpy(backup, schedule_manager.schedule_list, sizeof(schedule_manager.schedule_list));

    uint8_t old_count = schedule_manager.schedule_count;

    for(uint8_t i = index; i < schedule_manager.schedule_count - 1; i++)
    {
    	schedule_manager.schedule_list[i] = schedule_manager.schedule_list[i + 1];
    }

    schedule_manager.schedule_count--;

    if(!Schedule_Flash_Save())
    {
        memcpy(schedule_manager.schedule_list, backup, sizeof(schedule_manager.schedule_list));
        schedule_manager.schedule_count = old_count;
        return 0;
    }

    return 1;
}
uint8_t Schedule_Update(uint16_t id, Schedule_t *schedule)
{
    if(!Schedule_Validate(schedule))
        return 0;

    for(uint8_t i = 0; i < schedule_manager.schedule_count; i++)
    {
        if(schedule_manager.schedule_list[i].id == id)
        {
            Schedule_t old = schedule_manager.schedule_list[i];

            schedule_manager.schedule_list[i] = *schedule;
            schedule_manager.schedule_list[i].id = id;

            if(!Schedule_Flash_Save())
            {
            	schedule_manager.schedule_list[i] = old;
                return 0;
            }

            return 1;
        }
    }

    return 0;
}
static void Schedule_Execute(uint8_t device,
                             uint8_t action)
{
    if(device == DEVICE_LIGHT)
    {
        if(action == ACTION_ON)
        {
            // Bat den
        }
        else
        {
            // Tat den
        }
    }

    else if(device == DEVICE_FAN)
    {
        if(action == ACTION_ON)
        {
            // Bat quat
        }
        else
        {
            // Tat quat
        }
    }
}

extern RTC_HandleTypeDef hrtc;

static uint32_t last_trigger[MAX_SCHEDULE];

void Schedule_Process(void)
{
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;

    // Phai doc Time truoc Date
    HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);

    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    uint8_t weekday = date.WeekDay;

    if(weekday < RTC_WEEKDAY_MONDAY ||
       weekday > RTC_WEEKDAY_SUNDAY)
        return;

    uint32_t today =
        ((uint32_t)date.Year << 16) |
        ((uint32_t)date.Month << 8) |
        date.Date;

    for(uint8_t i = 0; i < schedule_manager.schedule_count; i++)
    {
        Schedule_t *s = &schedule_manager.schedule_list[i];

        if(!s->enabled)
            continue;

        // Kiem tra ngay trong tuan
        uint8_t day_bit = 1U << (weekday - 1);

        if(!(s->day_mask & day_bit))
            continue;

        // Kiem tra gio va phut
        if(time.Hours != s->hour ||
           time.Minutes != s->minute)
            continue;

        // Tranh thuc hien nhieu lan trong ngay
        if(last_trigger[i] == today)
            continue;

        Schedule_Execute(s->device_id, s->action);

        last_trigger[i] = today;
    }
}
Schedule_t *Schedule_GetList(uint8_t *count)
{
    if(count != NULL)
    {
        *count = schedule_manager.schedule_count;
    }

    return schedule_manager.schedule_list;
}
void Schedule_Clear(void)
{
	schedule_manager.schedule_count = 0;

    memset(schedule_manager.schedule_list, 0, sizeof(schedule_manager.schedule_list));

    Schedule_Flash_Save();
}
uint8_t Schedule_CheckDay(Schedule_t *schedule,
                          uint8_t weekday)
{
    if(weekday < RTC_WEEKDAY_MONDAY ||
       weekday > RTC_WEEKDAY_SUNDAY)
        return 0;

    uint8_t mask = 1U << (weekday - 1);

    return (schedule->day_mask & mask) ? 1 : 0;
}
uint32_t Schedule_TimeToNext(uint8_t *next_index)
{
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;

    uint32_t min_time = 0xFFFFFFFF;

    *next_index = 0xFF;

    // Đọc RTC
    HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    uint32_t current_time =
          time.Hours * 3600U
        + time.Minutes * 60U
        + time.Seconds;

    for(uint8_t i = 0; i < schedule_manager.schedule_count; i++)
    {
        Schedule_t *schedule = &schedule_manager.schedule_list[i];

        if(!schedule->enabled)
            continue;

        // Tính thời gian trong ngày của lịch
        uint32_t target_time =
              schedule->hour * 3600U
            + schedule->minute * 60U;

        // Tính thời gian còn lại
        int32_t delta = (int32_t)target_time -
                        (int32_t)current_time;

        // Kiểm tra hôm nay hoặc ngày tiếp theo
        for(uint8_t day = 0; day < 7; day++)
        {
            uint8_t weekday =
                ((date.WeekDay - 1 + day) % 7) + 1;

            if(!Schedule_CheckDay(schedule, weekday))
                continue;

            int32_t remaining = delta + day * 86400;

            // Không chọn thời điểm đã qua
            if(remaining <= 0)
                continue;

            if((uint32_t)remaining < min_time)
            {
                min_time = remaining;
                *next_index = i;
            }
        }
    }

    return min_time;
}
void Schedule_Task(void)
{
    static uint32_t last_check = 0;

    uint32_t now = HAL_GetTick();

    // Kiểm tra mỗi 100 ms
    if(now - last_check < 100)
        return;

    last_check = now;

    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;

    HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    static uint32_t last_executed_date[MAX_SCHEDULE] = {0};

    uint32_t today =
          date.Year * 10000U
        + date.Month * 100U
        + date.Date;

    for(uint8_t i = 0; i < schedule_manager.schedule_count; i++)
    {
        Schedule_t *schedule = &schedule_manager.schedule_list[i];

        if(!schedule->enabled)
            continue;

        if(!Schedule_CheckDay(schedule, date.WeekDay))
            continue;

        if(time.Hours != schedule->hour ||
           time.Minutes != schedule->minute)
            continue;

        // Tránh thực hiện lại lịch trong cùng một ngày
        if(last_executed_date[i] == today)
            continue;

        schedule_manager.schdule_due_id = schedule->id;

        schedule_manager.schedule_flag = 1;

        last_executed_date[i] = today;
    }
}
void Schedule_SetNextAlarm(void)
{
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;

    uint8_t next_index;

    // Tìm thời gian còn lại đến lịch gần nhất
    uint32_t remaining = Schedule_TimeToNext(&next_index);

    // Không có lịch hợp lệ
    if(remaining == 0xFFFFFFFF || next_index == 0xFF)
    {
        HAL_RTC_DeactivateAlarm(&hrtc, RTC_ALARM_A);
        return;
    }

    // Đọc thời gian RTC
    HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    uint32_t current_time =
          time.Hours * 3600U
        + time.Minutes * 60U
        + time.Seconds;

    Schedule_t *schedule = &schedule_manager.schedule_list[next_index];

    uint32_t target_time =
          schedule->hour * 3600U
        + schedule->minute * 60U;

    uint8_t target_weekday = 0xFF;

    // Tìm thứ tương ứng với thời gian gần nhất
    for(uint8_t day = 0; day < 7; day++)
    {
        uint8_t weekday =
            ((date.WeekDay - 1 + day) % 7) + 1;

        if(!Schedule_CheckDay(schedule, weekday))
            continue;

        int32_t delta = (int32_t)target_time -
                        (int32_t)current_time;

        int32_t temp = delta + day * 86400;

        if(temp > 0 && (uint32_t)temp == remaining)
        {
            target_weekday = weekday;
            break;
        }
    }

    if(target_weekday == 0xFF)
        return;

    // Lưu ID lịch sắp thực hiện
    schedule_manager.schdule_due_id= schedule->id;

    // Cấu hình Alarm A
    RTC_AlarmTypeDef alarm = {0};

    alarm.AlarmTime.Hours = schedule->hour;
    alarm.AlarmTime.Minutes = schedule->minute;
    alarm.AlarmTime.Seconds = 0;

    alarm.AlarmTime.SubSeconds = 0;

    alarm.AlarmMask = RTC_ALARMMASK_NONE;

    alarm.AlarmSubSecondMask = RTC_ALARMSUBSECONDMASK_ALL;

    // Chọn chế độ so sánh theo thứ trong tuần
    alarm.AlarmDateWeekDaySel =
        RTC_ALARMDATEWEEKDAYSEL_WEEKDAY;

    alarm.AlarmDateWeekDay = target_weekday;

    alarm.Alarm = RTC_ALARM_A;

    // Xóa Alarm cũ
    HAL_RTC_DeactivateAlarm(&hrtc, RTC_ALARM_A);

    // Kích hoạt Alarm mới
    HAL_RTC_SetAlarm_IT(&hrtc, &alarm, RTC_FORMAT_BIN);
}
