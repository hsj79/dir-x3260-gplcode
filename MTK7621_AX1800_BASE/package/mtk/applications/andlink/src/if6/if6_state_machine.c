#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>
#include <signal.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <if6_state_machine.h>
#include <if6_session.h>
#include <if6_tx.h>
#include <utils.h>
#include <queue.h>
#include <al_types.h>
#include <data.h>
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309
#endif
LinkQueue if6_event_q;
#define PLATFORM_CHECK_IMAGE ". /lib/functions.sh; include /lib/upgrade; platform_check_image %s >/dev/null"

static bool b_exit = false;
static tcp_udp_status_t g_tcp_udp_status = UDP;
static andlink_context *if6_andlink_ctx = NULL;
static timer_t tcp_hb_timer;
static unsigned int udp_hb_allow_flg = 0;
static unsigned int tcp_hb_allow_flg = 0;
static unsigned int tcp_hb_timer_enable = 0;

unsigned int g_if6_heartbeat_enable = 0;
unsigned int g_timmer_cnt = 0;
unsigned int andlink_if6_unbind = 0;

info_event_t event_to_info = 0;

static int if6_stop_heartbeat_timer();
static int if6_stop_tcp_heartbeat_timer(timer_t *ptimer, unsigned  int stop_rest_flg);

int do_if6_init() {
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    g_if6_heartbeat_enable = 0;
    
    if (if6_andlink_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "if6_andlink_ctx is NULL\n");
        exit(1);
    }
    if (if6_session_init(if6_andlink_ctx) == 0) {
        enQueue(&if6_event_q, EVENT_UDP_CONNECT);
    }
    else {
        DBGPRINT(DEBUG_ERROR, "if6_session_init fail\n");
        return -1;
    }

	if6_andlink_ctx->FlashSize = ANDLINK_FLASHSIZE;
	if6_andlink_ctx->RamSize = ANDLINK_RAMSIZE;
	if6_andlink_ctx->CPUOccupancyRate = 20;
	if6_andlink_ctx->RamOccupancyRate = 20;

    return 0;
}

int do_udp_connect() {

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if6udp_create_session();
    
    enQueue(&if6_event_q, EVENT_UDP_ONLINE);
    return 0;
}

int ZeroConfigErrorAreaCode()
{
    char szErrorAreaCode[8] = {0};

    ucix_get("andlink.andlink.error_area_code", szErrorAreaCode, sizeof(szErrorAreaCode));
    if(0 == strcmp(szErrorAreaCode, "1"))
    {
        return 1;//not send if6 online
    }

    return 0;//default
}

int do_udp_online() {
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if6_rsp_status rsp_status = if6_rsp_invalid;

    if (if6_andlink_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "if6_andlink_ctx is NULL\n");
        exit(1);
    }

    if(1 == ZeroConfigErrorAreaCode()) { //判断PPPoE零配置APP下发的省份是否正确
        SetZeroConfigStatus(GETTING_ADDRESS_FAILED);
        DBGPRINT(DEBUG_ERROR, "PPPoE Zero APP set area code error, if6 not do online, return !!!!\n");
        return -1;
    }

    SetZeroConfigStatus(REGISTER_IS_RUNNING);

    rsp_status = if6_dev_online(if6_andlink_ctx, UDP);

    if (rsp_status == if6_rsp_success) {
        DBGPRINT(DEBUG_TRACE, "goto EVENT_UDP_AUTH\n");
        enQueue(&if6_event_q, EVENT_UDP_AUTH);
    } else if(rsp_status == if6_rsp_auth_fail) {
        /*silent 10min*/
        DBGPRINT(DEBUG_TRACE, "if6_rsp_auth_fail goto EVENT_UDP_ONLINE! silent 10 min\n");
        sleep(600);
        enQueue(&if6_event_q, EVENT_UDP_ONLINE);    
    } else if(rsp_status == if6_rsp_re_connect) {
        DBGPRINT(DEBUG_TRACE, "if6_rsp_re_connect goto EVENT_UDP_CONNECT\n");
        enQueue(&if6_event_q, EVENT_UDP_CONNECT);
    } else {
        DBGPRINT(DEBUG_ERROR, "do_udp_online fail!\n");
        return -1;
    }
    
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

