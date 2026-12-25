/*
 * This software is contributed or developed by KYOCERA Corporation.
 * (C) 2016-2018 KYOCERA Corporation
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#ifndef _LINUX_KC_LED_H
#define _LINUX_KC_LED_H

#include <linux/types.h>

#if defined(CONFIG_MACH_KYOCERA_KYT32) && defined(CONFIG_LEDS_QPNP_WLED)
void kyt32_wled_set_lcd_power(bool on);
#else
static inline void kyt32_wled_set_lcd_power(bool on) { }
#endif

#endif /* _LINUX_KC_LED_H */
