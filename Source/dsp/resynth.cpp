#include "resynth.h"

void ResynthInit(ResynthData* p)
{
	memset(p, 0, sizeof(ResynthData));
	for (int i = 0; i < 65536; ++i)
	{
		//p->costable[i] = sinf((float)i * 2.0 * M_PI / 65536.0);
		p->costable[i] = ((float)i / 65536.0 - 0.5) * 2.0;

	}
	for (int i = 0; i < MaxResynthLen; ++i)
	{
		//p->osctsl[i] = rand() * rand();
		//p->osctsr[i] = rand() * rand();
		p->osctsl[i] = 0.0;
		p->osctsr[i] = 0.0;
	}
}
float warp_pi(float x)
{
	x /= 2.0 * M_PI;
	x -= roundf(x);
	return x * 2.0 * M_PI;
}
void ResynthProc(ResynthData* p,
	const float* inl, const float* inr,
	float* outl, float* outr,
	int numSamples, int hopSize, float pitch, float scale, float match_a, float mixa)
{

	scale = -scale / (2.0 * M_PI) * MaxResynthLen * 2;

	for (int i = 0; i < numSamples; ++i)
	{
		p->bufl[p->pos] = inl[i];
		p->bufr[p->pos] = inr[i];
		p->pos++;
		if (p->pos >= MaxResynthLen * 2)p->pos = 0;
		p->count++;
		if (p->count >= hopSize)
		{
			p->count = 0;
			int start = p->pos;
			for (int j = 0; j < MaxResynthLen * 2; ++j)
			{
				float window = 0.5 - 0.5 * cosf((float)j * M_PI / MaxResynthLen);
				p->tmpl[j].re = p->bufl[start] * window;
				p->tmpl[j].im = 0;
				p->tmpr[j].re = p->bufr[start] * window;
				p->tmpr[j].im = 0;
				start++;
				if (start >= MaxResynthLen * 2)start = 0;
			}
			fft_f32(p->tmpl, MaxResynthLen * 2, 1);
			fft_f32(p->tmpr, MaxResynthLen * 2, 1);
			p->harmn = MaxResynthLen / pitch;
			if (p->harmn > MaxResynthLen)p->harmn = MaxResynthLen;
			else if (p->harmn < 0)p->harmn = 0;
			float basefreq = pitch * 32768 / MaxResynthLen;
			for (int j = 0; j < p->harmn; ++j)
			{
				//考虑相位的问题
				//具体来说，频率有关相位差和hop长度
				float thetal = atan2f(p->tmpl[j].im, p->tmpl[j].re);
				float thetar = atan2f(p->tmpr[j].im, p->tmpr[j].re);
				float dtl = thetal - p->lastthetal[j];
				float dtr = thetar - p->lastthetar[j];
				float wl = warp_pi(dtl + (float)j * M_PI * hopSize / MaxResynthLen) / hopSize;
				float wr = warp_pi(dtr + (float)j * M_PI * hopSize / MaxResynthLen) / hopSize;
				p->lastthetal[j] = thetal;
				p->lastthetar[j] = thetar;

				float fl = wl * scale + j;
				float fr = wr * scale + j;
				p->oscfsl[j] = basefreq * fl;
				p->oscfsr[j] = basefreq * fr;

				p->oscasl[j] = p->gasl[j];
				p->oscasr[j] = p->gasr[j];
				int matchAPos = j * (pitch * match_a + (1.0 - match_a));
				float al = sqrtf(p->tmpl[matchAPos].re * p->tmpl[matchAPos].re + p->tmpl[matchAPos].im * p->tmpl[matchAPos].im);
				float ar = sqrtf(p->tmpr[matchAPos].re * p->tmpr[matchAPos].re + p->tmpr[matchAPos].im * p->tmpr[matchAPos].im);
				al = (1.0 - mixa) * al + mixa;
				ar = (1.0 - mixa) * ar + mixa;
				p->gasl[j] = al;
				p->gasr[j] = ar;
				p->dasl[j] = (p->gasl[j] - p->oscasl[j]) / hopSize;
				p->dasr[j] = (p->gasr[j] - p->oscasr[j]) / hopSize;

			}
		}

		float suml = 0;
		float sumr = 0;
		for (int j = 0; j < p->harmn; ++j)//加法核心
		{
			suml += p->costable[(unsigned short)p->osctsl[j]] * p->oscasl[j];
			sumr += p->costable[(unsigned short)p->osctsr[j]] * p->oscasr[j];
		}
		for (int j = 0; j < p->harmn; ++j)//振幅线性插值
		{
			p->oscasl[j] += p->dasl[j];
			p->oscasr[j] += p->dasr[j];
		}
		for (int j = 0; j < p->harmn; ++j)//更新频率
		{
			p->osctsl[j] += p->oscfsl[j];
			p->osctsr[j] += p->oscfsr[j];
		}
		outl[i] = suml / MaxResynthLen;
		outr[i] = sumr / MaxResynthLen;
	}
}