int do_udp_auth() {
    if6_rsp_status rsp_status = if6_rsp_invalid;
	char SetStr[256] = {0}; 
	int UciRet = 0;
		  
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (if6_andlink_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "if6_andlink_ctx is NULL\n");
        exit(1);
    }

    rsp_status = if6_dev_auth(if6_andlink_ctx, UDP);

    if (rsp_status == if6_rsp_auth_succ) {
        DBGPRINT(DEBUG_TRACE, "goto EVENT_UDP_HEARTBEAT!\n");		

		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.mode=%s", ANDLINK_MODE_CGW);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "===andlink set SyncCode error\n");

			ucix_revert("andlink");		
			goto finish;
		}
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.status=%s", ANDLINK_STATUS_ONLINE);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "===andlink set SyncCode error\n");

			ucix_revert("andlink");		
			goto finish;
		}
		UciRet = ucix_commit("andlink", false);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink commit error\n");

			ucix_revert("andlink");
			goto finish;
		}		
		SetZeroConfigStatus(INTELLIGENT_PLATFORM_AUTH_SUCC);//[设备身份验证成功]零配置APP才认为是100%

finish:		
        enQueue(&if6_event_q, EVENT_UDP_HEARTBEAT);
    } else if(rsp_status == if6_rsp_auth_fail) {
        /*silent 10min*/
        DBGPRINT(DEBUG_TRACE, "if6_rsp_auth_fail goto EVENT_UDP_ONLINE! silent 10min\n");
        SetZeroConfigStatus(INTELLIGENT_PLATFORM_AUTH_FAILED);
        sleep(600);
        enQueue(&if6_event_q, EVENT_UDP_ONLINE);    
    } else if(rsp_status == if6_rsp_re_online) {   
        /*notice: no response over 3 times, re_online again no silent 10min*/
        DBGPRINT(DEBUG_TRACE, "if6_rsp_re_online goto EVENT_UDP_ONLINE!\n");
        SetZeroConfigStatus(RE_REGISTERING_INTELLIGENT_PLATFORM);
        enQueue(&if6_event_q, EVENT_UDP_ONLINE);
    } else if(rsp_status == if6_rsp_re_connect) {   
        DBGPRINT(DEBUG_TRACE, "if6_rsp_re_connect goto EVENT_UDP_CONNECT!\n");
        SetZeroConfigStatus(INTELLIGENT_PLATFORM_REGISTER_TO_ANOTHER_SERVER);
        enQueue(&if6_event_q, EVENT_UDP_CONNECT);
    } else {
        DBGPRINT(DEBUG_ERROR, "do_udp_auth fail!\n");
        SetZeroConfigStatus(INTELLIGENT_PLATFORM_NORMAL_ERROR);
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");

    return 0;
}
/**************************************heartbeat func**************************************/
static void if6_heart_beat_alarm(int sig_num) {
    if6_rsp_status rsp_status = if6_rsp_timeout;

    DBGPRINT(DEBUG_TRACE, "==>\n");

	if(andlink_if6_unbind)
	{
		//DBGPRINT(DEBUG_TRACE, "andlink_if6_unbind = 1\n");
		return;
	}
    
    if (0 == udp_hb_allow_flg) {
        udp_hb_allow_flg = 1;
        DBGPRINT(DEBUG_TRACE, "Send heartbeat!\n");
        rsp_status = if6_dev_heartbeat(if6_andlink_ctx, g_tcp_udp_status);
        if (rsp_status != if6_rsp_success) {
            if6_stop_heartbeat_timer();
            DBGPRINT(DEBUG_TRACE, "error handle,Stop heartbeat timer!\n");
        }
        /*1: rsp success or reset heartbeat timer*/
        if (rsp_status == if6_rsp_success) {
            DBGPRINT(DEBUG_TRACE, "heartbeat if6_rsp_success!\n");
            
        }else if (rsp_status == if6_rsp_reset_hb_interval) {
                DBGPRINT(DEBUG_TRACE, "heartbeat update timer heartbeat interval!\n");
                enQueue(&if6_event_q, EVENT_UDP_HEARTBEAT);
            }
        else if (rsp_status == if6_rsp_auth_fail) {
            /*silent 10min*/
            DBGPRINT(DEBUG_TRACE, "if6_rsp_auth_fail goto EVENT_UDP_ONLINE! silent 10min\n");
            sleep(600);
            enQueue(&if6_event_q, EVENT_UDP_ONLINE);
        } else if(rsp_status == if6_rsp_re_online)
        {   /*notice: no response over 3 times, re_online again no silent 10min*/
            DBGPRINT(DEBUG_TRACE, "if6_rsp_re_online goto EVENT_UDP_ONLINE!\n");
            enQueue(&if6_event_q, EVENT_UDP_ONLINE);
        } 
        else if(rsp_status == if6_rsp_re_connect)
        {   
            DBGPRINT(DEBUG_TRACE, "if6_rsp_re_connect goto EVENT_UDP_CONNECT!\n");
            enQueue(&if6_event_q, EVENT_UDP_CONNECT);
        }
        else {
            DBGPRINT(DEBUG_ERROR, "do_udp_auth fail!\n");
        }

        udp_hb_allow_flg = 0;//disable 
    } else {
        DBGPRINT(DEBUG_TRACE, "Canot send heartbeat!\n");
    }

    DBGPRINT(DEBUG_TRACE, "<==\n");
    return ;
}

