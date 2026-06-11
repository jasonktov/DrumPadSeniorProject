/*
 * adc.c
 *
 *  Created on: Mar 7, 2026
 *      Author: robot
 */

#include "adc.h"

extern ADC_HandleTypeDef hadc1;
extern USBD_HandleTypeDef hUsbDeviceFS;

typedef struct
{
  uint8_t MODIFIER;
  uint8_t RESERVED;
  uint8_t KEYCODE1;
  uint8_t KEYCODE2;
  uint8_t KEYCODE3;
  uint8_t KEYCODE4;
  uint8_t KEYCODE5;
  uint8_t KEYCODE6;
}keys_s;

enum pad_state_e{
  UP,
  FIRST_UP,
  DOWN,
  FIRST_DOWN
};

#define FILTER_LEN 30bbb
uint16_t adc_buff[2];
uint16_t last_buff[2];

int16_t pad1_buff[FILTER_LEN];
int16_t pad2_buff[FILTER_LEN];

int16_t pad1_out;
int16_t pad2_out;

int count;
int adc_i;
int adc_done;

enum pad_state_e pad1_state;
enum pad_state_e pad2_state;

#define DOWN_THRESH 7
#define UP_THRESH 7
#define PAD1_KEY 0x05
#define PAD2_KEY 0x06

void ADC_Init(){
  count = 0;
  pad1_out = 0;
  pad2_out = 0;
  adc_done = 0;

  pad1_state = UP;
  pad2_state = UP;
  memset(adc_buff, 0, sizeof(uint16_t) * 2);
  memset(last_buff, 0, sizeof(uint16_t) * 2);
  memset(pad1_buff, 0, sizeof(int16_t) * FILTER_LEN);
  memset(pad2_buff, 0, sizeof(int16_t) * FILTER_LEN);
}

static void resetStates(){
  switch(pad1_state){
  case FIRST_UP:
    pad1_state = UP;
    break;
  case FIRST_DOWN:
    pad1_state = DOWN;
    break;
  default:
  }

  switch(pad2_state){
  case FIRST_UP:
    pad2_state = UP;
    break;
  case FIRST_DOWN:
    pad2_state = DOWN;
    break;
  default:
  }
}

static void fillBuff(void){
  pad1_buff[count % FILTER_LEN] = adc_buff[0];
  pad2_buff[count % FILTER_LEN] = adc_buff[1];

  pad1_out = pad1_buff[count % FILTER_LEN] - pad1_buff[(count - FILTER_LEN - 1) % FILTER_LEN];
  pad2_out = pad2_buff[count % FILTER_LEN] - pad2_buff[(count - FILTER_LEN - 1) % FILTER_LEN];

  count++;
}

static void evalThresh(){
  if(pad1_state == UP && pad1_out <= -1 * DOWN_THRESH){
    pad1_state = FIRST_DOWN;
  }
  if(pad1_state == DOWN && pad1_out >= UP_THRESH){
    pad1_state = FIRST_UP;
  }
  if(pad2_state == UP && pad2_out >= DOWN_THRESH){
    pad2_state = FIRST_DOWN;
  }
  if(pad2_state == DOWN && pad2_out <= UP_THRESH){
    pad2_state = FIRST_UP;
  }
}

static void sendKeys(){
  int send = 0;
  keys_s keys = {0,0,0,0,0,0,0,0};
  if(pad1_state == FIRST_DOWN){
    send = 1;
    keys.KEYCODE1 = PAD1_KEY;
  }

  if(pad2_state == FIRST_DOWN){
    send = 1;
    keys.KEYCODE2 = PAD2_KEY;
  }

  if(send){
    USBD_HID_SendReport(&hUsbDeviceFS, (uint8_t*)&keys, 8);
    HAL_Delay(10);

    keys.KEYCODE1 = 0;
    keys.KEYCODE2 = 0;
    USBD_HID_SendReport(&hUsbDeviceFS, (uint8_t*)&keys, 8);
  }
}


void ADC_Task(){
  while(1){
    HAL_ADC_Start_IT(&hadc1);
    while(!adc_done);

    if(adc_i % 2){
      adc_buff[0] = HAL_ADC_GetValue(&hadc1);
    }else{
      adc_buff[1] = HAL_ADC_GetValue(&hadc1);
      adc_buff[1] = 0;

      resetStates();
      fillBuff();
      evalThresh();
      sendKeys();
    }

    adc_i++;
    HAL_Delay(5);
    adc_done = 0;
  }
}


void ADC_IRQHandler(void)
{
  adc_done = 1;
  HAL_ADC_IRQHandler(&hadc1);
}
