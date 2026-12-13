/* This software is contributed or developed by KYOCERA Corporation.
 * (C) 2017 KYOCERA Corporation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 *
 */
#ifndef __KERNEL_KCBLOG_H__
#define __KERNEL_KCBLOG_H__


#ifdef KC_BATTERY_LOG_ENABLED
#include <linux/vendorlogger.h>
#define KCBLOG(tag, ...)  vendorlogger_write_to_log( tag, __VA_ARGS__)
#else
#define KCBLOG(tag, ...)  do{}while(0)
#endif


#endif
