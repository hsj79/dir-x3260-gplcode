# 
# Copyright (C) 2006-2008 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk
#include $(INCLUDE_DIR)/kernel.mk

# Name and release number of this package
PKG_NAME:=prog-cgi_dlink
PKG_RELEASE:=1


# This specifies the directory where we’re going to build the program.
# The root build directory, $(BUILD_DIR), is by default the build_mipsel
# directory in your OpenWrt SDK directory

PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)
PKG_KCONFIG:=RALINK_MT7620 RALINK_MT7621 AP143
PKG_CONFIG_DEPENDS:=$(foreach c, $(PKG_KCONFIG),$(if $(CONFIG_$c),CONFIG_$(c)))


include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/kernel.mk


# Specify package information for this program.
# The variables defined here should be self explanatory.
# If you are running Kamikaze, delete the DESCRIPTION
# variable below and uncomment the Kamikaze define
# directive for the description below

define Package/prog-cgi_dlink
	SECTION:=TW Prog Priv
	CATEGORY:=TW Prog Priv
	TITLE:=prog-cgi_dlink
	DEPENDS:=+librt +libuci +libopenssl +fcgi  +libubus +libubox +libnvram_ext +libjson-c +libblobmsg-json +libcommon +libuuid
endef

define Package/prog-cgi_dlink/extra_provides
	echo "libblobmsg_json.so";\
	echo "libcommon.so";\
	echo "libcrypto.so.1.0.0";\
	echo "libfcgi.so.0";\
	echo "libjson-c.so.2";\
	echo "libubox.so";\
	echo "libnvram_ext.so";\
	echo "libubus.so";\
	echo "libuci.so";\
	echo "libuuid.so.1";
endef

define Package/prog-cgi_dlink/config
config PRODUCT_MS1R
	bool "PLR_onlineupgrade"
	depends on PACKAGE_prog-cgi_dlink
	default n
	help
	  onlineupgrade for PLR&PLW.

config IN_WIZARD_UPGRADE
	bool "In_wizard_upgrade"
	depends on PACKAGE_prog-cgi_dlink
	default n
	help
	  In wizard upgrade
endef


# Uncomment portion below for Kamikaze and delete DESCRIPTION variable above
define Package/prog-cgi_dlink/description
	prog-cgi Daemon
endef


# Specify what needs to be done to prepare for building the package.
# In our case, we need to copy the source files to the build directory.
# This is NOT the default. The default uses the PKG_SOURCE_URL and the
# PKG_SOURCE which is not defined here to download the source from the web.
# In order to just build a simple program that we have just written, it is
# much easier to do it this way.

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

TARGET_CFLAGS += \
	-I$(LINUX_DIR)/include/generated -I$(STAGING_DIR)/usr/include/ -I. -I./ixml -I./ixml/xmldb -Wall -g -DDEBUG -D_UCI_
#UMSW	= -DUSER_MANAGEMENT_SUPPORT  -DMW_STDIO 

TARGET_CFLAGS += -Wall -fno-strict-aliasing -DWEBS -D__XML_FORMAT__ -DNO_BALLOC -DUEMF -DOS="LINUX" -DLINUX $(UMSW) $(DASW) $(SSLSW) $(IFMODSW)

TARGET_CFLAGS += -I./

ifeq ("$(CONFIG_ARCH_64BIT)", "y")
	TARGET_CFLAGS += -DCONFIG_ARCH_64BIT
endif

ifeq ("$(CONFIG_PRODUCT_MS1R)","y")
TARGET_CFLAGS  += -D_PLR_SUPPORT_
endif

TARGET_CFLAGS  += -D CONFIG_CUSTOM_PRODUCT="\\\"$(CONFIG_CUSTOM_PRODUCT)\\\"" 
TARGET_CFLAGS  += -D CONFIG_FACTORY_MTD_NAME="\\\"$(CONFIG_FACTORY_MTD_NAME)\\\"" 

ifeq ("$(CONFIG_PACKAGE_EasyMeshDaemon)", "y")
TARGET_CFLAGS  += -DSUPPORT_DLINK_EASYMESH
endif

