#if6
CUR_DIR := $(shell pwd)
SDKSRC_DIR := $(CUR_DIR)/sdksrc
SDK_DIR := $(SDKSRC_DIR)/sdk
ADAPSDK_DIR:= $(SDKSRC_DIR)/adapsdk
IF3_INC_DIR:=$(SDK_DIR)/network-if3/sdksrc/inc
IF5_SDK_DIR:= $(SDK_DIR)/network-if5/sdksrc/sdk
LIB_HOME := $(CUR_DIR)

TARG := networkif6.a
TESTSDK := testsdk

#============================================================= 
LIBS := -lm -lssl -lcrypto -lpthread -lrt -lz
IF6_LIBS = $(CURL_LIB) $(LIBS)

#============================================================= 
INCS := -I$(SDK_DIR) -I$(SHARE_LIB_DIR) -I$(CURL_INCS) -I$(IF3_INC_DIR) -I$(IF5_SDK_DIR)
SRCS := $(shell ls $(SDK_DIR)/*.c) $(shell ls $(SHARE_LIB_DIR)/*.c)
OBJS := $(patsubst %.c, %.o, $(SRCS))

$(TARG) : $(OBJS)
	$(AR) -r $@ $^
	mv $(TARG) $(CMHIDIR)
	
#============================================================= 
DEMO_SRCS= $(shell ls $(ADAPSDK_DIR)/*.c) 
DEMO_OBJS= $(patsubst %.c, %.o, $(DEMO_SRCS))

# $(TESTSDK): $(TARG)
	# $(CC) $(CFLAGS)  -o $@  $(TARG)  $(IF6_LIBS)
$(TESTSDK): $(OBJS) $(DEMO_OBJS)
	$(CC) $(CFLAGS)  -o $^ $(IF6_LIBS)


clean:
	rm -rf *.o
	rm -rf .*.depend

%.o: %.c .%.depend
	@echo "CC $@"
	@$(CC) $(CFLAGS) -g -o $@ -c $<

.%.depend: %.c
	@$(CC) $(CFLAGS) -g -M $< > $@

-include $(OBJS:%.o=.%.depend)	
