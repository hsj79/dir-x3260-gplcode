#############################################
# OpenWrt Makefile for helloworld program
#
#
# Most of the variables used here are defined in
# the include directives below. We just need to
# specify a basic description of the package,
# where to build our program, where to find
# the source files, and where to install the
# compiled program on the router.
#
# Be very careful of spacing in this file.
# Indents should be tabs, not spaces, and
# there should be no trailing whitespace in
# lines that are not commented.
#
##############################################

include $(TOPDIR)/rules.mk
#include $(INCLUDE_DIR)/kernel.mk

# Name and release number of this package

PKG_NAME:=ethmon
PKG_RELEASE:=1


# This specifies the directory where we��re going to build the program.
# The root build directory, $(BUILD_DIR), is by default the build_mipsel
# directory in your OpenWrt SDK directory

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk



# Specify package information for this program.
# The variables defined here should be self explanatory.
# If you are running Kamikaze, delete the DESCRIPTION
# variable below and uncomment the Kamikaze define
# directive for the description below

define Package/ethmon
        SECTION:=TW Prog Priv
        CATEGORY:=TW Prog Priv
	TITLE:=ethmon
endef

# Uncomment portion below for Kamikaze and delete DESCRIPTION variable above
define Package/ethmon/description
	Station Detect Tools
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
endef

define Build/Compile
endef

define Package/ethmon/install
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/ethmon.init $(1)/etc/init.d/ethmon
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) ./files/ethmon-daemon.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/ethmon-work.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/domain-check.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/wannet-check.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/ethmon-bridge.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/ethmon-repeater.sh $(1)/usr/sbin/
	$(INSTALL_DIR) $(1)/etc/hotplug.d/switch
	$(INSTALL_BIN) ./files/wan_switch.hotplug $(1)/etc/hotplug.d/switch/15-wan_switch
	$(INSTALL_DIR) $(1)/etc/hotplug.d/iface
#	$(INSTALL_BIN) ./files/wifi_restart.hotplug $(1)/etc/hotplug.d/iface/35-wifi_restart
endef

$(eval $(call BuildPackage,ethmon))
