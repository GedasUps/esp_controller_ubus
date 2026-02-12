include $(TOPDIR)/rules.mk

PKG_NAME:=esp_controller
PKG_VERSION:=1.0
PKG_RELEASE:=1
PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)

include $(INCLUDE_DIR)/package.mk

define Package/esp_controller
	DEPENDS:=+libubus +libubox +libblobmsg-json +libserialport +cJSON
	SECTION:=utils
	CATEGORY:=Utilities
	TITLE:=esp_controller
endef

define Package/esp_controller/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/controller $(1)/usr/bin/controller
endef

$(eval $(call BuildPackage,esp_controller))
