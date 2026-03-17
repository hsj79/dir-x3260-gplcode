#if3
CUR_DIR := $(shell pwd)
SDKSRC_DIR := $(CUR_DIR)/sdksrc
API_DIR := $(SDKSRC_DIR)/sdk
DEMO_PDIR := $(SDKSRC_DIR)/adapsdk
HEAD_DIR := $(SDKSRC_DIR)/inc
LIB_DIR := $(SDKSRC_DIR)/protocal
MOBILEFLAGS:= -DWITH_POSIX -fno-stack-protector

#if5:h文件
IF5_SDK_DIR := $(SDK_DIR)/network-if5/sdksrc/sdk
IF5_ADAPSDK_DIR:= $(SDK_DIR)/network-if5/sdksrc/adapsdk

#if6:h文件
IF6_SDK_DIR:= $(SDK_DIR)/network-if6/sdksrc/sdk
IF6_ADAPSDK_DIR:= $(SDK_DIR)/network-if6/sdksrc/adapsdk

.PHONY: network_if3.a network
#==================================================
#TARG := network_if3.a

#ELFFILE :=network

#============================================================= 
INCS := -I$(HEAD_DIR) -I$(API_DIR) -I$(LIB_DIR) -I$(SHARE_LIB_DIR) \
		-I$(IF5_SDK_DIR) -I$(IF6_SDK_DIR) \
		-I$(COAP_INCS) -I$(CURL_INCS) -I$(MQTT_INCS)

SRCS := $(shell ls $(API_DIR)/*.c) $(shell ls $(LIB_DIR)/*.c) $(shell ls $(SHARE_LIB_DIR)/*.c)
OBJS:= $(patsubst %.c, %.o, $(SRCS))

all: network_if3.a

#生成if3.a
network_if3.a: $(OBJS)
	$(AR) -r $@ $^
	mv network_if3.a $(CMHIDIR)


#==================================================
#连接选项，使用线程库
IF3_LIBS= $(SDKSRC_DIR)/network_if3.a
IF5_LIBS= $(SDK_DIR)/network-if5/sdksrc/sdk/networkif5.a
IF6_LIBS= $(SDK_DIR)/network-if6/sdksrc/sdk/networkif6.a

LDFLAGS += $(OPENSRC_INSTALL_DIR)/lib/libcurl.a \
		$(OPENSRC_INSTALL_DIR)/lib/libcoap.a   \
		$(OPENSRC_INSTALL_DIR)/lib/libpaho-mqtt3as.a \
		#$(OPENSRC_INSTALL_DIR)/lib/libjson.a \
		-lpthread -lm -lrt -ldl -lz -lssl -lcrypto 
		
#================================================
DEMO_SRCS:=$(shell ls $(DEMO_PDIR)/*.c) $(shell ls $(IF5_ADAPSDK_DIR)/*.c)
DEMO_OBJS:=$(patsubst %.c, %.o, $(DEMO_SRCS))

#demo
network: $(DEMO_OBJS)
	$(CC) $(CFLAGS) -g -o $@ $^ $(IF3_LIBS) $(IF5_LIBS) $(IF6_LIBS) $(LDFLAGS) $(CRYPTOLIB) $(ZLIBTOLIB)
	mv network $(CMHIDIR)

.Phony: clean
clean:
	rm -rf *.o
	rm -rf .*.depend

.c.o:
	$(CC) $(CFLAGS) $(MOBILEFLAGS) -g -c $< -o $@ $(LDFLAGS) $(ZLIBTOLIB)
	
strip:
	$(STRIP) network
#%.o: %.c .%.depend
#	@echo "CC $@"
#	@echo "xiong test"
#	@$(CC) $(CFLAGS) $(MOBILEFLAGS) -o $@ -c $< $(LDFLAGS) $(CRYPTOLIB)

#.%.depend: %.c
#	@echo "xiong test"
#	@$(CC) $(CFLAGS) -M $< > $@ $(LDFLAGS) $(CRYPTOLIB)

#-include $(OBJS:%.o=.%.depend) 
#-include $(DEMO_OBJS:%.o=.%.depend)		