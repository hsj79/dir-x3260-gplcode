/*
 ***************************************************************************
 * Ralink Tech Inc.
 * 4F, No. 2 Technology 5th Rd.
 * Science-based Industrial Park
 * Hsin-chu, Taiwan, R.O.C.
 *
 * (c) Copyright 2002-2019, Ralink Technology, Inc.
 *
 * All rights reserved. Ralink's source code is an unpublished work and the
 * use of a copyright notice does not imply otherwise. This source code
 * contains confidential trade secret material of Ralink Tech. Any attemp
 * or participation in deciphering, decoding, reverse engineering or in any
 * way altering the source code is stricitly prohibited, unless the prior
 * written consent of Ralink Technology, Inc. is obtained.
 ***************************************************************************

    Module Name:
    switch.c

    Abstract:
    andlink switch api doucment


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/4/1     switch api for andlink use
*/


#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/if.h>
#include <stdbool.h>

#include <switch.h>
#include <ra_ioctl.h>
#include <utils.h>
#include "switch_extend.h"

/*************************************************
*
*Function name : reg_read_mt7621()
*Description   : regster write
*Parameter    :
*        @offset   offset
*        @value    write value
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/
int reg_read_mt7621(int esw_fd, int offset, int *value)
{
    struct ifreq ifr;

    ra_mii_ioctl_data mii;
    strncpy(ifr.ifr_name, ETH_DEVNAME, 5);
    ifr.ifr_data =(char *) &mii;

    mii.phy_id = 0x1f;
    mii.reg_num = offset;

    if (-1 == ioctl(esw_fd, RAETH_MII_READ, &ifr))
    {
        DBGPRINT(DEBUG_ERROR , "ERROR, get swtich status ");
        return -1;
    }
    *value = mii.val_out;
    return 0;
}


/*************************************************
*
*Function name : reg_write_mt7621()
*Description   : write switch register
*Parameter    :
*        @esw_fd   switch fd
*        @offset   offset
*        @value    read value
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int reg_write_mt7621(int esw_fd,int offset, int value)
{
	struct ifreq ifr;
	ra_mii_ioctl_data mii;

	strncpy(ifr.ifr_name, ETH_DEVNAME, 5);
	ifr.ifr_data = &mii;

	mii.phy_id = 0x1f;
	mii.reg_num = offset;
	mii.val_in = value;

	if (-1 == ioctl(esw_fd, RAETH_MII_WRITE, &ifr)) {
		perror("ioctl");
		close(esw_fd);
		exit(0);
	}
	return 0;
}


/*************************************************
*
*Function name : eth_link_reg_Rate_mt7621()
*Description   : get port link type & link rate
*Parameter    :
*       @link_status :  1: linked, other : unlinked
*       @rate :  get the rate of Ethernet
*       @port_num :  get index port num
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int port_rate_mt7621 (unsigned int *link_status,unsigned int *rate, unsigned int port_num) {
    int off, val=0;
    int esw_fd;
    int idx;
    int PORTNUM = 3;
    unsigned short tmp_rate = 0;
    char *switch_reg[]={"3208", "3308", "3408"};/*port:0,1,2,3,4,5,6,7*/

    esw_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (esw_fd < 0)
    {
        perror("socket");
        return -1;
    }
    *rate = 0;
    for (idx = 0; idx < PORTNUM; idx++) {
        DBGPRINT(DEBUG_INFO,"reg: %s\n", switch_reg[idx]);
        if (idx == port_num){
            off = strtoul(switch_reg[idx], NULL, 16);
            DBGPRINT(DEBUG_INFO,"reg off: %x\n", off);
            if (0 == reg_read_mt7621(esw_fd, off, &val)) {
                DBGPRINT(DEBUG_INFO,"Port %d, reg value = %x \n", idx, val);
                if (val & 0x01) {
                    DBGPRINT(DEBUG_INFO,"Port %d, LINK UP!\n\n", idx);
                    *link_status = 1;
                    switch ((val & 0x0c)>>2) {
                        case 0:
                            tmp_rate = 10;/*mbps*/
                            break;
                        case 1:
                            tmp_rate = 100;/*mbps*/
                            break;
                        case 2:
                            tmp_rate = 1000;/*mbps*/
                            break;
                        default:
                            tmp_rate = 1000;
                    }
                    DBGPRINT(DEBUG_TRACE,"wire linked, Rate: %d\n", tmp_rate);
                    *rate = tmp_rate;
                } else {
                    DBGPRINT(DEBUG_INFO,"Port %d, LINK DOWN\n", idx);
                    *link_status = 0;
                }
            }
            break;
        }
        
    }
    close(esw_fd);
    if (*rate <= 0) {
        *rate = 0;
        DBGPRINT(DEBUG_TRACE,"NO wire linked\n");
        return -1;
    } else {
        return 0;
    }
}

