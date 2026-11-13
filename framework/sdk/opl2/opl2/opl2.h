#pragma once

#include <stdint.h>

typedef struct OPL2_t OPL2_t;

OPL2_t *OPL2_Create(void);
void OPL2_Destroy(OPL2_t *opl);
void OPL2_Init(OPL2_t *opl, int32_t audioOutputFrequency);
void OPL2_WritePort(OPL2_t *opl, uint16_t reg_num, uint8_t val);
void OPL2_RenderSamples(OPL2_t *opl, float *mixBuf, int32_t numSamples);
float OPL2_GetChannelRMS(const OPL2_t *opl, int32_t channel);
void OPL2_SetChannelMuteMask(OPL2_t *opl, uint16_t mask);
