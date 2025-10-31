#pragma once

#define _USE_MATH_DEFINES
#include <math.h>
#include "fft.h"

struct TableQuadOscs//还是打表快
{
	constexpr static int NumOscs = 2048;
	constexpr static int TableLen = 512;
	float dt[NumOscs] = { 0 }, phase[NumOscs] = { 0 };
	float amp[NumOscs] = { 0 };
	float fb[NumOscs] = { 0 };
	float fbv = 0.171, color = 1.0;
	float costable[TableLen + 1];
	inline void InitTabel()
	{
		for (int i = 0; i < TableLen; ++i)
		{
			costable[i] = cosf((float)i * 2.0 * M_PI / TableLen);
		}
		costable[TableLen] = costable[0];
	}
	inline float fast_cosf(float x)
	{
		//return costable[(x * TableLen)&(TableLen-1)];

		x = x * TableLen;
		int pos = x;
		float indexf = x - pos;
		pos = pos & (TableLen - 1);
		//linear interpolation
		return costable[pos] + (costable[pos + 1] - costable[pos]) * indexf;
	}

	inline double GetPhase(int bin)
	{
	}
	inline void SetPhase(int bin, double Phase)
	{
	}
	inline void UpdataFreq(int bin, float freq)
	{
		dt[bin] = freq;
	}
	inline void UpdataAmp(int bin, float amp)
	{
		this->amp[bin] = amp;
	}
	inline float Process(int numBins)
	{
		float sum = 0;
		for (int i = 0; i < numBins; ++i)
		{
			float fbv0 = fb[i] * fbv;
			float fbv1 = fbv0 > 0 ? fbv0 : 0;
			float fbv2 = fbv0 - fbv1;
			fb[i] = fast_cosf(phase[i] + fbv1 * color + fbv2);
			sum += fb[i] * amp[i];
			//sum += (phase[i] * 2.0 - 1.0) * amp[i];
			phase[i] += dt[i];
			phase[i] -= (int)phase[i];
		}
		return sum;
	}
	inline void ResetPhase()
	{
		for (int i = 0; i < NumOscs; ++i)
		{
			phase[i] = (float)(rand() % 10000) / 10000.0 * (rand() % 2 ? 1 : -1);
			//phase[i] = 0;
		}
	}
};

class Resynth
{

private:
	constexpr static int FFTSize = 4096;
	constexpr static float toneRangeK = 0.036;
	constexpr static int numOsc = toneRangeK * FFTSize;
	float SampleRate = 48000;
	int minTone = 72 - 12;
	int numTones = logf(SampleRate * toneRangeK) / logf(2.0) * 12.0 - 12.0 - minTone;

	int windowSize = FFTSize;
	int hopSize = FFTSize / 3;

	float inbuf[FFTSize];
	float fftdatre1[FFTSize];
	float fftdatim1[FFTSize];
	int pos = 0, hopPos = 0;

	float normv = 1.0;

	float window[FFTSize];
	void UpdataWindow()
	{
		float energy = 0;
		for (int j = 0; j < windowSize; ++j)
		{
			float v = (1.0 - cosf(2.0 * M_PI * j / windowSize)) * 0.5;
			window[j] = v;
			energy += v;
		}
		float n = (FFTSize / 4) / hopSize;
		normv = 1.0 / (FFTSize * n);
	}

	float lastphase[FFTSize / 2] = { 0 };
	TableQuadOscs oscs1;
	TableQuadOscs oscs2;//unison

	float amp[FFTSize / 2] = { 0 };//幅度值
	float lastAmp[FFTSize / 2] = { 0 };//上次的幅度值
	float mixv = 0.0, mixdt = 0.0;

	float unisonv = 1.01;
	float attackv = 1.0, releasev = 0.1;