/*************************************************
*
*Function name : switch_tx_pkt_mt7621()
*Description   : get every port tx/rx pkts numbers.
*Parameter    :
*        @sum_port_maclist : sum_port_maclist[ETH_PORT_NUM] array
*Return        :
*        0  Success, other Fail
*other         :
*        openwrt: 3.4  record in /proc/mt7621/esw_cnt file
*************************************************/
int switch_tx_rx_pkt_mt7621(struct port_mac_list *sum_port_maclist){
    FILE *fd = NULL;
    char *pread_buf = NULL;
    int BUFFER_SIZE = 512;
    int len = 0;
    int idx = 0;
    char *esw_cnt_proc = "/proc/mt7621/esw_cnt";
    char *target_line = "=====================    Port0    Port1    Port2    Port3    Port4    Port5    Port6";
    char *untx_keywd = "Tx Unicast Packet";
    char *mutx_keywd = "Tx Multicast Packet";
    char *brtx_keywd = "Tx Broadcast Packet";
    char *unrx_keywd = "Rx Unicast Packet";
    char *murx_keywd = "Rx Multicast Packet";
    char *brrx_keywd = "Rx Broadcast Packet";
    unsigned long long port_value[ETH_PORT_NUM] = {0};
    
    
    if (!sum_port_maclist){
        DBGPRINT(DEBUG_ERROR, "input invalide parameter!\n");
        return -1;
    }

    fd = fopen(esw_cnt_proc, "r");
    if (!fd) {
        DBGPRINT(DEBUG_ERROR, "Can't open file!\n");
        return -1;
    }

    pread_buf = (char *)os_malloc(pread_buf, BUFFER_SIZE);
    len = strlen(target_line);
    while (!feof(fd)){
        memset(pread_buf, 0, BUFFER_SIZE);
        /*get line*/
        fgets(pread_buf, BUFFER_SIZE, fd);
        /*compare:target line*/
        if (0== memcmp(pread_buf, target_line, len)) {
            DBGPRINT(DEBUG_INFO, "%s\n", pread_buf);
            while (!feof(fd)){
                memset(pread_buf, 0, BUFFER_SIZE);
                /*get line*/
                fgets(pread_buf, BUFFER_SIZE, fd);
                DBGPRINT(DEBUG_INFO, "%s\n", pread_buf);
                /*untx_keywd*/
                len = strlen(untx_keywd);
                if (!memcmp(pread_buf, untx_keywd, len)){
                    sscanf(pread_buf + 20,":      %llu       %llu        %llu        %llu        %llu        %llu       %llu",
                        &port_value[0], &port_value[1], &port_value[2], &port_value[3], &port_value[4], &port_value[5],&port_value[6]);
                    for (idx = 0; idx < ETH_PORT_NUM; idx++) {
                        sum_port_maclist[idx].tx_pkts  += port_value[idx];
                    }
                }

                /*mutx_keywd*/
                len = strlen(mutx_keywd);
                if (!memcmp(pread_buf, mutx_keywd, len)){
                    sscanf(pread_buf + 20,":      %llu       %llu        %llu        %llu        %llu        %llu       %llu",
                        &port_value[0], &port_value[1], &port_value[2], &port_value[3], &port_value[4], &port_value[5],&port_value[6]);
                    for (idx = 0; idx < ETH_PORT_NUM; idx++) {
                        sum_port_maclist[idx].tx_pkts += port_value[idx];
                    }
                }

                /*brtx_keywd*/
                len = strlen(brtx_keywd);
                if (!memcmp(pread_buf, brtx_keywd, len)){
                    sscanf(pread_buf + 20,":      %llu       %llu        %llu        %llu        %llu        %llu       %llu",
                        &port_value[0], &port_value[1], &port_value[2], &port_value[3], &port_value[4], &port_value[5],&port_value[6]);
                    for (idx = 0; idx < ETH_PORT_NUM; idx++) {
                        sum_port_maclist[idx].tx_pkts += port_value[idx];
                    }
                }

                /*unrx_keywd*/
                len = strlen(unrx_keywd);
                if (!memcmp(pread_buf, unrx_keywd, len)){
                    sscanf(pread_buf + 20,":      %llu       %llu        %llu        %llu        %llu        %llu       %llu",
                        &port_value[0], &port_value[1], &port_value[2], &port_value[3], &port_value[4], &port_value[5],&port_value[6]);
                    for (idx = 0; idx < ETH_PORT_NUM; idx++) {
                        sum_port_maclist[idx].rx_pkts += port_value[idx];
                    }
                }

                /*murx_keywd*/
                len = strlen(murx_keywd);
                if (!memcmp(pread_buf, murx_keywd, len)){
                    sscanf(pread_buf + 20,":      %llu       %llu        %llu        %llu        %llu        %llu       %llu",
                        &port_value[0], &port_value[1], &port_value[2], &port_value[3], &port_value[4], &port_value[5],&port_value[6]);
                    for (idx = 0; idx < ETH_PORT_NUM; idx++) {
                        sum_port_maclist[idx].rx_pkts += port_value[idx];
                    }
                }

                /*brrx_keywd*/
                len = strlen(brrx_keywd);
                if (!memcmp(pread_buf, brrx_keywd, len)){
                    sscanf(pread_buf + 20,":      %llu       %llu        %llu        %llu        %llu        %llu       %llu",
                        &port_value[0], &port_value[1], &port_value[2], &port_value[3], &port_value[4], &port_value[5],&port_value[6]);
                    for (idx = 0; idx < ETH_PORT_NUM; idx++) {
                        sum_port_maclist[idx].rx_pkts += port_value[idx];
                    }
                }
            }
            break;
        }
    }
    
    os_free(pread_buf);
    fclose(fd);
    return 0;
}



