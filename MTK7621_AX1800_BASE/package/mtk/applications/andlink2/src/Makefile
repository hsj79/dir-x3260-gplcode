.PHONY: andlink2

CURR_DIR := $(shell pwd)
OPENSRC_INSTALL_DIR := $(CURR_DIR)/network/opensrc/output

#opensrc  ========================================
#CFLAGS = -g -O2 -Wno-system-headers  -fPIC -ldl -rdynamic -funwind-tables -ffunction-sections
##add FORTIFY_SOURCE##
CFLAGS = -g -O2 -Wno-system-headers -fstack-protector-all -fPIC -Wl,-z,noexecstack  -z,relro,-z,now -ldl -rdynamic -funwind-tables -ffunction-sections


CFLAGS += -I$(OPENSRC_INSTALL_DIR)/include/curl -I$(OPENSRC_INSTALL_DIR)/include/libcoap -I$(OPENSRC_INSTALL_DIR)/include/mqtt
LIB_CFLAGS  = -shared  $(CFLAGS)


LDFLAGS +=$(OPENSRC_INSTALL_DIR)/lib/libcurl.a \
		$(OPENSRC_INSTALL_DIR)/lib/libcoap.a   \
		$(OPENSRC_INSTALL_DIR)/lib/libpaho-mqtt3as.a \
		-lc -lpthread -lm -lrt -lz -lssl -lcrypto
		
#手动添加openssl lz  #厂商适配需删除
#LDFLAGS += -L/home/liushen/share/toolchains/X86/openssl-1.0.2d -lcrypto -lssl 

#libnetwork.a =====================================
#LIB_STATIC=libnetwork.a
#ALL_SRCS += $(shell find ./networksrc  -name \*.c)
#OBJS += $(ALL_SRCS:.c=.o)

#api: 
#	$(MAKE) -C opensrc all
#	$(MAKE) -C networksrc all
#	$(AR) -r $(LIB_STATIC) $(OBJS)
	
#ifeq ($(strip $(LD_STATIC_OPEN_SO)),) 	
#	$(CC) $(LIB_CFLAGS) $(LIB_LDFLAGS) -o $(LIB_FILENAME) $(OBJS)
#else
#	$(CC) $(LIB_CFLAGS) $(LIB_LDFLAGS) -o $(LIB_FILENAME) $(OBJS) libcurl.a  libjson.a libpaho-mqtt3as.a libcoap.a
#endif
#	@echo "--------------------------"

#cmhi ==============================================
SDKIF3_DIR := $(CURR_DIR)/network/networksrc/network-if3/sdksrc
SDKIF5_DIR := $(CURR_DIR)/network/networksrc/network-if5/sdksrc/sdk
SDKIF6_DIR := $(CURR_DIR)/network/networksrc/network-if6/sdksrc/sdk
COMMON_LIB_DIR=$(CURR_DIR)/network/networksrc/common
CFLAGS += -I$(COMMON_LIB_DIR) -I$(SDKIF3_DIR)/inc -I$(SDKIF5_DIR) -I$(SDKIF6_DIR)

LIBS = $(CURR_DIR)/network/libnetwork.a

#adapt ============================================
IF3_DEMO_DIR := $(CURR_DIR)/network/adapt/if3_adapsdk
IF5_DEMO_DIR := $(CURR_DIR)/network/adapt/if5_adapsdk
DEMO_SRCS:=$(shell ls $(IF3_DEMO_DIR)/*.c) $(shell ls $(IF5_DEMO_DIR)/*.c)
DEMO_OBJS:=$(patsubst %.c, %.o, $(DEMO_SRCS))

all: andlink2
	
andlink2: $(DEMO_OBJS)
	$(CC) $(LIBS) -o $@ $^ $(LIB_CFLAGS) $(LDFLAGS)
	#cp andlink2 $(TOPDIR)
	
romfs:
	$(ROMFSINST) andlink2 /bin/andlink2

clean:
	rm -rf $(IF3_DEMO_DIR)/*.o
	rm -rf $(IF5_DEMO_DIR)/*.o
	rm -rf andlink2

distclean:
	rm -rf $(IF3_DEMO_DIR)/*.o
	rm -rf $(IF5_DEMO_DIR)/*.o
	rm -rf andlink2
	
install:
	$(MAKE) -C opensrc install
	cp -rf $(LIB_FILENAME) $(RELEASE_LIB_DIR)/$(LIB_FILENAME)
	#cp -rf demo/demo $(RELEASE_BIN_DIR)/demo