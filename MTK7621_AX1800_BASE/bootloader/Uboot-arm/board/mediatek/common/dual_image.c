// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2020 MediaTek Inc. All Rights Reserved.
 *
 * Author: Weijie Gao <weijie.gao@mediatek.com>
 */

#include <common.h>
#include <linux/mtd/mtd.h>
#include <command.h>
#include <watchdog.h>
#include <malloc.h>
#include <asm/byteorder.h>
#include <jffs2/jffs2.h>
#include <nand.h>
#include <image.h>
#include "dual_image.h"

#ifdef DUAL_IMAGE_SUPPORT
extern int nand_curr_device;
extern nand_info_t nand_info[CONFIG_SYS_MAX_NAND_DEVICE];
#define PART_FDT_MAGIC      0xD00DFEED
#define PART_MAGIC          0x58881688


#define SQUASHFS_MAGIC		0x73717368

typedef  struct squashfs_super_block {
	__le32 s_magic;
	__le32 pad0[9];
	__le64 bytes_used;
}squashfs_super_block_t;


#define CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE		0x2000000

static int check_image_info(ulong addr)
{
	
	void *hdr = (void *)addr;

	printf("\n## Checking Image at %08lx ...\n", addr);

	switch (genimg_get_format(hdr)) {
	case IMAGE_FORMAT_LEGACY:
		puts("   Legacy image found\n");
		if (!image_check_magic(hdr)) {
			puts("   Bad Magic Number\n");
			return 1;
		}

		if (!image_check_hcrc(hdr)) {
			puts("   Bad Header Checksum\n");
			return 1;
		}

		image_print_contents(hdr);

		puts("   Verifying Checksum ... ");
		if (!image_check_dcrc(hdr)) {
			puts("   Bad Data CRC\n");
			return 1;
		}
		puts("OK\n");
		return 0;
#if defined(CONFIG_FIT)
	case IMAGE_FORMAT_FIT:
		puts("   FIT image found\n");

		if (!fit_check_format(hdr)) {
			puts("Bad FIT image format!\n");
			return 1;
		}

		if (!fit_all_image_verify(hdr)) {
			puts("Bad hash in FIT image!\n");
			return 1;
		}

		return 0;
#endif
	default:
		puts("Unknown image format!\n");
		break;
	}

	return 1;
}
static int get_rootfs_size( ulong load_addr  , loff_t offset , unsigned long pKernelSize , struct nand_rootfs_info * pstNandRootfsInfo )
{
	int ret = true;
	u8 buff[256] = {0};
	uint64_t size = 0;
	u32 blocksize_mask;
	u64 startOffset = 0;
	u64 rootfsOffset = offset;
	bool rootfs_truncated = false;
	squashfs_super_block_t *sb = (squashfs_super_block_t *)(load_addr);

	blocksize_mask = pstNandRootfsInfo->blocksize - 1;
	rootfsOffset = (rootfsOffset + blocksize_mask) & (~blocksize_mask);
	startOffset = rootfsOffset;

	//printf("[LCC] %s : load_addr is 0x%llx\n" , __func__ , load_addr  	);
	//printf("[LCC] %s : offset    is 0x%llx\n" , __func__ , offset 	 	);
	//printf("[LCC] %s : pSize     is 0x%llx\n" , __func__ , pKernelSize  );
	//printf("[LCC] %s : rootfsoff is 0x%llx\n" , __func__ , rootfsOffset );

	sprintf(buff , "setenv boot_rd_rootfs \"nand read ${loadaddr} 0x%llx 0x%llx\" ; run boot_rd_rootfs" , rootfsOffset, CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE);
	//printf("[LCC] %s : %s \n" , __func__ , buff );
	run_command(buff, 0);
	
	while (rootfsOffset < CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE - sizeof(squashfs_super_block_t) + offset ) {
		
		//printf("[LCC] %s : checking at 0x%llx , magic is [0x%08x], size is [0x%llx]\n",
		//	  __func__, rootfsOffset - startOffset , le32_to_cpu(sb->s_magic), le64_to_cpu(sb->bytes_used));

		/* 检查TAG */
		if (le32_to_cpu(sb->s_magic) != SQUASHFS_MAGIC)
			goto next_offset;

		/* 检查大小，如果它加上内核的大小比分区还大，那么肯定是不完整的 */
		size = le64_to_cpu(sb->bytes_used);
		if (rootfsOffset + size > CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE+offset ) {
			rootfs_truncated = true;
			goto next_offset;
		}

		pstNandRootfsInfo->addr = rootfsOffset - startOffset;
		pstNandRootfsInfo->size = size;

		//printf("[LCC] %s : found at 0x%llx\n" , __func__ , pstNandRootfsInfo->addr );

		return true;

	next_offset:
			rootfsOffset += pstNandRootfsInfo->blocksize;
			sb = (squashfs_super_block_t *)(((void *)sb)+pstNandRootfsInfo->blocksize);
	}

	if (rootfs_truncated)
		printf("[LCC] %s : RootFS is incomplete\n", __func__);
	else
		printf("[LCC] %s : RootFS not found\n", __func__);

	return false;


}