int if6_do_cycle_heartbeat(int starttime, int interval, tcp_udp_status_t udp_tcp_staus) {
    struct itimerval t;

    DBGPRINT(DEBUG_TRACE, "==>, starttime = %d, interval = %d\n", starttime, interval);

    t.it_interval.tv_sec = interval/1000;// ms ->s
    t.it_interval.tv_usec = (interval%1000)*1000;//us

    t.it_value.tv_sec = 1;
    t.it_value.tv_usec = 0;

    if(setitimer(ITIMER_REAL, &t, NULL) < 0) {
        DBGPRINT(DEBUG_ERROR, "settimmer error");
        return -1;
    }
    if (TCP == udp_tcp_staus) {
        g_tcp_udp_status = TCP;
    }else if(UDP == udp_tcp_staus){
        g_tcp_udp_status = UDP;
    } else {
        DBGPRINT(DEBUG_ERROR, "invalide tcp_udp_type!\n");
    }
    signal(SIGALRM, if6_heart_beat_alarm);

    g_if6_heartbeat_enable = 1;
    return 0;
}
static int if6_stop_heartbeat_timer() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    struct itimerval _timer;
    memset(&_timer, 0, sizeof(_timer));
    if(setitimer(ITIMER_REAL, &_timer, NULL)) {
        DBGPRINT(DEBUG_ERROR, "stop timer error \n");
    }
    
    signal(SIGALRM, NULL);
    g_if6_heartbeat_enable = 0;
    udp_hb_allow_flg = 0;
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}
/**************************************TCP heartbeat func**************************************/
static void if6_tcp_heart_beat_alarm(int sig_num) {
    if6_rsp_status rsp_status = if6_rsp_timeout;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if (0 == tcp_hb_allow_flg) {
        tcp_hb_allow_flg = 1;//enable
        DBGPRINT(DEBUG_TRACE, "Send heartbeat!\n");
        rsp_status = if6_dev_heartbeat(if6_andlink_ctx, TCP);
        /*0: stop timer*/
        if (tcp_hb_timer_enable && if6_stop_tcp_heartbeat_timer(&tcp_hb_timer, 0) < 0){
            DBGPRINT(DEBUG_ERROR, "Stop timer fail!\n");
            return ;
        }
        /*1: rsp success or reset heartbeat timer*/
        if (rsp_status == if6_rsp_success) {
            DBGPRINT(DEBUG_TRACE, "heartbeat if6_rsp_success!\n");
        }else if (rsp_status == if6_rsp_fail || if6_rsp_re_online == rsp_status) {
            DBGPRINT(DEBUG_WARN, "do tcp disconnect!\n");
            if6tcp_destroy_session();//close tcp connect
        } else {
            DBGPRINT(DEBUG_ERROR, "other rsp_status = %d!\n", rsp_status);
        }

        tcp_hb_allow_flg = 0;//disable 
    } else {
        DBGPRINT(DEBUG_TRACE, "Canot send heartbeat!\n");
    }

    DBGPRINT(DEBUG_TRACE, "<==\n");
    return ;
}

