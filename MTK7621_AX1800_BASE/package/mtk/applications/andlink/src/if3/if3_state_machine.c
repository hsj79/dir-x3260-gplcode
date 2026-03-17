#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <sys/file.h>

#include <if3_state_machine.h>
#include <utils.h>
#include <device_control.h>
#include <queue.h>
#include <data.h>
#include <device_control.h>

#define REGISTER_INTERVAL 5 //60s
#define ONLINE_INTERVAL 5 //60s

static int reg_delay = REGISTER_INTERVAL;
static int reg_delay_auth_fail = REGISTER_INTERVAL;
static int online_delay = ONLINE_INTERVAL;

static andlink_context *if3_andlink_ctx = NULL;
LinkQueue if3_event_q;
static bool b_if3_exit = false;

unsigned int g_if3_heartbeat_enable = 0;
unsigned int g_if3_timmer_cnt = 0;


int do_cycle_heartbeat(int starttime, int interval);
int stop_heartbeat_timer();


int do_if3_init() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    g_if3_heartbeat_enable = 0;
    
    if3_andlink_ctx->session = create_session(if3_andlink_ctx, if3_andlink_ctx->current_gw);

    //initialize gwToken, deviceId, deviceToken, andlinkToken to NULL
    if(if3_andlink_ctx->gwToken) {
        free(if3_andlink_ctx->gwToken);
        if3_andlink_ctx->gwToken = NULL;
    }
    if(if3_andlink_ctx->deviceID) {
        free(if3_andlink_ctx->deviceID);
        if3_andlink_ctx->deviceID = NULL;
    }
    if(if3_andlink_ctx->deviceToken) {
        free(if3_andlink_ctx->deviceToken);
        if3_andlink_ctx->deviceToken = NULL;
    }
    if(if3_andlink_ctx->andlinkToken) {
        free(if3_andlink_ctx->andlinkToken);
        if3_andlink_ctx->andlinkToken = NULL;
    }

	if3_andlink_ctx->FlashSize = ANDLINK_FLASHSIZE;
	if3_andlink_ctx->RamSize = ANDLINK_RAMSIZE;
	if3_andlink_ctx->CPUOccupancyRate = 20;
	if3_andlink_ctx->RamOccupancyRate = 20;

    if(get_gwToken(&(if3_andlink_ctx->gwToken)) == 0 
       && get_deviceId(&(if3_andlink_ctx->deviceID)) == 0
       && get_deviceToken(&(if3_andlink_ctx->deviceToken)) == 0
       && get_andlinkToken(&(if3_andlink_ctx->andlinkToken)) == 0) {
        //enQueue(&if3_event_q, EVENT_IF3_ONLINE);
        enQueue(&if3_event_q, EVENT_IF3_REGISTER);//重庆移动落地测试：if3初始时都要先注册再上线，否则会出现网关回复1000 Authorization failed
    } else {
        enQueue(&if3_event_q, EVENT_IF3_REGISTER);
    }

    return 0;
}

