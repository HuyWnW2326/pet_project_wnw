/* app/balance/util.h */

#ifndef BALANCE_UTIL_H
#define BALANCE_UTIL_H

#define UTIL_PI      3.14159265358979f
#define UTIL_DEG2RAD (UTIL_PI / 180.0f)
#define UTIL_G       9.81f /* [m/s^2] */

float util_clamp(float val, float min, float max);

#endif /* BALANCE_UTIL_H */