int if6_do_tcp_cycle_heartbeat(timer_t *ptimer) {
    struct sigevent evp;
    struct itimerspec timevalue;
    struct sigaction act; 
    int ret;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    /*sigaction set*/
    memset(&act, 0, sizeof(act)); 
    act.sa_handler = if6_tcp_heart_beat_alarm;
    act.sa_flags = 0;
    sigemptyset(&act.sa_mask);

    if (sigaction(SIGUSR1, &act, NULL) == -1)  
    {  
        perror("fail to sigaction");  
        return -1;  
    }  

    /*sig event set*/
    memset(&evp, 0, sizeof(struct sigevent));

    evp.sigev_value.sival_ptr = ptimer;
    evp.sigev_notify = SIGEV_SIGNAL;/*send signal to process*/
    evp.sigev_signo = SIGUSR1;/*set signal*/

    ret = timer_create(CLOCK_REALTIME, &evp, ptimer);
    if (ret)    {
        perror("fail to timer_create"); 
        return -1;
    }

    timevalue.it_interval.tv_sec = 0;
    timevalue.it_interval.tv_nsec = 0;//ms
    timevalue.it_value.tv_sec = 100;//100s
    timevalue.it_value.tv_nsec = 0;

    ret = timer_settime(*ptimer, 0, &timevalue, NULL); 
    if(ret)    {
        perror("fail to timer_settime\n"); 
        return -1;
    }
    
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}
/*0 stop, 1: reset*/
static int if6_stop_tcp_heartbeat_timer(timer_t *ptimer, unsigned  int stop_rest_flg) {
    struct itimerspec timevalue;
    int ret;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if (NULL == ptimer) {
        DBGPRINT(DEBUG_ERROR,"invalid inpurt parameter!\n");
        return -1;
    }

    timevalue.it_interval.tv_sec = 0;
    timevalue.it_interval.tv_nsec = 0;
    if (0 == stop_rest_flg) {
        timevalue.it_value.tv_sec = 0;
    } else {
        timevalue.it_value.tv_sec = 100;//100s
    }
    timevalue.it_value.tv_nsec = 0;

    ret = timer_settime(*ptimer, 0, &timevalue, NULL); 

    if(ret)    {
        perror("fail to timer_settime\n"); 
        return -1;
    }

    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}
/*0 stop*/
int if6_tcp_close_heartbeat_timer(unsigned int stop_rest_flg) {
    struct itimerspec curr_value;
    int ret;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    ret = timer_gettime(tcp_hb_timer, &curr_value);
    if (ret < 0) {
        perror("fail to timer_gettime\n"); 
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "get timer time success!\n");

    if (tcp_hb_timer != NULL){
        if6_stop_tcp_heartbeat_timer(&tcp_hb_timer, stop_rest_flg);
    }
    tcp_hb_allow_flg = 0;
    
    DBGPRINT(DEBUG_TRACE, "<==\n");
    
    return 0;
}
/*0: stop, 1: reset*/
int if6_reset_tcp_hb_timer(unsigned int stop_reset_flg) {

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if (tcp_hb_timer_enable == 0) {
        if6_do_tcp_cycle_heartbeat(&tcp_hb_timer);
        tcp_hb_timer_enable = 1;
    }else {
        if6_tcp_close_heartbeat_timer(stop_reset_flg);//reset or stop timer
    }
    
    DBGPRINT(DEBUG_TRACE, "<== \n");
    
    return 0;
}
/**************************************end heartbeat func**************************************/

int do_udp_heartbeat() {
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    if6_stop_heartbeat_timer();//stop timer
    if (0 == if6_andlink_ctx->heart_beat_interval) {
         if6_andlink_ctx->heart_beat_interval = 60000;//60000ms 
    }
    if6_do_cycle_heartbeat(1, if6_andlink_ctx->heart_beat_interval, UDP);//enable timer

    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}


