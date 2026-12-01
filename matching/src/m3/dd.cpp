// Game functions of the m3 share (hundred-and-eighth batch).
#include "matching.h"
#include <stdlib.h>
#include <math.h>

struct Rating_m3dd
{
    float rating;
    int games;
    int rank;
};

struct Entry_m3dd
{
    Rating_m3dd *r;
    int score;
};

extern float g_5ced30[24];

void FUN_4eef70(Entry_m3dd *e, int n)
{
    int i;
    float *delta;
    if (n <= 1)
        return;
    delta = (float *)malloc(n * 4);
    for (i = 0; i < n; i++)
    {
        float expect = 0.0f;
        float actual = 0.0f;
        for (int j = 0; j < n; j++)
        {
            if (j == i)
                continue;
            float p = 1.0f / ((float)pow(10.0, (double)((e[j].r->rating - e[i].r->rating) * 0.0025f)) + 1.0f);
            float table[3];
            int s;
            table[0] = 0.0f;
            table[1] = 0.5f;
            table[2] = 1.0f;
            s = e[j].score - e[i].score;
            if (s > 0)
                s = 1;
            else if (s < 0)
                s = -1;
            expect += p;
            actual += table[s + 1];
        }
        delta[i] = actual - expect;
    }
    for (i = 0; i < n; i++)
    {
        float d = delta[i];
        Rating_m3dd *r = e[i].r;
        float k;
        int rank;
        r->games += n - 1;
        if (2100.0f > r->rating)
            k = 32.0f;
        else if (2400.0f > r->rating)
            k = 24.0f;
        else
            k = 16.0f;
        r->rating += k * d;
        if (0.0f > r->rating)
            r->rating = 0.0f;
        rank = -1;
        for (int c = 0; c < 24; c++)
        {
            if (g_5ced30[c] > r->rating)
            {
                rank = c;
                break;
            }
        }
        r->rank = rank;
    }
    free(delta);
}
KEEP_FUNCTION(FUN_4eef70)
