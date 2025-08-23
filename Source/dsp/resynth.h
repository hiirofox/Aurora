#pragma once

#define _USE_MATH_DEFINES
#include <math.h>
#include "fft.h"

struct TableQuadOscs//还是打表快
{
	constexpr static int NumOscs = 2048;
	constexpr static int TableLen = 65536;
	float dt[NumOscs] = { 0 }, phase[NumOscs] = { 0 };
	float amp[NumOscs] = { 0 };
	float fb[NumOscs] = { 0 };
	float fbv = 0.171, color = 1.0;
	float costable[TableLen + 1];
	/*
	bool enable[NumOscs] = { true };//是否启用
	inline void SetState(int bin, bool state)
	{
		enable[bin] = state;
	}*/
	inline void InitTabel()
	{
		for (int i = 0; i < TableLen; ++i)
		{
			costable[i] = cosf((float)i * 2.0 * M_PI / TableLen);
		}
		costable[65536] = costable[0];
	}
	inline float fast_cosf(float x)
	{
		//return costable[(unsigned short)(x * TableLen)];
		
		x = x * TableLen;
		int pos = x;
		float indexf = x - pos;
		pos = (unsigned short)pos;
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
			//if (enable[i])//是否启用
			//{
			float fbv0 = fb[i] * fbv;
			float fbv1 = fbv0 > 0 ? fbv0 : 0;
			float fbv2 = fbv0 - fbv1;
			fb[i] = fast_cosf(phase[i] + fbv1 * color + fbv2);
			sum += fb[i] * amp[i];
			//sum += (phase[i] * 2.0 - 1.0) * amp[i];
			phase[i] += dt[i];
			phase[i] -= (int)phase[i];
			//}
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
	constexpr static int numOsc = 0.036 * FFTSize;
	int windowSize = FFTSize;
	int hopSize = FFTSize / 4;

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
	TableQuadOscs oscs;

	float amp[FFTSize / 2] = { 0 };//幅度值
	float lastAmp[FFTSize / 2] = { 0 };//上次的幅度值
	float mixv = 0.0, mixdt = 0.0;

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
			amp[j] = 0;
		}

		for (int j = 1; j < numBins; ++j)
		{
			float theta = atan2f(rev1[j], imv1[j]);
			float mag = sqrtf(rev1[j] * rev1[j] + imv1[j] * imv1[j]);
			float dt = theta - lastphase[j];
			lastphase[j] = theta;

			float wl = warp_pi(dt + (float)j * M_PI * hopSize / FFTSize * 2) / hopSize;
			float fl = -wl / (2.0 * M_PI) * FFTSize + j;
			fl = fl / FFTSize;

			if (fl > 0.0 && fl < 1.0)
			{
				oscs.UpdataFreq(j, fl);
				amp[j] = mag;
			}
			else
			{
				amp[j] = 0;
			}
		}
		/*
		float suma = 0;
		for (int j = 1; j < numBins; ++j)
		{
			suma += amp[j];
		}
		float limitv = suma / numBins * 0.5;
		for (int j = 1; j < numBins; ++j)
		{
			if (amp[j] < limitv)
			{
				oscs.SetState(j, false);//禁用
			}
			else
			{
				oscs.SetState(j, true);//启用
			}
		}*/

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
		oscs.InitTabel();
		oscs.ResetPhase();
	}
	void SetWindowAndHop(float window, float hop)//window = 1.0,hop = 0.25 is good
	{
		windowSize = window * FFTSize;
		hopSize = hop * FFTSize;
		UpdataWindow();
	}
	void SetColorAndFB(float color, float fbv)
	{
		oscs.color = color;
		oscs.fbv = fbv;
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
			}

			//updata amp

			for (int j = 0; j < numOsc; ++j)
			{
				float ampv = lastAmp[j] * (1.0 - mixv) + amp[j] * mixv;
				oscs.UpdataAmp(j, ampv);
			}
			mixv += mixdt;

			//resynth

			float sum = 0;
			/*
			for (int j = 0; j < numOsc; ++j)
			{
				sum += oscs[j].Process();
			}*/
			sum = oscs.Process(numOsc);
			sum /= FFTSize / 2;
			out1[i] = sum;
		}
	}
};