int do_requestplug_in() {
    if6_rsp_status rsp_status = if6_rsp_invalid;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (if6_andlink_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "if6_andlink_ctx is NULL\n");
        exit(1);
    }

    rsp_status = if6_dev_requestplug_in(if6_andlink_ctx, UDP);
    if (rsp_status != if6_rsp_devrnd_succ){
        //规避北京if6平台（华为NetOpen平台），在if6_dev_requestplug_in()偶现失败时，将心跳定时器清除了导致离线。
        char szAndlinkAreaCode[16] = {0};
        ucix_get("andlink.andlink.area_code", szAndlinkAreaCode, sizeof(szAndlinkAreaCode));
        if(0 != strcmp(szAndlinkAreaCode, "BEJ")) {
            DBGPRINT(DEBUG_TRACE, "Stop udp timer!\n");
            if6_stop_heartbeat_timer();
        } else {
            DBGPRINT(DEBUG_ERROR, "if6_dev_requestplug_in fail, rsp_status = [%d], [%s] do not Stop udp timer!\n", rsp_status, szAndlinkAreaCode);
        }
    }
    if (rsp_status == if6_rsp_devrnd_succ) {
        DBGPRINT(DEBUG_TRACE, "goto EVENT_TCP_CONNECT!\n");
        enQueue(&if6_event_q, EVENT_TCP_CONNECT);
    } else if(rsp_status == if6_rsp_fail) {
        DBGPRINT(DEBUG_TRACE, "if6_rsp_auth_fail goto EVENT_UDP_ONLINE!\n");
        enQueue(&if6_event_q, EVENT_UDP_ONLINE);    
    } else if(rsp_status == if6_rsp_re_online)
    {   /*notice: no response over 3 times, re_online again no silent 10min*/
        DBGPRINT(DEBUG_TRACE, "if6_rsp_re_online goto EVENT_UDP_ONLINE!\n");
        enQueue(&if6_event_q, EVENT_UDP_ONLINE);
    } else {
        DBGPRINT(DEBUG_ERROR, "do_requestplug_in() fail!\n");
        return -1;
    }
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

int do_tcp_connect() {
    int retry = 3;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    while((retry --) > 0 && if6tcp_create_session() < 0) {
        sleep(3);//sleep 3 seconds
    }

    if(retry <= 0) {
        DBGPRINT(DEBUG_WARN, "!!!Create TCP connection fail, return\n");
        return -1;
    }

    enQueue(&if6_event_q, EVENT_TCP_ONLINE);
    return 0;
}

int do_tcp_disconnect() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    if (NULL ==  if6_andlink_ctx) {
        DBGPRINT(DEBUG_ERROR, "if6_andlink_ctx is NULL\n");
        return -1;
    }
    /*enable tcp hb timer , stop tcp hb timer*/
    if (tcp_hb_timer_enable && if6_tcp_close_heartbeat_timer(0) < 0){
        DBGPRINT(DEBUG_ERROR, "fail to stop timer!\n");
        return -1;
    }
    if6_dev_disconect_tcp(if6_andlink_ctx, TCP);
    DBGPRINT(DEBUG_TRACE, "<==\n");
    return 0;
}

int do_tcp_online() {
    if6_rsp_status rsp_status = if6_rsp_invalid;

    DBGPRINT(DEBUG_TRACE, "==>\n");
   
    if (if6_andlink_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "if6_andlink_ctx is NULL\n");
        return -1;
    }
    rsp_status = if6_dev_online(if6_andlink_ctx, TCP);

    if (rsp_status == if6_rsp_success) {
        DBGPRINT(DEBUG_TRACE, "goto EVENT_TCP_AUTH!\n");
        enQueue(&if6_event_q, EVENT_TCP_AUTH);
    } else if(rsp_status == if6_rsp_auth_fail) {
        /*silent 10min*/
        DBGPRINT(DEBUG_TRACE, "if6_rsp_auth_fail goto EVENT_TCP_ONLINE! silent 10min\n");
        sleep(600);
        enQueue(&if6_event_q, EVENT_TCP_ONLINE);    
    } else if(rsp_status == if6_rsp_re_connect)
    {   
        DBGPRINT(DEBUG_TRACE, "if6_rsp_re_connect goto EVENT_TCP_CONNECT!\n");
        enQueue(&if6_event_q, EVENT_TCP_CONNECT);
    }
    else {
        DBGPRINT(DEBUG_ERROR, "do_udp_online fail!\n");
        return -1;
    }
    
    DBGPRINT(DEBUG_TRACE, "<==\n");
    
    return 0;
}

