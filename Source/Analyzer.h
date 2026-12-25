// Filter-bank analyzer, ported from seven-phases/spectrum-analyzer
// (MIT, (c) 2008-2015 Max Mikhailov). x86 SSE, portable C++.
#pragma once
#include <xmmintrin.h>
#include <atomic>
#include <cmath>
#include <cstring>

namespace sa {

constexpr double pi = 3.14159265358979323846;
inline double g2dB(double v) { return 8.685889638065037 * std::log(v); }
inline double dB2g(double v) { return std::exp(0.11512925464970229 * v); }

class Analyzer
{
public:
    static constexpr int MaxBands = 64, FrameSize = 256, N = 4;
    enum Channels { left, right, both, mix };

    struct Out { float p[MaxBands], a[MaxBands]; };

    double freqMin = 0, freqMax = 0;
    int    nBands  = 0;

    Analyzer() { reset(); }

    template <typename T>
    void process(const T* inL, const T* inR, int samples, int channels)
    {
        lock();
        for (int pos = 0; pos < samples; pos += FrameSize)
        {
            const int m = samples - pos < FrameSize ? samples - pos : FrameSize;
            switch (channels)
            {
                case left:  run<1, false>(inL + pos, inL + pos, m); break;
                case right: run<1, false>(inR + pos, inR + pos, m); break;
                case mix:   run<1, true> (inL + pos, inR + pos, m); break;
                default:    run<2, false>(inL + pos, inR + pos, m); break;
            }
        }
        unlock();
    }

    // returns the number of samples accumulated (for the average)
    int readPeaks(Out& out)
    {
        lock();
        for (int i = 0; i < padded(); i++)
        {
            _mm_storeu_ps(out.p + i * N, peak[i].p);
            _mm_storeu_ps(out.a + i * N, peak[i].a);
        }
        clear = true;
        const int ret = counter;
        unlock();
        return ret;
    }

    // not realtime-safe to call concurrently with itself; guards process()
    void update(double fs, int bpo)
    {
        lock();
        reset();

        const double fmin = 22, fmax = 29000;
        double f = 15.625;
        const double k = std::exp(std::log(2.0) / bpo);
        while (f < fmin)
            f *= k;
        freqMin = f;

        const double fanc = 1000;
        const double fedg = .94 * .5 * fs;
        const int    i    = int(.5 + std::log(fedg / (fanc * std::sqrt(k))) / std::log(k));
        const double fli  = 1 / (fanc * std::pow(k, i));
        const double r    = (1 - (fedg / std::sqrt(k)) * fli) * fli * fli;
        const double ferr = bpo == 3 ? .904 : bpo == 4 ? .905 : .909;

        int n = 0;
        double ff = (f / std::sqrt(k)) * (1 - r * f * f);
        while (n < MaxBands - 1)
        {
            const double q = 2 * bpo;
            const double w = 2 * pi * ff / fs;
            const double y = std::sin(w) / (q * (1 + std::cos(w * ferr)));
            const double a = 1 / (1 + y);
            const float c2 = float(a * (y - 1));
            const float c1 = float(a * 2 * std::cos(w));
            const float c0 = float((.5 / q) * (1 - c1 - c2));
            set(band[n / N].k[0], n % N, c0);
            set(band[n / N].k[1], n % N, c1);
            set(band[n / N].k[2], n % N, c2);

            const double e = emphasis(bpo, ff, fedg);
            set(band[n / N].e, n % N, float(e * e));

            ff = f * std::sqrt(k) * (1 - r * f * f);
            if (ff > fedg + 1 || ff > fmax)
                break;

            nBands  = ++n;
            freqMax = f;
            f *= k;
        }
        unlock();
    }

private:
    struct Band { __m128 k[3], z[2][2], p, a, e; };
    struct Peak { __m128 p, a; };

    Band  band[MaxBands / N];
    Peak  peak[MaxBands / N];
    float zlp[2] {};
    int   counter = 1;
    bool  clear = true;
    std::atomic_flag busy = ATOMIC_FLAG_INIT;

    void lock()   { while (busy.test_and_set(std::memory_order_acquire)) _mm_pause(); }
    void unlock() { busy.clear(std::memory_order_release); }

    int padded() const { return (1 + nBands + (N - 1)) / N; } // nBands + 1 filters

    static void set(__m128& v, int lane, float x)
    {
        alignas(16) float t[4];
        _mm_store_ps(t, v);
        t[lane] = x;
        v = _mm_load_ps(t);
    }

    static double emphasis(int bpo, double f, double fedg)
    {
        const double base = 1.025;
        f /= fedg;
        if (bpo == 6)
            return base + 2.2 * f * f * f - 1.25 * f * f * f * f * f;
        return base + f * f;
    }

    void reset()
    {
        counter = 1;
        clear = true;
        nBands = 0;
        std::memset(band, 0, sizeof(band));
        std::memset(peak, 0, sizeof(peak));
        zlp[0] = zlp[1] = 0;
    }

    static __m128 tick(float in, __m128 (&z)[2], const __m128 (&k)[3])
    {
        const __m128 out = z[0];
        z[0] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(in), k[0]),
                                     _mm_mul_ps(z[0], k[1])),
                          _mm_mul_ps(z[1], k[2]));
        z[1] = out;
        return out;
    }

    // difference of neighbouring filters -> band-pass
    static __m128 interband(__m128 x, __m128 prev)
    {
        const __m128 t = _mm_shuffle_ps(prev, x, _MM_SHUFFLE(0, 0, 3, 3));
        return _mm_sub_ps(x, _mm_shuffle_ps(t, x, _MM_SHUFFLE(2, 1, 2, 0)));
    }

    float zeroLP(float in, int c)
    {
        in += 1e-10f; // anti-denormal
        const float out = in + zlp[c];
        zlp[c] = in;
        return out;
    }

    template <int Ch, bool Mix, typename T>
    void run(const T* inL, const T* inR, int samples)
    {
        const int n = padded();
        for (int i = 0; i < samples; i++)
        {
            float in[2];
            in[0] = float(inL[i]);
            if (Mix)
                in[0] = (in[0] + float(inR[i])) * .5f;
            in[0] = zeroLP(in[0], 0);
            if (Ch == 2)
                in[1] = zeroLP(float(inR[i]), 1);

            __m128 prev[2] = {_mm_setzero_ps(), _mm_setzero_ps()};
            for (int m = 0; m < n; m++)
            {
                Band& b = band[m];
                for (int c = 0; c < Ch; c++)
                {
                    const __m128 x = tick(in[c], b.z[c], b.k);
                    const __m128 y = interband(x, prev[c]);
                    prev[c] = x;
                    const __m128 s = _mm_mul_ps(y, y);
                    b.p = _mm_max_ps(b.p, s);
                    b.a = _mm_add_ps(b.a, s);
                }
            }
        }
        save(n, Ch * samples);
    }

    void save(int n, int samples)
    {
        counter = clear ? samples : counter + samples;
        for (int i = 0; i < n; i++)
        {
            const __m128 p = _mm_mul_ps(band[i].p, band[i].e);
            const __m128 a = _mm_mul_ps(band[i].a, band[i].e);
            peak[i].p = clear ? p : _mm_max_ps(peak[i].p, p);
            peak[i].a = clear ? a : _mm_add_ps(peak[i].a, a);
            band[i].p = band[i].a = _mm_setzero_ps();
        }
        clear = false;
    }
};

} // namespace sa
