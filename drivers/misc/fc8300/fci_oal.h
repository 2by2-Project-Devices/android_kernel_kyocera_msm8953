/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright(c) 2013 FCI Inc. All Rights Reserved
 */

#ifndef __FCI_OAL_H__
#define __FCI_OAL_H__

#include <linux/delay.h>

/* Every caller is in process context, there is no need to spin */
static inline void msWait(int ms)
{
	usleep_range(ms * 1000, ms * 1000 + 200);
}

#endif /* __FCI_OAL_H__ */