static int get_image_size(ulong load_addr, unsigned long *pSize, unsigned long *pBlks)
{
	image_header_t *img_hdr = (image_header_t *)load_addr;
	unsigned long img_addr = (unsigned long)load_addr;
	unsigned long img_size = 0;
	unsigned long blk_size = CONFIG_MAX_NAND_PAGE_SIZE;
	unsigned long img_blks = 0;
	int iRet = -1;

	if(PART_FDT_MAGIC == (unsigned long) fdt_magic(img_addr)) //This is fit image
	{
		/*
		* If img_size is large than 0, it specifies that user assigns a image size.
		* Or we read image size from image header.
		*/
		if (img_size == 0)
		{
			img_size = (unsigned long) fdt_totalsize(img_addr);
		}


		iRet = 0;
	}
	else if(IH_MAGIC != uimage_to_cpu(img_hdr->ih_magic))
	{
#if defined (CONFIG_MTK_MTD_NAND)
		if (*((unsigned long*)load_addr) != PART_MAGIC)
#endif
		{
			printf("[%s] Image format error,neither FIT image nor old image.\n",__func__);
			
			iRet = -1;
		}
#if defined (CONFIG_MTK_MTD_NAND)
		else
		{
			img_size = getenv_ulong("filesize", 16, 0);
			iRet = 0;
		}
#endif
	}
	else
    {
        /*
         * If img_size is large than 0, it specifies that user assigns a image size.
         * Or we read image size from image header.
         */
        if (img_size == 0)
        {
            img_size = uimage_to_cpu(img_hdr->ih_size)+sizeof(image_header_t);
			iRet = 0;
        }

    }
		
	img_blks = (img_size + (blk_size - 1))/blk_size;
	
	printf("[%s] img_size = 0x%lx\n", __func__, img_size);
	printf("[%s] img_blks = 0x%lx\n", __func__, img_blks);
	
	*pSize = img_size;
	*pBlks = img_blks;

	if(0 == img_size)
	{
		return -1;
	}
		
	return iRet;
}

static bool verify_rootfs_simple(const void *data, size_t size)
{
	const u8 *ptr;

	ptr = data + size - 1;
	if (*ptr == 0xff) {
		printf("RootFS is corrupted\n");
		return false;
	}

	return true;
}

static bool verify_rootfs_fit(const void *fit, int noffset, const void *data,
			      size_t size)
{
	uint8_t value[FIT_MAX_HASH_LEN];
	int value_len, fit_value_len;
	uint8_t *fit_value;
	char *algo;

	if (fit_image_hash_get_algo(fit, noffset, &algo)) {
		printf("Warning: algo property is missing\n");
		return false;
	}

	if (fit_image_hash_get_value(fit, noffset, &fit_value,
				     &fit_value_len)) {
		printf("Warning: hash property is missing\n");
		return false;
	}

	if (calculate_hash(data, size, algo, value, &value_len)) {
		printf("Warning: Unsupported hash algorithm '%s'\n", algo);
		return false;
	}

	if (value_len != fit_value_len) {
		printf("Error: Bad hash value length\n");
		return false;
	} else if (memcmp(value, fit_value, value_len) != 0) {
		printf("Error: Bad hash value\n");
		return false;
	}

	return true;
}