	float sumFreqs[2848];//2048肯定够
	float sumMags[2048];

protected:
	inline float warp_pi(float x)
	{
		x /= 2.0 * M_PI;
		x -= roundf(x);
		return x * 2.0 * M_PI;
	}
	void ProcessSTFT(float* rev1, float* imv1, int numBins, int hopSize)
	{

		for (int j = 0; j < numBins; ++j)
		{
			lastAmp[j] = amp[j];
			//amp[j] = 0;
		}

		for (int j = 0; j < numTones; ++j)
		{
			sumFreqs[j] = 0.0f;
			sumMags[j] = 0.0f;
		}

		for (int j = 1; j < numBins; ++j)
		{
			float theta = atan2f(rev1[j], imv1[j]);
			float mag = sqrtf(rev1[j] * rev1[j] + imv1[j] * imv1[j]);
			float dt = theta - lastphase[j];
			lastphase[j] = theta;

			float w = warp_pi(dt + (float)j * M_PI * hopSize / FFTSize * 2) / hopSize;
			float f = -w / (2.0 * M_PI) * FFTSize + j;
			f = f / FFTSize;
			/*
			if (f > 0.0 && f < 1.0)
			{
				oscs.UpdataFreq(j, f);
				amp[j] = mag;
			}
			else
			{
				amp[j] = 0;
			}*/

			float hz = f * SampleRate;
			float tone = logf(hz) / logf(2.0) * 12.0 - 12.0;
			if (tone > minTone && tone < numTones + minTone)
			{
				int bin = (int)(tone - minTone + 0.5);
				sumFreqs[bin] += f * mag;
				sumMags[bin] += mag;
			}
		}

		for (int j = 0; j < numTones; ++j)
		{
			float a = sumFreqs[j] / (sumMags[j] + 0.0000001);//bin的瞬时频率
			float b = powf(2.0, ((float)j + minTone + 12.0 + 0.5) / 12.0) / SampleRate;//中心频率
			//float mix = sumMags[j] / (sumMags[j] + amp[j] + 0.0000001) * 2.0;
			//if (mix < 0.0)mix = 0.0;
			//if (mix > 1.0)mix = 1.0;
			//sumFreqs[j] = a * mix + b * (1.0 - mix);
			sumFreqs[j] = b;
		}
		for (int j = 0; j < numTones; ++j)
		{
			oscs1.UpdataFreq(j, sumFreqs[j] / unisonv);
			oscs2.UpdataFreq(j, sumFreqs[j] * unisonv);
			//amp[j] = sumMags[j];
			//amp[j] += 0.05 * (sumMags[j] - amp[j]);
			if (amp[j] < sumMags[j])amp[j] += attackv * (sumMags[j] - amp[j]);
			else amp[j] += releasev * (sumMags[j] - amp[j]);
		}

		mixv = 0;
		mixdt = 1.0 / hopSize;
	}
public:
	Resynth() {
		memset(inbuf, 0, sizeof(inbuf));
		memset(fftdatre1, 0, sizeof(fftdatre1));
		memset(fftdatim1, 0, sizeof(fftdatim1));
		memset(lastphase, 0, sizeof(lastphase));
		UpdataWindow();
		oscs1.InitTabel();
		oscs1.ResetPhase();
		oscs2.InitTabel();
		oscs2.ResetPhase();
	}
	void SetWindowAndHop(float window, float hop)//window = 1.0,hop = 0.25 is good
	{
		windowSize = window * FFTSize;
		hopSize = hop * FFTSize;
		UpdataWindow();
	}
	void SetColorAndFB(float color, float fbv)
	{
		oscs1.color = color;
		oscs1.fbv = fbv;
		oscs2.color = color;
		oscs2.fbv = fbv;
	}
	void SetSampleRate(float sampleRate)
	{
		SampleRate = sampleRate;
		numTones = logf(SampleRate * toneRangeK) / logf(2.0) * 12.0 - 12.0 - minTone;
	}
	void SetUnisonV(float unisonv)
	{
		this->unisonv = expf(unisonv / 100.0);
	}
	void SetAttackRelease(float attack, float release)
	{
		attackv = attack;
		releasev = release;
	}
	int GetWindowSize() { return windowSize; }
	int GetHopSize() { return hopSize; }
	int GetFFTSize() { return FFTSize; }

	void ProcessBlock(const float* in, float* out1, float numSamples)
	{
		for (int i = 0; i < numSamples; ++i)
		{
			inbuf[pos] = in[i];
			pos++;
			hopPos++;
			if (pos >= FFTSize)pos = 0;
			if (hopPos >= hopSize)//填充完了！
			{
				hopPos = 0;
				for (int j = 0; j < windowSize; ++j)//灌
				{
					fftdatre1[j] = inbuf[(pos + j) % FFTSize] * window[j];
					fftdatim1[j] = 0;
				}
				for (int j = windowSize; j < FFTSize; ++j)//灌
				{
					fftdatre1[j] = 0;
					fftdatim1[j] = 0;
				}

				fft_f32(fftdatre1, fftdatim1, FFTSize, 1);//fft
				ProcessSTFT(fftdatre1, fftdatim1, numOsc, hopSize);//analize
				//ProcessSTFT(fftdatre1, fftdatim1, FFTSize / 2, hopSize);//analize
			}
			/*
			//updata amp
			for (int j = 0; j < numOsc; ++j)
			{
				float ampv = lastAmp[j] * (1.0 - mixv) + amp[j] * mixv;
				oscs.UpdataAmp(j, ampv);
			}
			mixv += mixdt;
			//resynth
			float sum = oscs.Process(numOsc);
			sum /= FFTSize / 2;
			out1[i] = sum;
			*/


			for (int j = 0; j < numTones; ++j)
			{
				float ampv = lastAmp[j] + (amp[j] - lastAmp[j]) * mixv;
				oscs1.UpdataAmp(j, ampv);
				oscs2.UpdataAmp(j, ampv);
			}
			mixv += mixdt;
			float sum = oscs1.Process(numTones) + oscs2.Process(numTones);
			sum /= FFTSize / 2;
			out1[i] = sum;

		}
	}
};