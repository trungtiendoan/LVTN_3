/*
 * bh1750.h
 *
 *	The MIT License.
 *  Created on: 02.12.2018
 *      Author: Mateusz Salamon
 *		www.msalamon.pl
 *		mateusz@msalamon.pl
 *
 *	https://msalamon.pl/pomiar-natezenia-swiatla-z-wykorzystaniem-stm32/
 *	https://github.com/lamik/Light_Sensors_STM32
 */

#ifndef BH1750_H_
#define BH1750_H_



typedef enum
{
    LIGHT_EVENT_NONE = 20,
    LIGHT_EVENT_DARK,
    LIGHT_EVENT_BRIGHT,
    LIGHT_EVENT_CHANGE

} Light_Event_t;
#define LIGHT_DARK_THRESHOLD       30.0f
#define LIGHT_BRIGHT_THRESHOLD     80.0f

#define LIGHT_CHANGE_MIN           50.0f
#define LIGHT_CHANGE_RATIO         0.5f
typedef enum
{
    LIGHT_STATE_UNKNOWN = 0,
    LIGHT_STATE_DARK,
    LIGHT_STATE_BRIGHT
} Light_State_t;
typedef struct {
	 float previous_lux;
	 uint8_t light_initialized ;
	 Light_State_t light_state;
	 uint32_t last_send;
}light_manager_t;

Light_Event_t BH1750_ProcessLightEvent(float lux);
float get_previous_flux(void);
#define BH1750_ADDRESS			(0x23<<1)

#define	BH1750_POWER_DOWN		0x00
#define	BH1750_POWER_ON			0x01
#define	BH1750_RESET			0x07
#define	BH1750_DEFAULT_MTREG	69

#define BH1750_CONVERSION_FACTOR	1.2

typedef enum {
	BH1750_OK		= 0,
	BH1750_ERROR	= 1
} BH1750_STATUS;

typedef enum
{
    CONTINUOUS_HIGH_RES_MODE  	= 0x10,
    CONTINUOUS_HIGH_RES_MODE_2 	= 0x11,
    CONTINUOUS_LOW_RES_MODE 	= 0x13,
    ONETIME_HIGH_RES_MODE 		= 0x20,
    ONETIME_HIGH_RES_MODE_2 	= 0x21,
    ONETIME_LOW_RES_MODE 		= 0x23
}bh1750_mode;

BH1750_STATUS BH1750_Init(I2C_HandleTypeDef *hi2c);
BH1750_STATUS BH1750_Reset(void);
BH1750_STATUS BH1750_PowerState(uint8_t PowerOn);
BH1750_STATUS BH1750_SetMtreg(uint8_t Mtreg);
BH1750_STATUS BH1750_SetMode(bh1750_mode Mode);
BH1750_STATUS BH1750_TriggerManualConversion(void);
BH1750_STATUS BH1750_ReadLight(float *Result);

#endif /* BH1750_H_ */
