#include <math.h>
#include "contract.h"

float cos_derivative(float a, float dx)
{
    return (cosf(a + dx) - cosf(a)) / dx;
}

float e(int x)
{
    return powf(1.0f + 1.0f / x, x);
}