int do_if3_register() {
    int ret = -1;
    device_register_response_value *out = (device_register_response_value *)malloc(sizeof(device_register_response_value));
	char SetStr[256] = {0}; 
	int UciRet = 0;
    DBGPRINT(DEBUG_TRACE, "==>\n");

    memset(out, 0, sizeof(device_register_response_value));

    ret = device_register(if3_andlink_ctx,
        HGW,
        if3_andlink_ctx->deviceMac,
        if3_andlink_ctx->deviceType,
        if3_andlink_ctx->productToken,
        get_timestamp(),
        out);

    if(out != NULL && out->respCode_value == 1000) {
        //为解决杭研招标，收到Authorization failed的网关回复，按时间指数重复注册问题
        if(reg_delay_auth_fail == REGISTER_INTERVAL) {// < 30 min
            DBGPRINT(DEBUG_WARN, "register failed, retry(reg_delay = %d)\n", reg_delay_auth_fail);
            sleep(reg_delay_auth_fail);
            enQueue(&if3_event_q, EVENT_IF3_REGISTER);
            reg_delay_auth_fail *= 6;
        }else if(reg_delay_auth_fail < 16*60){
            DBGPRINT(DEBUG_WARN, "register failed, retry(reg_delay = %d)\n", reg_delay_auth_fail);
            sleep(reg_delay_auth_fail);
            enQueue(&if3_event_q, EVENT_IF3_REGISTER);
            reg_delay_auth_fail *= 2;
        }else {
            DBGPRINT(DEBUG_WARN, "register failed, retry(reg_delay = %d)\n", reg_delay_auth_fail);
            sleep(reg_delay_auth_fail);
            enQueue(&if3_event_q, EVENT_IF3_REGISTER);
            reg_delay_auth_fail = 30*60;
        }
        if(out != NULL) {
            free(out);
            out = NULL;
        }
    } else if(ret == 0) {
        if3_andlink_ctx->gwToken = out->gwToken_value;
        if3_andlink_ctx->deviceID = out->deviceId_value;
        if3_andlink_ctx->deviceToken = out->deviceToken_value;
        if3_andlink_ctx->andlinkToken = out->andlinkToken_value;

		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.gwToken=%s", if3_andlink_ctx->gwToken);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
			goto finish;
		}	
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceId=%s", if3_andlink_ctx->deviceID);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
			goto finish;
		}	
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.deviceToken=%s", if3_andlink_ctx->deviceToken);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
			goto finish;
		}			
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.andlinkToken=%s", if3_andlink_ctx->andlinkToken);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
			goto finish;
		}	
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.mode=%s", ANDLINK_MODE_HGW);
		UciRet = ucix_set(SetStr);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
			goto finish;
		}	
		UciRet = ucix_commit("andlink", false);
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucix_set error\n");				
			goto finish;
		}			
		
        if(out != NULL) {
            free(out);
            out = NULL;
        }

        enQueue(&if3_event_q, EVENT_IF3_ONLINE);
    }else {
            if(reg_delay == REGISTER_INTERVAL) {// < 30 min
            DBGPRINT(DEBUG_WARN, "register failed, retry(reg_delay = %d)\n", reg_delay);
            sleep(reg_delay);
            enQueue(&if3_event_q, EVENT_IF3_REGISTER);
            reg_delay *= 6;
        }else if(reg_delay < 16*60){
			DBGPRINT(DEBUG_WARN, "register failed, retry(reg_delay = %d)\n", reg_delay);
			sleep(reg_delay);
			enQueue(&if3_event_q, EVENT_IF3_REGISTER);
			reg_delay *= 2;
		}else {
            DBGPRINT(DEBUG_WARN, "register failed, retry(reg_delay = %d)\n", reg_delay);
            sleep(reg_delay);
            enQueue(&if3_event_q, EVENT_IF3_REGISTER);
            reg_delay = 30*60;
        }
#if 0    
        if(reg_delay < 30*60) {// < 30 min
            DBGPRINT(DEBUG_WARN, "register failed, retry(reg_delay = %d)\n", reg_delay);
            sleep(reg_delay);
            enQueue(&if3_event_q, EVENT_IF3_REGISTER);
            reg_delay *= 2;
        } else {
            DBGPRINT(DEBUG_WARN, "regiter failed finally after retry\n");
            return -1;
        }
#endif

    }
    
    return 0;
finish:

	ucix_revert("andlink");
	return 0;

}