/*************************************************
*
*Function name : switch_dump_mt7621()
*Description   : init switch init
*Parameter    :
*        sum_port_maclist
*
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/

int switch_dump_mt7621(struct port_mac_list *sum_port_maclist)
{
	int i, j, value, mac, mac2, value2;
	int vid[16] = {0};
    int esw_fd = 0;
    unsigned char idx = 0;
    unsigned char cnt = 0;
    unsigned int port_num = 0;
    unsigned int entry_vid = 0;
    unsigned char mac_array[MAC_LEN] = {0};

    esw_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (esw_fd < 0)
    {
        perror("socket");
        return -1;
    }

	for (i = 0; i < 8; i++) {
		reg_read_mt7621(esw_fd, REG_VLAN_ID_BASE + 4 * i, &value);
		vid[2 * i] = value & 0xfff;
		vid[2 * i + 1] = (value & 0xfff000) >> 12;
	}

	reg_write_mt7621(esw_fd, REG_ATC_ADDR, 0x8004);
	printf("hash  port(0:6)   fid   vid  age   mac-address     filter my_mac\n");
	for (i = 0; i < 0x800; i++) {
		while (1)
		{
			reg_read_mt7621(esw_fd, REG_ATC_ADDR, &value);
			//printf("ATC =  0x%x\n", value);

			if ((value & (0x1 << 13)) && (((value >> 15) & 0x1) == 0)) {
				printf("%03x:   ", (value >> 16) & 0xfff);
				reg_read_mt7621(esw_fd, REG_ATRD_ADDR, &value2);
				j = (value2 >> 4) & 0xff; //r_port_map
				printf("%c", (j & 0x01) ? '1' : '-');
				printf("%c", (j & 0x02) ? '1' : '-');
				printf("%c", (j & 0x04) ? '1' : '-');
				printf("%c", (j & 0x08) ? '1' : '-');
				printf("%c", (j & 0x10) ? '1' : '-');
				printf("%c", (j & 0x20) ? '1' : '-');
				printf("%c", (j & 0x40) ? '1' : '-');
				printf("%c", (j & 0x80) ? '1' : '-');
                
                for (idx = 0; idx <= ETH_PORT_NUM; idx++){
                    if (j & (0x01 << idx)){
                        port_num = idx;
                        break;
                    }
                }
				reg_read_mt7621(esw_fd, REG_TSRA2_ADDR, &mac2);

				printf("   %2d", (mac2 >> 12) & 0x7); //FID
				printf("  %4d", (mac2 & 0xfff));/*vid*/
                /*vid*/
                entry_vid = (mac2 & 0xfff); 
                printf(" vid(%d) ", entry_vid);
				printf(" %4d", (value2 >> 24) & 0xff); //r_age_field
				reg_read_mt7621(esw_fd, REG_TSRA1_ADDR, &mac);
				printf("  %08x", mac);/*mac part 1*/
				printf("%04x", ((mac2 >> 16) & 0xffff));/*mac part 2*/
                /*MAC*/
                 for (idx = 0; idx < MAC_LEN; idx++) {
                    if (idx < 4){
                        mac_array[3-idx] =(unsigned char)(mac >> (8 * idx) & 0xff);    
                    }else {
                        mac_array[9-idx] = (unsigned char)(((mac2 >> 16) & 0xffff) >> (8 * (idx-4)) & 0xff);
                    }

                }
				printf("     %c", (((value2 >> 20) & 0x03) == 0x03) ? 'y' : '-');
				printf("     %c\n", (((value2 >> 23) & 0x01) == 0x01) ? 'y' : '-');
				if ((value & 0x4000) && (((value >> 16) & 0xfff) == 0x7FF)) {
					printf("end of table %d\n", i);
                    close(esw_fd);
					return 0;
				}
                /*add port mac info into staruct*/
                //printf("mac:%02x%02x%02x%02x%02x%02x\n",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
                cnt = sum_port_maclist[port_num].mac_cnt;
                if(cnt < MAX_ETH_NUM * 2) {
                    /*mac*/
                    memset(sum_port_maclist[port_num].mac_entry[cnt].mac, 0, MAC_LEN);
                    memcpy(sum_port_maclist[port_num].mac_entry[cnt].mac, mac_array, MAC_LEN);
                    /*vid*/
                    sum_port_maclist[port_num].mac_entry[cnt].vid = entry_vid;
                    sum_port_maclist[port_num].mac_cnt++;
                }
				break;
			}
			else if ((value & 0x4000) && (((value >> 15) & 0x1) == 0) && (((value >> 16) & 0xfff) == 0x7FF)) { //at_table_end
				printf("found the last entry %d (not ready)\n", i);
                close(esw_fd);
                return 0;
			}
			else
				usleep(5);
            
		}
		reg_write_mt7621(esw_fd, REG_ATC_ADDR, 0x8005); //search for next address
		usleep(5);
	}
    
    close(esw_fd);
    return 0;
}

