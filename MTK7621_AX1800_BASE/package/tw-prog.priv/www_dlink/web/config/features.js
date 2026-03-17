/* gitbranch:special/DIR-X3260_1.00a $ Revision:1647326 $ Date:2021-03-19_11:37:53 $ */
//common
function CommonDeviceInfo() {
	this.featuresvn = "special/DIR-X3260_1.00a 1647326 2021-03-19_11:37:53";
	
	//Router Mode
	this.featureDLNA = false;
	this.featureSmartConnect = false;
	this.featureMyDLink = true;
	this.featureCovrWIFI = false;  //for covr wifi, featureSmartConnect & featureCovrWIFI can't be true at the same time
	this.featureVlanAdvanced = false;
	this.featureWan2 = false;
	this.etisalatOption = false;
	this.threeGFailover = false;
	this.featureLanPort = 4;
	this.featureMultiFirmware = false;
	this.featureRunningWizardNoCloseBtn = false;
	this.featureMcAfee = false;
	this.featureCloseVLANWireless = false;
	this.featureCloseWPSPIN = false;
	this.featureCloseAdminHTTPS = false;
	this.featureSingleUpdateForMultiFirmware = false;
	this.featureAlwaysOnWanWizard = false;
	this.hide2ForceInternetOnlyAccess = false;
	this.featureOperationMode_APnamedBridge = false;
	this.featureEnableOnlineUpgrade = false;
	this.featureVLANVID0Support = false;
	this.no10mbpsWAN = false; // Network WANPortSpeed10Mbps
	this.featureWANSpeed2point5 = false;
	this.featureWANSpeed5 = false;
	this.featureWANSpeed10 = false;
	this.featureSwitchNameOfWiFiSONEnabled = "Mesh";
	this.featureIdenticalVID = false;
	this.checkWirelessStatus = true;
	this.featureWirelessSchedule = false;
	this.featureInboundFilter = false;
	this.featureScheduleRuleSlotInterval = 60;
	this.featureWizardDFSDefaultByCountry = false;
	this.feature5GHzNonAutoBandwidthByCountry = false;
	this.featureSCChannelWidthOptShowByCountry = false;
	this.featureChannelWidthByCountry = false;
	this.featureLegacyExtender = false;
	this.featureFivePortRange = false;
	this.feature6in4Enable = false;
	this.feature6to4Enable = false;
	this.featureIPv4AsService = false;
	this.featureDisableDlinkDDNS = false;
	this.featureEnableRouterModeCloud = false;
	this.featureCovrWizardOpMode = false;
	this.featureSameDomain = false;
	this.featureAPCNewDefaultSecurity = false;
	this.featureWebSiteFilter = true;
	
	// extender mode
	this.scheduleAndWiFi_ea = false;
	this.featureWizardWPS_ea = false;
	this.featureCloseWizExtendedWifi_ea = false;

	// countdown
	this.okcount = 3;
	this.rebootcount = 80;
	this.internetCountdown = 25;
	this.internetCountdown_IPv6 = 30;  //add
	this.internetCountdown_VLAN = 25;  //add
	this.wifiInterfaceCountdown = 25;
	this.timeCountdown = 25;  //add
	this.usbSharingCountdown = 25;  //add
	this.systemCountdown = 80;
	this.operationModeCountdown = 140;
	this.wizardCountdown = 25;
	this.extenderCountdown = 15;
	this.extenderCountdown_repeater = 80;
	this.extenderNetworkCountdown = 25;

	// not use
	this.adminCountdown = 25;
	this.wizardcount = 40;
	this.scheuldeCountdown = 25;
	this.featureVPN = false;
	this.helpVer = "";
	this.bridgeMode = false;
	this.featureCloseWizExtendedWifi_e=false;
	this.featureWizardWPS_e=false;
	this.featureSmartConnect_e = false;
	this.featureCloseChannelWidth = false;
	this.featureCgiMethodGET = false;



	// this.featureUserDevice = false; HNAP_SetUsersSettings
	// this.featurePPPoEValid = false; HNAP_SetTriggerPPPoEValidate
	// this.featureAutoRebootCfg = true; HNAP_SetScheduleReboot
	// this.featureLEDControl = false; HNAP_SetLEDStatus
	// this.featureSystemLog = false; HNAP_SysLog
	// this.featureExtender = false; HNAP_SetMeshSettings
	// this.featureCloseCaptcha = false; HNAP_GetCAPTCHASettings
	// this.featureAddHNAP1Cgi = false; remove
	// this.featureEnableLinkAggregation = false; HNAP_SetLinkAggregationSettings
	// this.featureIpv6HtmlLegacyWanStatus = true; remove
	// this.featureWPS = false; HNAP_SetWPSSettings
	// this.featureWizardHNAPChannelWidth = 1; remove
	// this.featureIntelWireless = false; remove
	// this.wlanRadioWMMEnable = false; remove
	// this.feature_WirelessAp_WPS = false; HNAP_SetWPSSettings
	// this.featureBitMapSchedule = false; HNAP_SetScheduleBitmapSettings
	// this.featureInternetVlan = false; HNAP_SetVLANSettings
	// this.featureQoSMgmtType = false; always false
	// this.featureQoSSpeed = true; always true
	// this.featureQosManageByApp = false; always false
	// this.featureSpeedTest = false; HNAP_SetTriggerWANBW
	// this.featureQuickVPN = true; HNAP_SetQuickVPNSettings
	// this.featureQuickVPNProfile = false; HNAP_SetQuickVPNSettings
	// this.featureServiceProvider = false; remove
	// this.featureVLANwizard = false; remove
	// this.featureRequireLevel = false; remove
	// this.featureAutoUpgrade = false; remove
	// this.featureUPNPAV = true; HNAP_GetDLNA
	// this.featureUsbPort = false; HNAP_GetUSBDevice
	// this.featureFTPServer = false; HNAP_GetFTPSettings
	// this.parentalControl_e = false; remove
	// this.scheduleAndWiFi_e = false; remove
	// this.featureTraffic = false; HNAP_GetInterfaceStatisticsHistory
	// this.featureSingleUpdateForSimpleFirmware = false; remove
	// this.featureSharePort = false;  //true SharePort, false: USB Sharing, remove
	// this.supportUSB30Settings = false; remove
	// this.featureTimeMachine = false; remove
	// this.featureUserPasswordValidation = false; remove
	// this.featureWizardWanLinkDownButton = false; remove
	// this.featureSecurityOption = false; remove
	// this.featureCgiAuth = false; remove
	// this.featureDefaultPwd = false; remove
	// this.featureVlanidOnlyOne = false; remove
	// this.parentalControlV2 = false; HNAP_GetParentalControlv2Settings
	// this.featureMeshExtenderTopology = false; HNAP_SetMeshSettings
	// this.featureSuperMeshSwitch = false; HNAP_SetMeshSettings
	// this.featureOperationMode = false; HNAP_GetOperationMode
	// this.TR069 = false; HNAP_GetTR069Settings
	// this.featureWEP = true;  //for wireless security mode, remove
	// this.feature2nd5GHz = false;  //for 2nd 5GHz wireless, HNAP_Support2nd5GHz
	// this.featureWizardWPA2WPA3 = false; remove
	// this.parentalControl_ea = false; remove
	// this.feature5GBW160MHz = false; remove
	// this.feature8080MHz = false; remove
	// this.featureEXTSSIDCheckBox_ea = false; EXTSSIDCheckBox
	// this.featureNewTime = false; TZLocation
}