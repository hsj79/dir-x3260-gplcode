#===================mips===================
#小米(MTK7621)
#OPENSRCDIR=/home/liushen/share/toolchains/mips/xiaomi
#九联AN1202L/九州WF-7011/腾达MW5 (RTK8197)    
#OPENSRCDIR=/home/liushen/share/toolchains/mips/360
#360(RTK8197)  openssl-1.1.1c
#OPENSRCDIR=/home/liushen/share/toolchains/mips/360
#360 (MTK) openssl-1.1.1
OPENSRCDIR=/home/liushen/share/toolchains/mips/360-MTK
#中磊(RTK8198)
#OPENSRCDIR=/home/liushen/share/toolchains/mips/zhonglei
#极讯(MTK7621)
#OPENSRCDIR=/home/liushen/share/toolchains/mips/jixun
#华硕(BCM)      #!! openssl-1.1
#OPENSRCDIR=/home/liushen/share/toolchains/mips/huashuo
#锐捷(高通9531)
#OPENSRCDIR=/home/liushen/share/toolchains/mips/ruijie
#兆驰(MTK)
#OPENSRCDIR=/home/liushen/share/toolchains/mips/zhaochi

#===================ARM/linaro===================
#九州WF-7021/九联WR4301 (BCM6755)
#OPENSRCDIR=/home/liushen/share/toolchains/linaro/jiuzhou

#天邑TY-6201/康特WR4301/终端RM20-6 (BCM6755)  #!! openssl-1.1.1b
#OPENSRCDIR=/home/liushen/share/toolchains/linaro/tianyi

#共进 (BCM6750)  #!! openssl-1.1.1b
#OPENSRCDIR=/home/liushen/share/toolchains/linaro/gongjin

#闻泰 MR1（ARM-SDX55）#ssl-1.02   M51#ssl-1.1.1a
#OPENSRCDIR=/home/liushen/share/toolchains/linaro/wentai

#终端RM20-6s（ARM-Hi5671）
#OPENSRCDIR=/home/liushen/share/toolchains/linaro/zhongduan

#终端公司RM20-6 (ARM-BCM6755) #ssl-1.1.1b  !!!
#OPENSRCDIR=/home/liushen/share/toolchains/linaro/zhongduan-ARM-BCM6755/openssl

#===================X86===================
#X86 by zyd
#OPENSRCDIR=/home/liushen/share/toolchains/X86
#X86 jira 
#OPENSRCDIR=/home/gitcode/code/toolchains/X86



#====selected different ssl libz version==========
#默认
#OPENSSL=openssl-1.0.2d
#共进(MTK7621AT) ssl-1.0.2s
OPENSSL=openssl-1.0.2s
#天邑/终端公司RM20-6
#OPENSSL=openssl-1.1.1b
#360/华硕 
#OPENSSL=openssl-1.1.1c
#闻泰M51（ARM-SDX55）
#OPENSSL=openssl-1.1.1a

LDFLAGS = -L$(OPENSRCDIR)/zlib-1.2.8
CFLAGS = -I$(OPENSRCDIR)/zlib-1.2.8

LDFLAGS += -L$(OPENSRCDIR)/$(OPENSSL) -lssl -lcrypto 
CFLAGS += -I$(OPENSRCDIR)/$(OPENSSL)/include/
CFLAGS += -g -O2 -Wno-system-headers -pthread  -fPIC -ldl -rdynamic -funwind-tables -ffunction-sections
#CFLAGS += -g -O2 -Wno-system-headers -pthread  -fstack-protector -fPIC -ldl -rdynamic -funwind-tables -ffunction-sections

#===================
all: 
	mkdir -p $(OPENSRC_INSTALL_DIR)/bin
	mkdir -p $(OPENSRC_INSTALL_DIR)/lib
	mkdir -p $(OPENSRC_INSTALL_DIR)/include
	$(MAKE) -C coap all
	$(MAKE) -C mqtt all
	$(MAKE) -C mqtt install  prefix=$(OPENSRC_INSTALL_DIR)
	$(MAKE) -C https all
ifneq ($(strip $(LD_STATIC_OPEN_SO)),) 	
	cp -f $(OPENSRC_INSTALL_DIR)/lib/libcoap.a $(SRCDIR)/libcoap.a
	cp -f $(OPENSRC_INSTALL_DIR)/lib/libcurl.a $(SRCDIR)/libcurl.a
	cp -f $(OPENSRC_INSTALL_DIR)/lib/libpaho-mqtt3as.a $(SRCDIR)/libpaho-mqtt3as.a	
endif
	cp -rf $(OPENSRC_INSTALL_DIR)/bin $(RELEASE_LIB_DIR)
	cp -rf $(OPENSRC_INSTALL_DIR)/lib $(RELEASE_LIB_DIR)
	cp -rf $(OPENSRC_INSTALL_DIR)/include $(RELEASE_LIB_DIR)
	
clean:
	$(MAKE) -C coap clean
	$(MAKE) -C mqtt clean prefix=$(OPENSRC_INSTALL_DIR)
	$(MAKE) -C https clean
	-rm -rf $(SRCDIR)/*.a

distclean:
	$(MAKE) -C coap distclean
	-$(MAKE) -C mqtt uninstall   prefix=$(OPENSRC_INSTALL_DIR)
	$(MAKE) -C https distclean
	rm -rf $(OPENSRC_INSTALL_DIR)/*
	
install:
ifeq ($(strip $(LD_STATIC_OPEN_SO)),) 	
	#cp -f $(OPENSRC_INSTALL_DIR)/lib/libcoap.so.4.1.1 $(RELEASE_LIB_DIR)/libcoap.so
	cp -f $(OPENSRC_INSTALL_DIR)/lib/libcurl.so.4.5.0 $(RELEASE_LIB_DIR)/libcurl.so	
	cp -f $(OPENSRC_INSTALL_DIR)/lib/libpaho-mqtt3as.so.1.0 $(RELEASE_LIB_DIR)/libpaho-mqtt3as.so.1	
endif