/*************************************************
*
*Function name : get_eth_sta_mt7621()
*Description   : init switch init
*Parameter    :
*        sum_port_maclist
*        tx_bytes
*        rx_bytes
*Return        :
*        0  Success, other Fail
*other         :
*        NA
*************************************************/
int get_eth_sta_mt7621(struct port_mac_list *sum_port_maclist, unsigned long long tx_bytes, unsigned long long rx_bytes) {
    int idx = 0;
    int idx2 = 0;
    int cnt = 0;
    int max_cnt = 0;
    int uplink_port = 0;
    unsigned long long port_tx_pkts = 0;
    unsigned long long port_rx_pkts = 0;

    if (!sum_port_maclist){
        DBGPRINT(DEBUG_ERROR, "input invalide parameter!\n");
        return -1;
    }
    /*get sta tx pkts & rx_pkts*/
    if (0 == switch_tx_rx_pkt_mt7621(sum_port_maclist)) {
        DBGPRINT(DEBUG_TRACE, "get packets success! \n");
    }
    
    if(0 == switch_dump_mt7621(sum_port_maclist)){
        DBGPRINT(DEBUG_TRACE, "switch dump success! \n");
    }
    for(idx =  0; idx < ETH_PORT_NUM; idx++) {
        cnt = sum_port_maclist[idx].mac_cnt;
            if (cnt > 0) {
                DBGPRINT(DEBUG_TRACE,"PORT: %d\n", idx);
                /*update link rate & link status*/
                if (0 == port_rate_mt7621(&sum_port_maclist[idx].link_status, &sum_port_maclist[idx].tx_rate, idx)) {
                    sum_port_maclist[idx].rx_rate = sum_port_maclist[idx].tx_rate;
                    /*max cnt port*/
                    if (max_cnt <= cnt ){
                        max_cnt = cnt;
                        uplink_port = idx;
                    }
                    /*linked port dump mac list*/
                    for (idx2 = 0; idx2 < cnt; idx2++) {
                        DBGPRINT(DEBUG_TRACE, "link status: %d, Rate:%d, vid: %d, port: %d, tx_pks:%llu, rx_pks: %llu\n",
                        sum_port_maclist[idx].link_status, sum_port_maclist[idx].tx_rate,
                        sum_port_maclist[idx].mac_entry[idx2].vid, idx,
                        sum_port_maclist[idx].tx_pkts, sum_port_maclist[idx].rx_pkts);
                        DBGPRINT(DEBUG_TRACE, "MAC addr"PRINTMAC_ETH_DBG(sum_port_maclist[idx].mac_entry[idx2].mac));
                        port_tx_pkts += sum_port_maclist[idx].tx_pkts;
                        port_rx_pkts += sum_port_maclist[idx].rx_pkts;
                    }
                }else {
                    DBGPRINT(DEBUG_WARN, "update rate info fail\n");
                }
        }
    }
    sum_port_maclist[uplink_port].is_uplink = 0;/*uplink*/

    for(idx =  0; idx < ETH_PORT_NUM; idx++) {
        /*linked port & not uplink port*/
        if (1 == sum_port_maclist[idx].link_status && sum_port_maclist[idx].is_uplink == 0) {
            if (port_tx_pkts >0 && port_rx_pkts>0){
                sum_port_maclist[idx].tx_bytes = tx_bytes * sum_port_maclist[idx].tx_pkts /port_tx_pkts;
                sum_port_maclist[idx].rx_bytes = rx_bytes * sum_port_maclist[idx].rx_pkts /port_rx_pkts;
            }else {
                sum_port_maclist[idx].tx_bytes = 0;
                sum_port_maclist[idx].rx_bytes = 0;
            }
        }
    }
    
    return 0;
}


