#if5
CUR_DIR := $(shell pwd)
SDKSRC_DIR := $(CUR_DIR)/sdksrc
SDK_DIR := $(SDKSRC_DIR)/sdk
ADAPSDK_DIR:= $(SDKSRC_DIR)/adapsdk
LIB_HOME := $(CUR_DIR)


TARG := networkif5.a
TESTSDK :=testsdk

#============================================================= 
#if5:依赖库
LIBS := -lm -lssl -lcrypto -lpthread -lrt -lz
#LIBS := -lm -lcurl -lssl -lcrypto -lpthread -lrt -lz -lpaho-mqtt3as -lpaho-mqtt3cs
IF5_LIBS = $(CURL_LIB) $(MQTT3AS_LIB) $(LIBS)


#============================================================= 
INCS := -I$(SDK_DIR)  -I$(SHARE_LIB_DIR) -I$(CURL_INCS) -I$(MQTT_INCS)
SRCS =   $(shell ls $(SDK_DIR)/*.c)  $(shell ls $(SHARE_LIB_DIR)/*.c)
OBJS := $(patsubst %.c, %.o, $(SRCS))

#if5:库
$(TARG):$(OBJS)
	$(AR) -r $@ $^
	#cp $(TARG) $(LIB_HOME)
	mv $(TARG) $(CMHIDIR)

#=============================================================
DEMO_SRCS= $(shell ls $(ADAPSDK_DIR)/*.c) 
DEMO_OBJS= $(patsubst %.c, %.o, $(DEMO_SRCS))

#if5:demo
$(TESTSDK): $(OBJS) $(DEMO_OBJS)
	$(CC) $(CFLAGS) -g -o $^ $(IF5_LIBS)


clean:
	rm -rf *.o
	rm -rf .*.depend

%.o: %.c .%.depend
	@echo "CC $@"
	@$(CC) $(CFLAGS) -g -o $@ -c $<

.%.depend: %.c
	@$(CC) $(CFLAGS) -g -M $< > $@

-include $(OBJS:%.o=.%.depend)	
