#pragma once

#include "resynth.h"

class Aurora
{
private:
	ResynthData rs;
public:
	Aurora()
	{
		ResynthInit(&rs);
	}
	void ProcessBlock(const float* inl, const float* inr, float* outl, float* outr, int numSamples)
	{
		ResynthProc(&rs, inl, inr, outl, outr, numSamples, MaxResynthLen / 4.0, 1.0, 1.0, 0.0, 0.0);
	}
};