int do_tcp_auth() {
    if6_rsp_status rsp_status = if6_rsp_invalid;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if (if6_andlink_ctx == NULL) {
        DBGPRINT(DEBUG_ERROR, "if6_andlink_ctx is NULL\n");
        exit(1);
    }
    rsp_status = if6_dev_auth(if6_andlink_ctx, TCP);

    if (rsp_status == if6_rsp_auth_succ) {
        DBGPRINT(DEBUG_TRACE, "auth rsp success: goto RECV TCP control message!\n");
        if (tcp_hb_timer_enable == 0) {
            if6_do_tcp_cycle_heartbeat(&tcp_hb_timer);
            tcp_hb_timer_enable = 1;
            DBGPRINT(DEBUG_TRACE, "Start TCP heartbeats timer!\n");
        }
        if(event_to_info > 0 )
            enQueue(&if6_event_q, EVENT_TCP_INFO);
    } else if(rsp_status == if6_rsp_auth_fail) {
        /*silent 10min*/
        DBGPRINT(DEBUG_TRACE, "if6_rsp_auth_fail goto EVENT_UDP_ONLINE! silent 10min\n");
        sleep(600);
        enQueue(&if6_event_q, EVENT_TCP_ONLINE);    
    } else if(rsp_status == if6_rsp_re_online)
    {    /*notice: no response over 3 times, re_online again no silent 10min*/
        DBGPRINT(DEBUG_TRACE, "if6_rsp_re_online goto EVENT_TCP_ONLINE!\n");
        enQueue(&if6_event_q, EVENT_TCP_ONLINE);
    } 
    else if(rsp_status == if6_rsp_re_connect)
    {    
        DBGPRINT(DEBUG_TRACE, "if6_rsp_re_connect goto EVENT_TCP_CONNECT!\n");
        enQueue(&if6_event_q, EVENT_TCP_CONNECT);
    }
    else {
        DBGPRINT(DEBUG_ERROR, "do_udp_auth fail!\n");
        return -1;
    }
    
    DBGPRINT(DEBUG_TRACE, "<==\n");

    return 0;
}

int do_tcp_Info() {
    if6_rsp_status rsp_status = if6_rsp_fail;
    unsigned int len = 0;
    
    DBGPRINT(DEBUG_TRACE, "==>event_to_info = %d\n", event_to_info);
    
    if6_dev_send_inform *if6_inform_data = NULL;
    if(event_to_info <= 0 ) {
        DBGPRINT(DEBUG_ERROR,"error: EVENT_TO_INFO: %d\n", event_to_info);
        return 0;
    }
    /*event type*/
    char *event_type = "FILE";
    if6_inform_data = (if6_dev_send_inform *)malloc(sizeof(if6_dev_send_inform));
    if (NULL == if6_inform_data) {
        perror("malloc fail");
        return 0;
    }
    memset(if6_inform_data, 0, sizeof(if6_dev_send_inform));

    /*eventtype*/
    len = strlen(event_type);
    if6_inform_data->eventtype = malloc(len + 1);
    if(NULL == if6_inform_data->eventtype){
        perror("malloc fail!\n");
        return 0;
    }
    memset(if6_inform_data->eventtype, 0, len + 1);
    /*eventtype copy*/
    memcpy(if6_inform_data->eventtype, event_type, len);
    DBGPRINT(DEBUG_TRACE,"eventtype: %s", if6_inform_data->eventtype);

    /*restcont*/ 
    len = 128;
    if6_inform_data->restcont = malloc(len + 1);
    if (NULL == if6_inform_data->restcont){
        perror("malloc fail");
        return 0;
    }
    memset(if6_inform_data->restcont, 0, len + 1);
    
    if (FILE_EVENT_2000 == event_to_info){
        char *restcont = "File Transfer Complete";
        /*respcode*/
        if6_inform_data->respcode = FILE_EVENT_2000;
        
        /*restcont copy*/
        memcpy(if6_inform_data->restcont, restcont, len);
        DBGPRINT(DEBUG_TRACE,"restcont: %s", if6_inform_data->restcont);

        rsp_status = if6_dev_inform(if6_andlink_ctx, if6_inform_data, TCP);
        DBGPRINT(DEBUG_TRACE,"rsp_status: %d\n", rsp_status);
        if6tcp_destroy_session();//close tcp
        enQueue(&if6_event_q, EVENT_UPGRADE_WRITE);
    }
    else if (FILE_EVENT_2001 == event_to_info){
        char *restcont = "File Upgrade Success";
        /*respcode*/
        if6_inform_data->respcode = FILE_EVENT_2001;
        /*restcont copy*/
        memcpy(if6_inform_data->restcont, restcont, len);
        DBGPRINT(DEBUG_TRACE,"restcont: %s", if6_inform_data->restcont);

        rsp_status = if6_dev_inform(if6_andlink_ctx, if6_inform_data, TCP);
        DBGPRINT(DEBUG_TRACE,"rsp_status: %d\n", rsp_status);
        if6tcp_destroy_session();
        enQueue(&if6_event_q, EVENT_UPGRADE_REBOOT);
    }
	else if ((FILE_EVENT_9999 == event_to_info))
	{
        char *restcont = "Unknow Error";
        /*respcode*/
        if6_inform_data->respcode = FILE_EVENT_9999;
        /*restcont copy*/
        memcpy(if6_inform_data->restcont, restcont, len);
        DBGPRINT(DEBUG_TRACE,"restcont: %s", if6_inform_data->restcont);

        rsp_status = if6_dev_inform(if6_andlink_ctx, if6_inform_data, TCP);
        DBGPRINT(DEBUG_TRACE,"rsp_status: %d\n", rsp_status);
        if6tcp_destroy_session();
	}
    else if(FILE_EVENT_2003 == event_to_info)
    {
        char *restcont = "File Transfer interrupt";
        /*respcode*/
        if6_inform_data->respcode = FILE_EVENT_2003;
        /*restcont copy*/
        memcpy(if6_inform_data->restcont, restcont, len);
        DBGPRINT(DEBUG_TRACE,"restcont: %s", if6_inform_data->restcont);

        rsp_status = if6_dev_inform(if6_andlink_ctx, if6_inform_data, TCP);
        DBGPRINT(DEBUG_TRACE,"rsp_status: %d\n", rsp_status);
        if6tcp_destroy_session();
    }

    if (NULL != if6_inform_data->restcont){
        free(if6_inform_data->restcont);
        if6_inform_data->restcont = NULL;
    }
    
    if (NULL != if6_inform_data->eventtype){
        free(if6_inform_data->eventtype);
        if6_inform_data->eventtype = NULL;
    }

    if (NULL != if6_inform_data){
        free(if6_inform_data);
        if6_inform_data = NULL;
    }
    event_to_info = 0;
    
    return 0;
}