ifeq ($(CONFIG_PACKAGE_imgcrypt), y)
TARGET_CFLAGS += -D__SUPPORT_IMG_CRYPT__
endif

ifeq ($(CONFIG_PACKAGE_fota), y)
TARGET_CFLAGS += -DCONFIG_FOTA
endif

ifeq ("$(CONFIG_TARGET_FLASH_SIZE_32M)", "y")
	TARGET_CFLAGS += -DCONFIG_TARGET_FLASH_SIZE_32M
endif

#ifeq ("$(CONFIG_PACKAGE_mydlink)", "y")
	TARGET_CFLAGS += -DCONFIG_MYDLINK_SUPPORT
#endif

ifeq ("$(CONFIG_MYDLINK_REMOTE)", "y")
	TARGET_CFLAGS += -DCONFIG_MYDLINK_REMOTE_SUPPORT
endif

ifeq ("$(CONFIG_IN_WIZARD_UPGRADE)", "y")
	TARGET_CFLAGS += -DIN_WIZARD_UPGRADE_SUPPORT
endif

ifeq ($(CONFIG_CUSTOM_PRODUCT), "DIR-X3260")
	TARGET_CFLAGS += -D_PRODUCT_DIR_X3260_
	TARGET_CFLAGS += -D_SUPPORT_WLAN_BW_160M_
	TARGET_CFLAGS += -D_SUPPORT_WLAN_LED_
endif
ifeq ($(CONFIG_CUSTOM_PRODUCT), "COVR-X1860")
	TARGET_CFLAGS += -D_PRODUCT_COVR_X1860_
endif
ifeq ($(CONFIG_CUSTOM_PRODUCT), "DIR-X1860")
	TARGET_CFLAGS += -D_PRODUCT_DIR_X1860_
	TARGET_CFLAGS += -D_SUPPORT_WLAN_LED_
endif

MAKE_FLAGS += \
	CFLAGS="$(TARGET_CFLAGS)"

TARGET_CPPFLAGS := -I$(LINUX_DIR)/include \
	-I$(STAGING_DIR)/usr/include/ \

# We do not need to define Build/Configure or Build/Compile directives
# The defaults are appropriate for compiling a simple program such as this one
# Specify where and how to install the program. Since we only have one file,
# the helloworld executable, install it by copying it to the /bin directory on
# the router. The $(1) variable represents the root directory on the router running
# OpenWrt. The $(INSTALL_DIR) variable contains a command to prepare the install
# directory if it does not already exist. Likewise $(INSTALL_BIN) contains the
# command to copy the binary file from its current location (in our case the build
# directory) to the install directory.
HNAP1_DIR:=www_dlink/web/HNAP1/
define Package/prog-cgi_dlink/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) ./files/net_check.sh $(1)/usr/sbin
	$(INSTALL_DIR) $(1)/lib/netifd/proto
	$(INSTALL_BIN) ./files/llOnly.sh $(1)/lib/netifd/proto
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/prog.cgi $(1)/usr/sbin
	#$(INSTALL_BIN) $(PKG_BUILD_DIR)/upload_settings.cgi $(1)/usr/sbin
	#$(INSTALL_BIN) $(PKG_BUILD_DIR)/upload_firmware.cgi $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/fwupload.cgi $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/seama.cgi $(1)/usr/sbin
#ifeq ("$(CONFIG_PACKAGE_mydlink)", "y")
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/myinfo.cgi $(1)/usr/sbin
#endif	
	$(INSTALL_DIR) $(1)/etc
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/firmwaredate $(1)/etc/
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_DATA) ./files/ipv6_ex.config $(1)/etc/config/ipv6_ex
	$(INSTALL_DIR) $(1)/etc/hotplug.d/dhcp6c/
	$(INSTALL_BIN) ./files/staticroutev6.hotplug $(1)/etc/hotplug.d/dhcp6c/30-staticroutev6
	$(INSTALL_DIR) $(1)/sbin/
	$(INSTALL_BIN) ./files/restart_phy_for_lan_port $(1)/sbin
endef


# This line executes the necessary commands to compile our program.
# The above define directives specify all the information needed, but this
# line calls BuildPackage which in turn actually uses this information to
# build a package.


$(eval $(call BuildPackage,prog-cgi_dlink))

