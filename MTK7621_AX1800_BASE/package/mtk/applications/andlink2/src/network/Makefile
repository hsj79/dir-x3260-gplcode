
.PHONY: demo api

ifeq ($(strip $(DEBUG_SYMBOLS)),) 
LIB_FILENAME = libnetwork.so
CFLAGS += -g
else
LIB_FILENAME = libnetwork_dbg.so
endif

#opensrc ==============================
CFLAGS +=-I$(OPENSRC_INSTALL_DIR)/include/curl -I$(OPENSRC_INSTALL_DIR)/include/libcoap \
		-I$(OPENSRC_INSTALL_DIR)/include/mqtt -I$(SRCDIR)/inc

#cmhi ================================
LIB_STATIC=libnetwork.a
LIB_CFLAGS  = -shared  $(CFLAGS) 

ALL_SRCS += $(shell find ./networksrc  -name \*.c)
OBJS += $(ALL_SRCS:.c=.o)

api: 
	$(MAKE) -C networksrc all
	$(AR) -r $(LIB_STATIC) $(OBJS)

#生成libnetwork.so
#ifeq ($(strip $(LD_STATIC_OPEN_SO)),) 	
#	$(CC) $(LIB_CFLAGS) $(LIB_LDFLAGS) -o $(LIB_FILENAME) $(OBJS)
#else
#	$(CC) $(LIB_CFLAGS) $(LIB_LDFLAGS) -o $(LIB_FILENAME) $(OBJS) libcurl.a libpaho-mqtt3as.a libcoap.a
#endif
	@echo "--------------------------"

#cmhi (if3 if5 if6)============================
CURR_DIR := $(shell pwd)
SDKIF3_DIR := $(CURR_DIR)/networksrc/network-if3/sdksrc
SDKIF5_DIR := $(CURR_DIR)/networksrc/network-if5/sdksrc/sdk
SDKIF6_DIR := $(CURR_DIR)/networksrc/network-if6/sdksrc/sdk
COMMON_LIB_DIR=$(CURR_DIR)/networksrc/common
CFLAGS += -I$(COMMON_LIB_DIR) -I$(SDKIF3_DIR)/inc -I$(SDKIF5_DIR) -I$(SDKIF6_DIR)

IF3_LIBS= $(SDKIF3_DIR)/network_if3.a
IF5_LIBS= $(SDKIF5_DIR)/networkif5.a
IF6_LIBS= $(SDKIF6_DIR)/networkif6.a

LDFLAGS += $(OPENSRC_INSTALL_DIR)/lib/libcurl.a \
		$(OPENSRC_INSTALL_DIR)/lib/libcoap.a   \
		$(OPENSRC_INSTALL_DIR)/lib/libpaho-mqtt3as.a \
		-lc -lpthread -lm -lrt -ldl -lz -lssl -lcrypto 

#demo  =========================================
#IF3_DEMO_DIR := $(CURR_DIR)/adapt/if3_adapsdk
#IF5_DEMO_DIR := $(CURR_DIR)/adapt/if5_adapsdk
#DEMO_SRCS:=$(shell ls $(IF3_DEMO_DIR)/*.c) $(shell ls $(IF5_DEMO_DIR)/*.c)
#DEMO_OBJS:=$(patsubst %.c, %.o, $(DEMO_SRCS))
#network: $(DEMO_OBJS)
#	$(CC) $(CFLAGS) -o $@ $^ $(ZLIBTOLIB) $(IF3_LIBS) $(IF5_LIBS) $(IF6_LIBS) $(LDFLAGS) $(CRYPTOLIB)

#================================================
.PHONY: network
network:
	$(MAKE) -C adapt

network_clean:	
	$(MAKE) -C adapt clean

all: api
	#$(MAKE) -C demo 
	
clean:
	rm -rf *.o
	rm -rf *.so
	rm -rf *.a
	$(MAKE) -C opensrc clean
	$(MAKE) -C networksrc clean
	$(MAKE) -C adapt clean
	
distclean:
	rm -rf *.o
	rm -rf *.so
	rm -rf *.a
	rm -rf network
	$(MAKE) -C opensrc distclean
	$(MAKE) -C networksrc clean
	$(MAKE) -C adapt distclean
	
install:
	$(MAKE) -C opensrc install
	cp -rf $(LIB_FILENAME) $(RELEASE_LIB_DIR)/$(LIB_FILENAME)
	#cp -rf demo/demo $(RELEASE_BIN_DIR)/demo