int do_upgrade_download() {
    char cmd[1024] = { 0 };
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

		sprintf(cmd, "/usr/sbin/andlink_fw_download.sh '%s' '%s'", if6_andlink_ctx->fileMode, if6_andlink_ctx->fileUrl);
    	DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
    	system(cmd);
    	DBGPRINT(DEBUG_TRACE, "<==\n");
#if 0	//这里不应check_upload_file()因为会移除文件尾，在do_upgrade_write()中会有检查，如果调用check_upload_file()两次会导致升级失败
		if(check_upload_file() == -1)
		{
			event_to_info = FILE_EVENT_2003;
	    	enQueue(&if6_event_q, EVENT_TCP_CONNECT);
		}
		else
#endif
		{
   			event_to_info = FILE_EVENT_2000;
    		enQueue(&if6_event_q, EVENT_TCP_CONNECT);
		}
    
    return 0;
}

int do_upgrade_write() {
    char cmd[1024] = { 0 };
    
    DBGPRINT(DEBUG_TRACE, "==>\n");
	if(check_upload_file() == -1)
	{
	    event_to_info = FILE_EVENT_2003;
	    enQueue(&if6_event_q, EVENT_TCP_CONNECT);

	}
	else
	{
	    sprintf(cmd, "/usr/sbin/andlink_fw_upgrade.sh '%s' '%d'", if6_andlink_ctx->fileType, if6_andlink_ctx->downMode);
	    DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
	    system(cmd);

	    event_to_info = FILE_EVENT_2001;
	    enQueue(&if6_event_q, EVENT_TCP_CONNECT);
	}
    return 0;
}

int do_upgrade_reboot() {
    char cmd[1024] = { 0 };
    
    DBGPRINT(DEBUG_TRACE, "==[T&W]use systemupgrade, no need to reboot>\n");
/*
    sprintf(cmd, "/usr/sbin/andlink_fw_reboot.sh %d", if6_andlink_ctx->downMode);
    DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
    system(cmd);
 */   
    return 0;
}

