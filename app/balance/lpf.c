/* app/balance/lpf.c */

#include <stdbool.h>

#include "lpf.h"

void lpf_init(lpf_t *lpf, float alpha)
{
    lpf->alpha  = alpha;
    lpf->output = 0.0f;
    lpf->empty  = true;
}

float lpf_update(lpf_t *lpf, float input)
{
    if (lpf->empty)
    {
        lpf->empty  = false;
        lpf->output = input;
    }
    else
    {
        lpf->output = (lpf->alpha * input) + ((1.0f - lpf->alpha) * lpf->output);
    }
    return lpf->output;
}

void lpf_reset(lpf_t *lpf)
{
    lpf->empty = true;
}
