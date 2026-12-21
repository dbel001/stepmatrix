#pragma once
#include <vector>
#include <algorithm>
#include <cmath>

// Linea di ritardo con lettura interpolata. read(1) = ultimo campione scritto.
struct DelayLine
{
    std::vector<float> buf;
    int w = 0, size = 8;

    void init (int n) { size = std::max (8, n); buf.assign ((size_t) size, 0.0f); w = 0; }

    void push (float x)
    {
        buf[(size_t) w] = x;
        if (++w >= size) w = 0;
    }

    float read (float d) const
    {
        d = std::min (std::max (d, 1.0f), (float) (size - 2));
        double p = (double) w - (double) d;
        if (p < 0.0) p += (double) size;
        int i0 = (int) p;
        const float f = (float) (p - (double) i0);
        if (i0 >= size) i0 -= size;
        int i1 = i0 + 1;
        if (i1 >= size) i1 = 0;
        return buf[(size_t) i0] + f * (buf[(size_t) i1] - buf[(size_t) i0]);
    }
};

// Buffer circolare con indici assoluti (T = campioni scritti finora)
struct Ring
{
    std::vector<float> b;
    long long size = 1, T = 0;

    void init (long long n) { size = std::max<long long> (16, n); b.assign ((size_t) size, 0.0f); T = 0; }
    void push (float x) { b[(size_t) (T % size)] = x; ++T; }

    float at (long long i) const
    {
        if (i < 0 || i >= T || i <= T - 1 - size) return 0.0f;
        return b[(size_t) (i % size)];
    }

    float atF (double p) const
    {
        const long long i = (long long) std::floor (p);
        const float f = (float) (p - (double) i);
        const float a = at (i), c = at (i + 1);
        return a + f * (c - a);
    }
};
