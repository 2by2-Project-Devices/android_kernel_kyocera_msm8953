/*
 * This software is contributed or developed by KYOCERA Corporation.
 * (C) 2015-2018 KYOCERA Corporation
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
#ifndef _LEDS_QPNP_WLED_KYT32_H
#define _LEDS_QPNP_WLED_KYT32_H

/* WLED level (12 bit) for each of the 256 brightness steps of the panel */
static const u16 kyt32_wled_level[LED_FULL + 1] = {
	0, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48,
	48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 55, 61,
	69, 77, 83, 90, 99, 105, 113, 120, 127, 135, 143, 148, 157, 164, 173,
	178, 185, 194, 200, 208, 214, 222, 230, 237, 243, 251, 259, 266, 273,
	281, 287, 294, 303, 308, 317, 323, 331, 339, 346, 352, 360, 368, 375,
	381, 390, 397, 404, 411, 417, 426, 434, 439, 447, 455, 463, 469, 476,
	485, 491, 499, 506, 513, 521, 527, 534, 542, 550, 556, 564, 571, 579,
	585, 594, 599, 608, 615, 622, 630, 637, 643, 651, 659, 665, 673, 680,
	688, 695, 702, 709, 717, 725, 729, 738, 747, 747, 760, 776, 793, 823,
	840, 855, 871, 900, 913, 922, 931, 940, 950, 968, 986, 1005, 1023,
	1042, 1060, 1079, 1083, 1097, 1113, 1127, 1141, 1156, 1171, 1186,
	1200, 1213, 1229, 1245, 1259, 1274, 1288, 1303, 1318, 1332, 1346,
	1361, 1375, 1391, 1405, 1420, 1438, 1456, 1474, 1493, 1507, 1523,
	1552, 1567, 1596, 1610, 1639, 1654, 1684, 1698, 1727, 1742, 1771,
	1787, 1816, 1830, 1859, 1873, 1903, 1918, 1947, 1961, 1991, 2007,
	2035, 2051, 2080, 2093, 2123, 2137, 2166, 2182, 2211, 2225, 2255,
	2271, 2298, 2313, 2344, 2357, 2387, 2416, 2430, 2460, 2474, 2518,
	2548, 2591, 2621, 2664, 2694, 2738, 2768, 2811, 2841, 2885, 2914,
	2958, 2988, 3032, 3061, 3105, 3134, 3178, 3207, 3251, 3281, 3325,
	3353, 3398, 3427, 3471, 3501, 3544, 3573, 3617, 3661, 3691, 3735,
};

#endif /* _LEDS_QPNP_WLED_KYT32_H */