int do_if3_online() {
    int ret = -1;
	char SetStr[256] = {0}; 
	int UciRet = 0;
	char szWanProto[16] = {0};
	char szPPPOEuser[32] = {0};
	char szNetworkMode[32] = {0};
    
    device_online_response_value *out = NULL;
    device_online_request_xdata_value xdata = { 0 };
    int time_stamp = get_timestamp();
	ucix_get("network.wan.username", szPPPOEuser, sizeof(szPPPOEuser));
	ucix_get("network.wan.proto", szWanProto, sizeof(szWanProto));
	ucix_get("network.globals.network_mode", szNetworkMode, sizeof(szNetworkMode));
	if3_andlink_ctx->PPPOEuser = (char *)malloc(sizeof(szPPPOEuser));
	memset(if3_andlink_ctx->PPPOEuser, 0, sizeof(szPPPOEuser));
	if(strcmp(szWanProto, "pppoe") == 0 && strcmp(szNetworkMode, "router") == 0)
	{
		snprintf(if3_andlink_ctx->PPPOEuser, sizeof(szPPPOEuser), "%s", szPPPOEuser);
	}
	else
	{
		snprintf(if3_andlink_ctx->PPPOEuser, sizeof("\0"), "%s", "\0");
	}
	//repeater模式没有要求，暂定和桥模式一样设为0
	if(strcmp(szNetworkMode, "router") == 0)
	{
		if3_andlink_ctx->workingmode = 1;
	}
	else
	{
		if3_andlink_ctx->workingmode = 0;
	}

    
    DBGPRINT(DEBUG_TRACE, "==>\n");
	//DBGPRINT(DEBUG_TRACE, "if3_andlink_ctx->workingmode = %d, szNetworkMode = %s\n", if3_andlink_ctx->workingmode, szNetworkMode);
    
    out = (device_online_response_value *)malloc(sizeof(device_online_response_value));
    memset(out, 0, sizeof(device_online_response_value));

    DBGPRINT(DEBUG_TRACE, "%s==>\n", __FUNCTION__);

    xdata.deviceVendor = if3_andlink_ctx->deviceVendor;
    xdata.deviceModel = if3_andlink_ctx->deviceModel;
    xdata.deviceSn = if3_andlink_ctx->deviceSn;
	xdata.FlashSize= if3_andlink_ctx->FlashSize;
	xdata.RamSize= if3_andlink_ctx->RamSize;
    xdata.apUplinkType = if3_andlink_ctx->apUplinkType;
    xdata.radio5 = if3_andlink_ctx->radio5;
    xdata.syncCode = if3_andlink_ctx->syncCode;
    xdata.deviceMac = if3_andlink_ctx->deviceMac;
    
    ret = device_online(if3_andlink_ctx,
        if3_andlink_ctx->current_gw,
        (char *)if3_andlink_ctx->deviceID,
        (char *)if3_andlink_ctx->deviceType,
        (char *)if3_andlink_ctx->firmVersion,
        (char *)if3_andlink_ctx->swVersion,
        (char *)if3_andlink_ctx->PPPOEuser,
        if3_andlink_ctx->workingmode,
        (char *)if3_andlink_ctx->localIPAddr,
        time_stamp,
        xdata,
        out);

#if 0
    if(ret < 0) {
        DBGPRINT(DEBUG_WARN, "device online and get no response\n");
        return -1;
    }
#endif

    if(out != NULL && out->respCode_value == 1000) {
        enQueue(&if3_event_q, EVENT_IF3_REGISTER);
        free(out);
    } else if(ret == 0) {
    		
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.status=%s", ANDLINK_STATUS_ONLINE);
		UciRet = ucix_set(SetStr);			
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucixset error\n");				
			goto finish;
		}			
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.mode=%s", ANDLINK_MODE_HGW);
		UciRet = ucix_set(SetStr);			
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucixset error\n");				
			goto finish;
		}		
		snprintf(SetStr, sizeof(SetStr), "andlink.andlink.heartBeatTime=%d", if3_andlink_ctx->heart_beat_interval);
		UciRet = ucix_set(SetStr);		
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucixset error\n");				
			goto finish;
		}	
		UciRet = ucix_commit("andlink", false);	
		if (UCI_OK != UciRet)
		{
			DBGPRINT(DEBUG_ERROR, "andlink ucixcmt error\n");				
			goto finish;
		}		
        enQueue(&if3_event_q, EVENT_IF3_HEARTBEAT);
    } else if(ret < 0) {
    
       		if(online_delay == ONLINE_INTERVAL) {
			DBGPRINT(DEBUG_WARN, "online failed, retry(online_delay = %d)\n", online_delay);
			sleep(online_delay);
			enQueue(&if3_event_q, EVENT_IF3_ONLINE);
			online_delay *= 6;
		}else if(online_delay < 16*60){
			DBGPRINT(DEBUG_WARN, "online failed, retry(online_delay = %d)\n", online_delay);
			sleep(online_delay);
			enQueue(&if3_event_q, EVENT_IF3_ONLINE);
			online_delay *= 2;
		}else {
			DBGPRINT(DEBUG_WARN, "online failed, retry(online_delay = %d)\n", online_delay);
			sleep(online_delay);
			enQueue(&if3_event_q, EVENT_IF3_ONLINE);
			online_delay = 30*60;			
		}
    } 
    free(if3_andlink_ctx->PPPOEuser);
    return 0;