int dual_image_check(void)
{
	nand_info_t *nand = NULL;
	char buff[128] = {0};
	int ret = -1 , noffset;
	int dev = nand_curr_device;
	size_t rwsize = 0x2000;
	int rootfs_noffset = 0;
	ulong load_addr = CONFIG_SYS_LOAD_ADDR;
	loff_t image1_off = CONFIG_NAND_LINUX_OFFSET, image2_off = CONFIG_NAND_LINUX2_OFFSET;
	image_header_t *img1_hdr = (image_header_t *)load_addr;
    unsigned long img1_size = 0;
    unsigned long img1_blks = 0;
	image_header_t *img2_hdr = (image_header_t *)load_addr;
    unsigned long img2_size = 0;
    unsigned long img2_blks = 0;
	bool image1_ok = false, image2_ok = false;
	struct nand_rootfs_info stNandRootfsInfo;
	
	nand = &nand_info[dev];

	stNandRootfsInfo.addr = 0;
	stNandRootfsInfo.blocksize = CONFIG_MAX_NAND_PAGE_SIZE ; 
	stNandRootfsInfo.size = 0;
	
	printf("\nStarting dual image checking ...\n\n");

	printf("read image from main image ...\n");
	/*从nand中偏移0x300000读取0x2000放到img1_hdr */
	ret = nand_read_skip_bad(nand, image1_off, &rwsize,
								 NULL, nand->size,
								 (u_char *)img1_hdr);
	
	printf("[LCC] %s : image1_off is 0x%llx\n" , __func__ , image1_off);
	printf("[LCC] %s : magic is [0x%08x], size is [0x%llx] , crc is [0x%X]\n",
		  __func__, le32_to_cpu(img1_hdr->ih_magic), le64_to_cpu(img1_hdr->ih_size),(img1_hdr->ih_hcrc));

	
	if( 0 == ret)
	{
		if(0 == get_image_size(load_addr, &img1_size, &img1_blks))
		{
			run_command("run boot_rd_img", 0);
			printf("Verifying main image at 0x%llx...\n", image1_off);
			if(0 != check_image_info(load_addr))
			{
				printf("Dual image checking is bypassed\n");
			}
			else
			{
				if(get_rootfs_size( load_addr , image1_off , img1_size , &stNandRootfsInfo ))
				{
					rootfs_noffset = fdt_path_offset( load_addr , "/rootfs");
					//printf("%s: rootfs_noffset = 0x%x\n", __func__, rootfs_noffset);
					
					if (rootfs_noffset < 0)
						return verify_rootfs_simple( load_addr + stNandRootfsInfo.addr, stNandRootfsInfo.size);

					fdt_for_each_subnode(noffset, load_addr, rootfs_noffset) {
						const char *name = fit_get_name(load_addr, noffset, NULL);
					
						if ( strncmp ( name, FIT_HASH_NODENAME , strlen(FIT_HASH_NODENAME) ))
							continue;
					
						//printf("%s: verifying hash node '%s'\n", __func__, name);
					
						if (verify_rootfs_fit( load_addr , noffset, load_addr + stNandRootfsInfo.addr , stNandRootfsInfo.size )) {

							image1_ok = true;
							//printf("%s: hash node '%s' verification passed\n",  __func__, name);
						}
					}
				}
			}
		}
	}

	if( image1_ok )
	{
		printf("main image Check --> OK \n\n");
	}else{
		printf("main image Check --> ERROR \n\n");
	}
		
	printf("\n\nread image from backup image ...\n");
	ret = nand_read_skip_bad(nand, image2_off, &rwsize,NULL, nand->size,(u_char *)img2_hdr);
	
	printf("[LCC] %s : image1_off is 0x%llx\n" , __func__ , image2_off);
	printf("[LCC] %s : magic is [0x%08x], size is [0x%llx] , crc is [0x%X]\n",
		  __func__, le32_to_cpu(img2_hdr->ih_magic), le64_to_cpu(img2_hdr->ih_size),(img2_hdr->ih_hcrc));

	if( 0 == ret)
	{
		if(0 == get_image_size(load_addr, &img2_size, &img2_blks))
		{
			run_command("run boot_rd_img2", 0);
			printf("Verifying backup image at 0x%llx...\n", image2_off);
			if(0 != check_image_info(load_addr))
			{
				printf("Dual image checking is bypassed\n");
				image2_ok = false;
			}
			else
			{
				printf("backup image Check --> OK \n\n");
				image2_ok = true;
			}
		}
	}


	if (!image1_ok && !image2_ok)
	{
		printf("Fatal: both images are broken.\n");
		return -1;
	}
	else if(image1_ok && !image2_ok)
	{
		printf("backup image is broke, ready to retore from main image.\n");
		sprintf(buff , "setenv boot_rd_rootfs \"nand read ${loadaddr} 0x%llx 0x%llx\" ; run boot_rd_rootfs" , image1_off, CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE);
		run_command(buff, 0);
		ranand_erase_write((u_char *)load_addr, CONFIG_NAND_LINUX2_OFFSET, CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE);
	}
	else if(!image1_ok && image2_ok)
	{
		printf("main image is broke, ready to retore from backup image.\n");
		sprintf(buff , "setenv boot_rd_rootfs \"nand read ${loadaddr} 0x%llx 0x%llx\" ; run boot_rd_rootfs" , image2_off, CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE);
		run_command(buff, 0);
		ranand_erase_write((u_char *)load_addr, CONFIG_NAND_LINUX_OFFSET, CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE);
	}
	else
	{
		printf("main image and backup image is ok.\n");
		if(img1_size != img2_size)
		{
			printf("main image and backup image is not same. copy main to backup\n");
		sprintf(buff , "setenv boot_rd_rootfs \"nand read ${loadaddr} 0x%llx 0x%llx\" ; run boot_rd_rootfs" , image1_off, CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE);
		run_command(buff, 0);
			ranand_erase_write((u_char *)load_addr, CONFIG_NAND_LINUX2_OFFSET, CONFIG_MTK_DUAL_IMAGE_PARTNAME_SIZE);
		}
	}

    return 0;
	
}
#endif

