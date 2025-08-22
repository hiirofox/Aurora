#pragma once

#include "resynth.h"

class Aurora
{
private:
	Resynth rsl, rsr;
public:
	Aurora()
	{
	}
	void SetColorAndFB(float color, float fbv)
	{
		fbv *= 0.170;
		rsl.SetColorAndFB(color, fbv);
		rsr.SetColorAndFB(color, fbv);
	}
	void ProcessBlock(const float* inl, const float* inr, float* outl, float* outr, int numSamples)
	{
		rsl.ProcessBlock(inl, outl, numSamples);
		rsr.ProcessBlock(inr, outr, numSamples);
	}
};