finish:
	free(if3_andlink_ctx->PPPOEuser);
	ucix_revert("andlink");
	return 0;

	
}

int do_if3_heartbeat() {
    DBGPRINT(DEBUG_TRACE, "==>\n");

    do_cycle_heartbeat(1, if3_andlink_ctx->heart_beat_interval);
    
    return 0;
}

int do_if3_unbind() {
    DBGPRINT(DEBUG_TRACE, "==>\n");

    //clear nvram
    nvram_clear_section();

    //stop heart beat timer
    stop_heartbeat_timer();
    
    return 0;
}

int do_if3_upgrade() {
    char cmd[1024] = { 0 };
    device_inform_reuest_data_value data;
    device_inform_response_value *out = NULL;
    
    DBGPRINT(DEBUG_TRACE, "==>\n");

    //download image
    sprintf(cmd, "/usr/sbin/andlink_fw_download.sh '%s' '%s'", if3_andlink_ctx->fileMode, if3_andlink_ctx->fileUrl);
    DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
    system(cmd);

	/*移动测试不严格要求上报2002，并且未实现升级文件下载进度获取，这里先不上报*/
#if 0
		//send event 2002
		data.respCode = 2002;
		data.respCont = "11";
		device_inform(andlink_ctx, HGW, andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);
#endif

    //send event 2000
    data.respCode = 2000;
    data.respCont = "File Transfer Complete";
    device_inform(if3_andlink_ctx, HGW, if3_andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);

	if(check_upload_file() == -1)
	{
		//send event 2001
		data.respCode = 1001;
		data.respCont = "Invalid argument";
		device_inform(if3_andlink_ctx, HGW, if3_andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);
		return 0;
	}

    //send event 2001
    data.respCode = 2001;
    data.respCont = "File Upgrade Success";
    device_inform(if3_andlink_ctx, HGW, if3_andlink_ctx->deviceID, "FILE", get_timestamp(), data, out);

    //write image file to upgrade section
    memset(cmd, 0, 1024);
    sprintf(cmd, "/usr/sbin/andlink_fw_upgrade.sh '%s' '%d'", if3_andlink_ctx->fileType, if3_andlink_ctx->downMode);
    DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
    system(cmd);

#if 0
    //reboot
    memset(cmd, 0, 1024);
    sprintf(cmd, "/usr/sbin/andlink_fw_reboot.sh %d", if3_andlink_ctx->downMode);
    DBGPRINT(DEBUG_TRACE, "cmd: %s\n", cmd);
    system(cmd);
#endif
    DBGPRINT(DEBUG_TRACE, "<==\n");
    
    return 0;
}

void heart_beat_alarm() {
    int hearbeat_result = 0;

    DBGPRINT(DEBUG_TRACE, "==>\n");

    device_heart_beat(if3_andlink_ctx, if3_andlink_ctx->current_gw, if3_andlink_ctx->deviceID, &hearbeat_result);
}

int do_cycle_heartbeat(int starttime, int interval) {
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
    signal(SIGALRM, heart_beat_alarm);

    g_if3_heartbeat_enable = 1;

    return 0;
}

