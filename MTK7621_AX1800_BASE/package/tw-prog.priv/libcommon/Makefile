#
# Copyright (C) 2010-2014 hua.shao@mediatek.com
#
# MTK Property Software.
#

include $(TOPDIR)/rules.mk
include $(TOPDIR)/include/kernel.mk

PKG_NAME:=libcommon
PKG_REVISION:=1.00
PKG_RELEASE:=1

# This specifies the directory where we¡¯re going to build the program.
# The root build directory, $(BUILD_DIR), is by default the build_mipsel
# directory in your OpenWrt SDK directory

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk

# Specify package information for this program.
# The variables defined here should be self explanatory.
# If you are running Kamikaze, delete the DESCRIPTION
# variable below and uncomment the Kamikaze define
# directive for the description below

define Package/libcommon
        SECTION:=TW Prog Priv
        CATEGORY:=TW Prog Priv
	TITLE:=libcommon
	DEPENDS:=+libuci +libopenssl +libnvram_ext
endef

# Uncomment portion below for Kamikaze and delete DESCRIPTION variable above
define Package/libcommon/description
	Common files
endef

ifeq ("$(CONFIG_ARCH_64BIT)", "y")
	TARGET_CFLAGS += -DCONFIG_ARCH_64BIT
endif

TARGET_CFLAGS += \
	-I$(LINUX_DIR)/include/generated
	
MAKE_FLAGS += \
	CFLAGS="$(TARGET_CFLAGS)"
	
define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
	$(CP) ./include/* $(PKG_BUILD_DIR)/
	$(call Build/Prepare/Default)
endef

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/include
	$(CP)   ./include/*.h $(1)/usr/include/
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP)	$(PKG_BUILD_DIR)/lib*.so $(1)/usr/lib/
endef

ifeq ($(CONFIG_CUSTOM_PRODUCT), "COVR-X1860")
TARGET_CFLAGS += -DSUPPORT_DFS_CE
TARGET_CFLAGS += -DSUPPORT_DFS_FCC
TARGET_CFLAGS += -DSUPPORT_DFS_IC
TARGET_CFLAGS += -DSUPPORT_DFS_IN
TARGET_CFLAGS += -D__COVR_X1860__
TARGET_CFLAGS += -D_SUPPORT_WLAN_7915D_
endif

ifeq ($(CONFIG_CUSTOM_PRODUCT), "DIR-X1860")
TARGET_CFLAGS += -DSUPPORT_DFS_CE
TARGET_CFLAGS += -DSUPPORT_DFS_FCC
TARGET_CFLAGS += -DSUPPORT_DFS_IC
TARGET_CFLAGS += -DSUPPORT_DFS_IN
TARGET_CFLAGS += -D__DIR_X1860__
TARGET_CFLAGS += -D_SUPPORT_WLAN_7915D_
endif

ifeq ($(CONFIG_CUSTOM_PRODUCT), "DIR-X3260")
TARGET_CFLAGS += -DSUPPORT_DFS_CE
TARGET_CFLAGS += -DSUPPORT_DFS_FCC
TARGET_CFLAGS += -DSUPPORT_DFS_IC
TARGET_CFLAGS += -DSUPPORT_DFS_IN
TARGET_CFLAGS += -DSUPPORT_DFS_KR
TARGET_CFLAGS += -D__DIR_X3260__
TARGET_CFLAGS += -D_SUPPORT_WLAN_7915N_
endif

ifeq ("$(CONFIG_PACKAGE_mydlink)", "y")
TARGET_CFLAGS += -D__CONFIG_MYDLINK_SUPPORT__
endif

ifeq ("$(CONFIG_PACKAGE_EasyMeshDaemon)", "y")
TARGET_CFLAGS  += -DSUPPORT_DLINK_EASYMESH
endif

define Package/libcommon/install
	$(INSTALL_DIR) $(1)/usr/lib
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/*.so $(1)/usr/lib
endef

$(eval $(call BuildPackage,libcommon))

