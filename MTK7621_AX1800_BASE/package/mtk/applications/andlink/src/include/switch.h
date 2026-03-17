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
    switch.h

    Abstract:
    andlink switch api doucment


    Revision History:
    Who         When          What
    --------    ----------    ----------------------------------------------
    Guangbin.Zhong     2019/4/1     switch api for andlink use
*/

#ifndef __SWITCH__
#define __SWITCH__
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


#define ETH_DEVNAME "eth0"
#define ETH_PORT_NUM 7
#define MAC_LEN 6
#define MAX_ETH_NUM 32

#define PRINTMAC_ETH_DBG(addr) "%02x:%02x:%02x:%02x:%02x:%02x\n",addr[0],addr[1],addr[2],addr[3],addr[4],addr[5]


/*switch prot list struct*/
struct port_mac_entry {
    unsigned int hash;
    unsigned char port;    
    unsigned int fid;
    unsigned int vid;
    unsigned int age;
    unsigned char mac[MAC_LEN];
};

/*get per port mac list entry*/
struct port_mac_list {
    unsigned int mac_cnt;
    unsigned int is_uplink;
    unsigned int link_status;
    unsigned int up_time;
    unsigned int tx_rate;
    unsigned int rx_rate;
    unsigned int tx_bytes;
    unsigned int rx_bytes;
    unsigned int rx_rate_rt;
    unsigned int tx_rate_rt;
    unsigned long long tx_pkts;
    unsigned long long rx_pkts;
    struct port_mac_entry mac_entry[MAX_ETH_NUM * 2];
};

int switch_dump_mt7621(struct port_mac_list *sum_port_maclist);
int get_eth_sta_mt7621(struct port_mac_list *sum_port_maclist,
                        unsigned long long tx_bytes,
                        unsigned long long rx_bytes);

#endif