int stop_heartbeat_timer() {
    DBGPRINT(DEBUG_TRACE, "==>\n");
    struct itimerval _timer;
    memset(&_timer, 0, sizeof(_timer));
    if(setitimer(ITIMER_REAL, &_timer, NULL)) {
        DBGPRINT(DEBUG_ERROR, "stop timer error \n");
    }
    g_if3_heartbeat_enable = 0;

    return 0;
}

int fix_if3_heartbeat_timmer()
{
	unsigned int interval = 0;
	struct itimerval get_t;
	struct itimerval t;

	if(NULL == if3_andlink_ctx || 0 == if3_andlink_ctx->heart_beat_interval)
	{
		DBGPRINT(DEBUG_ERROR, "ctq debug, if3 is not enable heartbeat timmer, fix timmer return !!!\n");
		return -1;
	}
 
	if(getitimer(ITIMER_REAL, &get_t) < 0) {
		DBGPRINT(DEBUG_ERROR, "gettimmer error\n");
		return -1;
	}
	DBGPRINT(DEBUG_INFO, "it_interval.tv_sec=%ld , it_interval.tv_usec=%ld , it_value.tv_sec = %ld,it_value.tv_usec = %ld \n",
		get_t.it_interval.tv_sec, get_t.it_interval.tv_usec, get_t.it_value.tv_sec, get_t.it_value.tv_usec);

	if(get_t.it_interval.tv_sec > 0) {
		DBGPRINT(DEBUG_INFO, "orig timmer exists, no need to set if3 timmer !!!!\n");
		return 1;
	}
	
	interval = if3_andlink_ctx->heart_beat_interval;
	DBGPRINT(DEBUG_TRACE, "==>ctq debug, fix if3 heartbeat timmer, interval = %d\n", interval);
	
	t.it_interval.tv_sec = interval/1000;// ms ->s
	t.it_interval.tv_usec = (interval%1000)*1000;//us

	t.it_value.tv_sec = 1;
	t.it_value.tv_usec = 0;

	if(setitimer(ITIMER_REAL, &t, NULL) < 0) {
		DBGPRINT(DEBUG_ERROR, "settimmer error\n");
		return -1;
	}
	signal(SIGALRM, heart_beat_alarm);

	return 0;
}


void *if3_thread_func() {
    IF3_EVENT e;
    
    while(!b_if3_exit) { 
        e = deQueue(&if3_event_q);

        g_if3_timmer_cnt += 1;
        if(1 == g_if3_heartbeat_enable && 5*10 == g_if3_timmer_cnt) //10s
        {
            fix_if3_heartbeat_timmer();
            g_if3_timmer_cnt = 0;
        }

        if(e == -1) {
            usleep(200*1000);//sleep 200ms
            continue;
        }

        switch(e) {
            case EVENT_IF3_INIT:
                do_if3_init();
                break;

            case EVENT_IF3_REGISTER:
                do_if3_register();
                break;

            case EVENT_IF3_ONLINE:
                do_if3_online();
                break;

            case EVENT_IF3_HEARTBEAT:
                do_if3_heartbeat();
                break;

            case EVENT_IF3_UNBIND:
                do_if3_unbind();
                break;

            case EVENT_IF3_UPGRADE:
                do_if3_upgrade();
                break;
				
			case EVENT_IF3_UPGRADE_FW_NEW:
				do_upgrade_fw_new();
				break;

            default:
                break;
        }
    }

    return 0;
}

int if3_state_machine_init(andlink_context *al_ctx) {
    pthread_t ntid_if3sm;
    int err;

    DBGPRINT(DEBUG_TRACE, "==>\n");
    
    initQueue(&if3_event_q);
    if3_andlink_ctx = al_ctx;
    err = pthread_create(&ntid_if3sm, NULL, if3_thread_func, NULL);
    if(err != 0) {
        DBGPRINT(DEBUG_WARN, "create thread failed\n");
        return -1;
    }

    enQueue(&if3_event_q, EVENT_IF3_INIT);

    return 0;
}

