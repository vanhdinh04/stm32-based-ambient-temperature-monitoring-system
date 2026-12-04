#include "global_vars.h"
float g_temperature = 0.0f;
// tempMutexHandle duoc CubeMX dinh nghia trong freertos.c — dùng extern là duoc
uint8_t g_rxByte          = 0;
uint8_t g_rxBuf[RX_BUF_SIZE] = {0};
uint8_t g_rxIdx           = 0;
