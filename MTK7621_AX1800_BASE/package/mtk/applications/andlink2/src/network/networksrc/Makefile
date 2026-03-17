
SDK_DIR=$(shell pwd)
#LIBS := -lm -lcurl -lssl -lcrypto -lpthread -lrt -lz -lpaho-mqtt3as -lpaho-mqtt3cs

COAP_INCS := $(SDK_DIR)/../opensrc/output/include/libcoap
CURL_INCS := $(SDK_DIR)/../opensrc/output/include/curl
MQTT_INCS := $(SDK_DIR)/../opensrc/output/include/mqtt

#库:if3
COAP_LIB := $(SDK_DIR)/../opensrc/output/lib/libcoap.a

#库:if5
MQTT3AS_LIB := $(SDK_DIR)/../opensrc/output/lib/libpaho-mqtt3as.a
CURL_LIB := $(SDK_DIR)/../opensrc/output/lib/libcurl.a

#common库
SHARE_LIB_DIR=$(SDK_DIR)/common

#build目录
BUILD_DTR= $(SDK_DIR)/build
OUTPUT_DIR= $(BUILD_DTR)/output
RUN_DIR= $(BUILD_DTR)/run

#共享
export SDK_DIR SHARE_LIB_DIR\
		#COAP_LIB   MQTT3AS_LIB  CURL_LIB
		#CFLAGS   COAP_INCS  CURL_INCS MQTT_INCS

IF3_DIR=$(SDK_DIR)/network-if3
IF5_DIR=$(SDK_DIR)/network-if5
IF6_DIR=$(SDK_DIR)/network-if6
DEMO_DIR=$(SDK_DIR)/network-if3/sdksrc/adapsdk	

#头文件
CFLAGS+= -I$(SHARE_LIB_DIR) -I$(IF3_DIR)/sdksrc/inc -I$(IF5_DIR)/sdksrc/sdk -I$(IF6_DIR)/sdksrc/sdk

#=============================================================
all :clean
	$(MAKE) -C $(IF6_DIR)
	$(MAKE) -C $(IF5_DIR)
	$(MAKE) -C $(IF3_DIR)
	
	#output:静态库和头文件
	#mkdir -p $(BUILD_DTR)
	#mkdir -p $(OUTPUT_DIR)
	#mkdir -p $(RUN_DIR)	
	#find $(SDK_DIR) -maxdepth 1  -mindepth 1 -not -name 'build' -type d -print -exec cp  -r {} /$(OUTPUT_DIR) \;
	#find $(SDK_DIR) -maxdepth 1 -type f -print -exec cp  -r {} /$(OUTPUT_DIR) \;
	
	#cd $(OUTPUT_DIR)
	#find  $(OUTPUT_DIR)/ -name  '*.o' -type  f -print -exec  rm -rf  {} \;
	#rm -r $(OUTPUT_DIR)/common/*.c
	#rm -r $(OUTPUT_DIR)/network-if3/sdksrc/protocal/*.c
	#rm -r $(OUTPUT_DIR)/network-if3/sdksrc/sdk/*.c
	#rm -r $(OUTPUT_DIR)/network-if5/sdksrc/sdk/*.c
	#rm -r $(OUTPUT_DIR)/network-if6/sdksrc/sdk/*.c
	
clean :
	$(MAKE) -C $(IF3_DIR) clean
	$(MAKE) -C $(IF5_DIR) clean
	$(MAKE) -C $(IF6_DIR) clean
	rm -rf *.a
	find  . -name  '*.o' -type  f -print -exec  rm -rf  {} \;
	find  . -name  '*.depend' -type  f -print -exec  rm -rf  {} \;
	#rm -rf $(BUILD_DTR)
	rm -rf $(SDK_DIR)/temp
	#rm -rf network
	
#demo:
	cp $(TOPDIR)/network/adapt/hynetwork.conf /etc/hynetwork.conf
	#$(MAKE) -C $(IF3_DIR) network

run: build demo
	#run:可执行文件
	cp -r $(SDK_DIR)/doc $(SDK_DIR)/ssl Makefile network readme.txt $(RUN_DIR)
	
distclean:
	$(MAKE) -C $(IF3_DIR) distclean
	$(MAKE) -C $(IF5_DIR) distclean

build:
	mkdir -p $(BUILD_DTR)
	mkdir -p $(OUTPUT_DIR)
	mkdir -p $(RUN_DIR)	
	
.PHONY : all clean tags

	
#demo_clean:
#	$(MAKE) -C $(DEMO_DIR) demo_clean
#	rm -rf demo