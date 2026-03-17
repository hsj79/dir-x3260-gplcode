include $(TOPDIR)/rules.mk

PKG_NAME:=EasyMeshDaemon
PKG_VERSION:=1.00
PK_RELEASE:=1

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk

ifeq ($(CONFIG_CUSTOM_PRODUCT), "COVR-X1860")
TARGET=COVR_X1860
endif

ifeq ($(CONFIG_CUSTOM_PRODUCT), "DIR-X1860")
TARGET=COVR_X1860
endif

ifeq ($(CONFIG_CUSTOM_PRODUCT), "DIR-X3260")
TARGET=DIR_X3260
endif

TARGET_CPPFLAGS := -I$(LINUX_DIR)/include

define Package/EasyMeshDaemon
	SECTION:=TW Prog Priv
	CATEGORY:=TW Prog Priv
	DEPENDS:= 
	TITLE:=EasyMeshDaemon --Dlink for Easymesh Daemon
endef

define Package/EasyMeshDaemon/description
	EasyMeshDaemon --Dlink for Easymesh Daemon.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	mkdir -p ./etc
		mkdir -p ./lib
			mkdir -p ./staticLib
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Build/Compile
#	cd $(PKG_BUILD_DIR);make -s TARGET=$(TARGET)
endef

define Package/EasyMeshDaemon/install
	$(INSTALL_DIR) $(1)/bin/
	$(INSTALL_BIN) ./src/EasyMeshDaemon $(1)/bin/EasyMeshDaemon
	$(INSTALL_BIN) ./src/mosquitto $(1)/bin/mosquitto
	$(INSTALL_BIN) ./src/writeBSS $(1)/bin/writeBSS
	$(INSTALL_BIN) ./src/scripts/ezmesh_init.sh $(1)/bin/ezmesh_init.sh

	$(INSTALL_DIR) $(1)/etc/
	$(INSTALL_DIR) $(1)/lib/
	$(CP) ./etc/* $(1)/etc/
	$(CP) ./staticLib/* $(1)/lib/
	$(CP) ./lib/* $(1)/lib/
endef

$(eval $(call BuildPackage,EasyMeshDaemon))
