/* app/balance/lpf.h */

#ifndef BALANCE_LPF_H
#define BALANCE_LPF_H

#include <stdbool.h>

/* First-order low-pass filter: y = alpha * x + (1 - alpha) * y_prev. alpha is the weight of the
 * NEW sample: smaller is smoother and lags more. */
typedef struct
{
    float alpha;
    float output;
    bool empty; /* the next sample seeds the filter, so it does not ramp up from 0 */
} lpf_t;

void lpf_init(lpf_t *lpf, float alpha);
float lpf_update(lpf_t *lpf, float input);
void lpf_reset(lpf_t *lpf);

#endif /* BALANCE_LPF_H */
