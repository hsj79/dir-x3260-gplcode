BIN = andlink
LIB = -lpthread -lcoap-1 -lnvram -lcrypto -luci -lm -lrt -lcurl -lpaho-mqtt3cs -lpaho-mqtt3as -ljson-c

OBJ = andlink.o state_machine.o coap_list.o

OBJ += wifi/wifi.o wifi/wifi_sdk.o wifi/iwlib.o

OBJ += client/coap_client.o client/device_control.o client/network_config.o

OBJ += json/cJSON.o

OBJ += server/coap_server.o server/message_handle.o

OBJ +=utils/utils.o utils/queue.o utils/crypto.o utils/blockmgmt.o storage/data.o storage/config.o utils/indicator.o utils/utils_uci.o
OBJ +=if6/if6_state_machine.o if6/if6_session.o if6/if6_tx.o if6/if6_rx.o if6/if6_request_handler.o if6/if6_crypto.o

OBJ +=if5/if5_https.o if5/if5_session.o if5/if5_mqtt.o if5/if5_request_handler.o

OBJ +=md5/md5.o

OBJ +=switch/switch.o

OBJ +=if3/if3_state_machine.o
OBJ +=if5/if5_state_machine.o

ifdef GPIO_PIN
CFLAGS += -DGPIO_PIN=$(GPIO_PIN)
endif

ifdef CURRENT_CHIP
CFLAGS += -DCURRENT_CHIP=$(CURRENT_CHIP)
endif

ifdef MT7603_ENABLE
CFLAGS += -DMT7603=$(MT7603_ENABLE)
endif

ifdef MT7612_ENABLE
CFLAGS += -DMT7612=$(MT7612_ENABLE)
endif

ifdef VLAN_FEATURE
CFLAGS += -DVLAN_FEATURE
endif

#ifdef MT7663_ENABLE
#CFLAGS += -DMT7663=$(MT7663_ENABLE)
#CFLAGS += -DMT7663_IF_CARD = $(MT7663_IF_CARD)
#endif

CFLAGS += -Iinclude -Iwifi -DWITH_POSIX -g

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(LDFLAGS) -g -o $@ $^ $(LIB)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(BIN) $(OBJ)
