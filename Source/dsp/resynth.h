#pragma once

#define _USE_MATH_DEFINES
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "complex.h"
#include "fft.h"

#define MaxResynthLen 2048//我觉得的最佳参数

typedef struct
{
	int harmn;
	unsigned int osctsl[MaxResynthLen];//谐波的t (通过溢出重置)
	unsigned int osctsr[MaxResynthLen];
	int oscfsl[MaxResynthLen];//谐波的频率
	int oscfsr[MaxResynthLen];

	float oscasl[MaxResynthLen];//谐波的振幅
	float oscasr[MaxResynthLen];
	float gasl[MaxResynthLen];//目标振幅
	float gasr[MaxResynthLen];
	float dasl[MaxResynthLen];//振幅的差
	float dasr[MaxResynthLen];

	float lastthetal[MaxResynthLen];//上一帧的相位
	float lastthetar[MaxResynthLen];

	float bufl[MaxResynthLen * 2];//存buffer的(用来喂fft)
	float bufr[MaxResynthLen * 2];
	complex_f32_t tmpl[MaxResynthLen * 2];//用来fft的
	complex_f32_t tmpr[MaxResynthLen * 2];
	int pos;
	int count;

	float costable[65536];//余弦表(unsigned short)
}ResynthData;

void ResynthInit(ResynthData* p);
void ResynthProc(ResynthData* p,
	const float* inl, const float* inr,
	float* outl, float* outr,
	int numSamples, int hopSize, float pitch, float scale, float match_a,float mixa);