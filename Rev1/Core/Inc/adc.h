/*
 * adc.h
 *
 *  Created on: Mar 7, 2026
 *      Author: robot
 */

#ifndef INC_ADC_H_
#define INC_ADC_H_

#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_adc_ex.h"
#include "stm32f4xx_hal_adc.h"

#include "usb_device.h"
#include "usbd_hid.h"

#include <stdint.h>

void ADC_Init();
void ADC_Task();
#endif /* INC_ADC_H_ */
