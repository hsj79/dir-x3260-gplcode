#
# hua.shao@mediatek.com
#
# MTK Property Software.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=andlink
PKG_RELEASE:=1

PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)

include $(INCLUDE_DIR)/package.mk

define Package/andlink
  SECTION:=MTK Properties
  CATEGORY:=MTK Properties
  TITLE:=MTK AndLink Daemon
  DEPENDS:=+libpthread +libcoap +libnvram +libopenssl +librt +libuci +libcurl +libpaho-mqtt +libjson-c

  SUBMENU:=Applications
endef

define Package/andlink/config
config VLAN_FEATURE
	bool "VLAN Feature"
	depends on PACKAGE_andlink
	default n
	help
		for VLAN feature.

config ANDLINK_REGION_CODE
	string "Andlink Region Code"
	depends on PACKAGE_andlink
	help
		for andlink region code
endef

define Package/andlink/description
  AndLink Daemon
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/	
	$(CP) ./andlink.init $(PKG_BUILD_DIR)/
	$(CP) ./andlink.hotplug $(PKG_BUILD_DIR)/
endef

TARGET_CFLAGS += -Wall

ifdef CONFIG_TARGET_ramips_mt7620
MAKE_FLAGS += GPIO_PIN=0
MAKE_FLAGS += CURRENT_CHIP=0x7620
else
ifdef CONFIG_TARGET_ramips_mt7621
MAKE_FLAGS += GPIO_PIN=18
MAKE_FLAGS += CURRENT_CHIP=0x7621
else
ifdef CONFIG_TARGET_ramips_mt7628
MAKE_FLAGS += GPIO_PIN=38
MAKE_FLAGS += CURRENT_CHIP=0x7628
endif
endif
endif

ifdef CONFIG_PACKAGE_kmod-mt76x2e
MAKE_FLAGS += MT7612_ENABLE=0x1
else
MAKE_FLAGS += MT7612_ENABLE=0x0
endif

ifdef CONFIG_PACKAGE_kmod-mt7603e
MAKE_FLAGS += MT7603_ENABLE=0x1
else
MAKE_FLAGS += MT7603_ENABLE=0x0
endif

#THIS is for opwenrt LEDE
MAKE_FLAGS += LEDE_ENABLE=0x1

ifeq ("$(CONFIG_VLAN_FEATURE)", "y")
MAKE_FLAGS += VLAN_FEATURE=0x1
endif

#ifdef CONFIG_PACKAGE_kmod-mt7663e
#MAKE_FLAGS += MT7663_ENABLE=0x1
#ifdef CONFIG_KCONFIG_SECOND_IF_MT7663E
#	MAKE_FLAGS += MT7663_IF_CARD=2
#else 
#	MAKE_FLAGS += MT7663_IF_CARD=1
#endif
#else
#MAKE_FLAGS += MT7663_ENABLE=0x0
#endif

define Build/Configure
endef

define Package/andlink/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_DIR) $(1)/etc/andlink
	$(INSTALL_DIR) $(1)/etc/andlink/ssl
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/andlink $(1)/usr/bin
	$(CP) ./andlink.conf $(1)/etc/andlink
	$(CP) ./ssl/client.pem $(1)/etc/andlink/ssl
	$(CP) ./ssl/test-root-ca.crt $(1)/etc/andlink/ssl
	$(CP) ./src/update/andlink_fw_download.sh $(1)/usr/sbin
	$(CP) ./src/update/andlink_fw_reboot.sh $(1)/usr/sbin
	$(CP) ./src/update/andlink_fw_upgrade.sh $(1)/usr/sbin
	$(CP) ./src/update/fw_upgrade.sh $(1)/usr/sbin
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/andlink.init $(1)/etc/init.d/andlink
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_BIN) ./files/andlink.config $(1)/etc/config/andlink
ifeq ($(CONFIG_ANDLINK_REGION_CODE), "JSU")
	#for Jiangsu Province
	sed -i "/option area_code/s/.*/\toption area_code 'JSU'/" $(1)/etc/config/andlink
	sed -i "/option wired_macfilter_fun/s/.*/\toption wired_macfilter_fun '1'/" $(1)/etc/config/andlink
else ifneq ($(CONFIG_ANDLINK_REGION_CODE), "")
	sed -i "/option area_code/s/.*/\toption area_code '$(CONFIG_ANDLINK_REGION_CODE)'/" $(1)/etc/config/andlink
endif
ifeq ("$(CONFIG_PACKAGE_greenplugin)", "y")
	#for greenplugin version
	sed -i "/SWVersion/s/.*/SWVersion = V5.1.01\r/" $(1)/etc/andlink/andlink.conf
endif
ifeq ("$(CONFIG_MODEL_TW1201L)", "y")
	sed -i "/DeviceVendor/s/.*/DeviceVendor = TW\r/" $(1)/etc/andlink/andlink.conf
	sed -i "/DeviceModel/s/.*/DeviceModel = TW1201L\r/" $(1)/etc/andlink/andlink.conf
endif
	$(INSTALL_DIR) $(1)/etc/hotplug.d/iface
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/andlink.hotplug $(1)/etc/hotplug.d/iface/25-andlink
endef

$(eval $(call BuildPackage,andlink))

