/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2020 MediaTek Inc. All Rights Reserved.
 *
 * Author: Weijie Gao <weijie.gao@mediatek.com>
 */

#ifndef _BOARD_RALINK_DUAL_IMAGE_H_
#define _BOARD_RALINK_DUAL_IMAGE_H_

#include <linux/types.h>

struct nand_rootfs_info {
	u64 addr; /*偏移起始地址*/
	u64 size; /* 大小 */
	u32 blocksize;
};



int dual_image_check(void);

#endif /* _BOARD_RALINK_DUAL_IMAGE_H_ */
