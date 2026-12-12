#include <math.h>
#include "contract.h"

float cos_derivative(float a, float dx)
{
    return (cosf(a + dx) - cosf(a - dx)) / (2.0f * dx);
}

float e(int x)
{
    float sum = 1.0f;
    float term = 1.0f;

    for (int n = 1; n <= x; n++)
    {
        term = term / n;
        sum = sum + term;
    }
    return sum;
}
