include $(TOPDIR)/rules.mk

PKG_NAME:=agent
PKG_VERSION:=1.00
PK_RELEASE:=1

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk

define Package/agent
	SECTION:=TW Prog Priv
	CATEGORY:=TW Prog Priv
	DEPENDS:=+libexpat +libuci +libubox +libubus +libjson-c +libblobmsg-json +libpthread +libcommon +libnvram_ext
	TITLE:=agent --HNAP agent module
endef

define Package/agent/description
	agent --HNAP agent module.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
	$(CP) ./files/* $(PKG_BUILD_DIR)/
endef

ifeq ("$(CONFIG_ARCH_64BIT)", "y")
	TARGET_CFLAGS += -DCONFIG_ARCH_64BIT
endif

ifeq ("$(CONFIG_PACKAGE_EasyMeshDaemon)", "y")
	TARGET_CFLAGS += -DSUPPORT_DLINK_EASYMESH
endif

ifeq ("$(CONFIG_PACKAGE_emLooping)", "y")
	TARGET_CFLAGS += -DSUPPORT_EM_LOOPING
endif

MAKE_FLAGS += \
	CFLAGS="$(TARGET_CFLAGS)"
	
TARGET_CPPFLAGS := -I$(LINUX_DIR)/include/generated \
	-I$(STAGING_DIR)/usr/include/ \

define Package/agent/install
	$(INSTALL_DIR) $(1)/sbin/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/agent $(1)/sbin/agent
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/agent_cli $(1)/sbin/agent_cli
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/meshagent.init $(1)/etc/init.d/meshagent
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_BIN) ./files/meshagent.config $(1)/etc/config/meshagent
endef

$(eval $(call BuildPackage,agent))