int fix_if6_heartbeat_timmer()
{
	unsigned int interval = 0;
	struct itimerval get_t;
	struct itimerval t;

	if(NULL == if6_andlink_ctx || 0 == if6_andlink_ctx->heart_beat_interval)
	{
		DBGPRINT(DEBUG_ERROR, "ctq debug, if6 is not enable heartbeat timmer, fix timmer return !!!\n");
		return -1;
	}
 
	if(getitimer(ITIMER_REAL, &get_t) < 0) {
		DBGPRINT(DEBUG_ERROR, "gettimmer error\n");
		return -1;
	}
	DBGPRINT(DEBUG_INFO, "it_interval.tv_sec=%ld , it_interval.tv_usec=%ld , it_value.tv_sec = %ld,it_value.tv_usec = %ld \n",
		get_t.it_interval.tv_sec, get_t.it_interval.tv_usec, get_t.it_value.tv_sec, get_t.it_value.tv_usec);

	if(get_t.it_interval.tv_sec > 0) {
		DBGPRINT(DEBUG_INFO, "orig timmer exists, no need to set if6 timmer !!!!\n");
		return 1;
	}
	
	interval = if6_andlink_ctx->heart_beat_interval;
	DBGPRINT(DEBUG_TRACE, "==>ctq debug, fix if6 heartbeat timmer, interval = %d\n", interval);
	
	t.it_interval.tv_sec = interval/1000;// ms ->s
	t.it_interval.tv_usec = (interval%1000)*1000;//us

	t.it_value.tv_sec = 1;
	t.it_value.tv_usec = 0;

	if(setitimer(ITIMER_REAL, &t, NULL) < 0) {
		DBGPRINT(DEBUG_ERROR, "settimmer error\n");
		return -1;
	}
	signal(SIGALRM, if6_heart_beat_alarm);

	return 0;
}

void *if6_thread_func() {
    IF6_EVENT e;
	FILE *fp=NULL;
	
	fp = fopen("/tmp/andlink_if6_unbind", "r");
	if(fp != NULL)
	{
		//DBGPRINT(DEBUG_WARN, "### %s ### /tmp/andlink_if6_unbind \n", __func__);
		andlink_if6_unbind = 1;
	}

    while(!b_exit) {
        e = deQueue(&if6_event_q);

        g_timmer_cnt += 1;
        if(1 == g_if6_heartbeat_enable && 5*10 == g_timmer_cnt) //10s
        {
            fix_if6_heartbeat_timmer();
            g_timmer_cnt = 0;
        }

        if(e == -1) {
            usleep(200*1000);//sleep 200ms
            continue;
        }

		if(andlink_if6_unbind && (e != EVENT_TCP_DISCONNECT))
		{
			//DBGPRINT(DEBUG_WARN, "### %s ### andlink_if6_unbind=1 e=%d \n", __func__, e);
			sleep(10);
			continue;
		}

        switch(e) {
            case EVENT_IF6_INIT:
                do_if6_init();
                break;

            case EVENT_UDP_CONNECT:
                do_udp_connect();
                break;
            case EVENT_UDP_ONLINE:
                do_udp_online();
                break;
            case EVENT_UDP_AUTH:
                do_udp_auth();
                break;

            case EVENT_UDP_HEARTBEAT:
                do_udp_heartbeat();
                break;

            case EVENT_UDP_PLUG_IN:
                do_requestplug_in();
                break;

            case EVENT_TCP_CONNECT:
                do_tcp_connect();
                break;

            case EVENT_TCP_DISCONNECT:
                do_tcp_disconnect();
                break;

            case EVENT_TCP_ONLINE:
                do_tcp_online();
                break;

            case EVENT_TCP_AUTH:
                do_tcp_auth();
                break;

            case EVENT_TCP_INFO:
                do_tcp_Info();
                break;

            case EVENT_UPGRADE_DOWNLOAD:
                do_upgrade_download();
                break;

            case EVENT_UPGRADE_WRITE:
                do_upgrade_write();
               break;

            case EVENT_UPGRADE_REBOOT:
                do_upgrade_reboot();
                break;
                    
            default:
                DBGPRINT(DEBUG_WARN, "event error, event: %d\n", e);
                break;
        }
        
    }

    return NULL;
}

int if6_state_machine_init(andlink_context *al_ctx){
    pthread_t ntid_if6sm;
    int err;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    if(al_ctx->if6_serverip == NULL || al_ctx->if6_udp_serverport == -1 || al_ctx ->if6_tcp_serverport == -1) {
        DBGPRINT(DEBUG_WARN, "no IF6 server info exist\n");
        return -1;
    }
    
    initQueue(&if6_event_q);
    if6_andlink_ctx = al_ctx;
    err = pthread_create(&ntid_if6sm, NULL, if6_thread_func, NULL);
    if(err != 0) {
        DBGPRINT(DEBUG_WARN, "create thread failed\n");
        return -1;
    }

    enQueue(&if6_event_q, EVENT_IF6_INIT);
    
    return 0;
}

