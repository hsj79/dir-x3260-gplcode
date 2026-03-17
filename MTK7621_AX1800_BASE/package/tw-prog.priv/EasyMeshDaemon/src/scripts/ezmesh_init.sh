#!/bin/bash

if [ ${#} != 15 ] && [ ${#} != 16 ]; then
	echo "To create config file bridge interface name, LAN interface name, port number(on which broker will be running), uname, pswd, pswd_file_path, mosquitto_conf_file_path, mosquitto_broker_path, static bridge ip, radio, ssid, passphrase, security, host_username(for mosquitto broker), log_file_path, Backhaul STA interface name(optional) must be passed as arguments to script"
else
	dir=/tmp/AgentMonitorDir
	echo "Present working directory = $dir"

	config_file="/tmp/ezmesh.config"
	sbhNewConf_file="$dir/sbHnapNewConfFile.txt"
	sbMfGetFirmwareStatus_file="$dir/sbMfGetFirmwareStatus.txt"
	sbFmGetFirmwareStatus_file="$dir/sbFmGetFirmwareStatus.txt"
	sbMfStartFirmwareDownload_file="$dir/sbMfStartFirmwareDownload.txt"
	sbFmStartFirmwareDownload_file="$dir/sbFmStartFirmwareDownload.txt"
	sbMfPollingFirmwareDownload_file="$dir/sbMfPollingFirmwareDownload.txt"
	sbFmPollingFirmwareDownload_file="$dir/sbFmPollingFirmwareDownload.txt"
	sbMfGetFirmwareValidation_file="$dir/sbMfGetFirmwareValidation.txt"
	sbFmGetFirmwareValidation_file="$dir/sbFmGetFirmwareValidation.txt"
	sbhRstAp_file="$dir/sbHnapResetApFile.txt"
	sbhRmtMng_file="$dir/sbHnapRemoteMngFile.txt"
	nbhNewConf_file="$dir/nbHnapNewConfFile.txt"
	nbhNewConf_bkp_file="/etc/nbHnapNewConfFile.txt"
	if [ -f $nbhNewConf_bkp_file ]; then
		cp ${nbhNewConf_bkp_file} ${nbhNewConf_file}
	else
		echo "${nbhNewConf_bkp_file} file does not exists"
	fi
	nbFmGetFirmwareStatus_file="$dir/nbFmGetFirmwareStatus.txt"
	nbMfGetFirmwareStatus_file="$dir/nbMfGetFirmwareStatus.txt"
	nbFmStartFirmwareDownload_file="$dir/nbFmStartFirmwareDownload.txt"
	nbMfStartFirmwareDownload_file="$dir/nbMfStartFirmwareDownload.txt"
	nbFmPollingFirmwareDownload_file="$dir/nbFmPollingFirmwareDownload.txt"
	nbMfPollingFirmwareDownload_file="$dir/nbMfPollingFirmwareDownload.txt"
	nbFmGetFirmwareValidation_file="$dir/nbFmGetFirmwareValidation.txt"
	nbMfGetFirmwareValidation_file="$dir/nbMfGetFirmwareValidation.txt"
	nbhRstApCmd_file="$dir/nbHnapResetApCmdFile.txt"
	nbhRmtCmd_file="$dir/nbHnapRemoteCmdFile.txt"
	roletype_file="$dir/roleTypeFile.txt"
	sbAutoSwitchToRouterConfr_file="$dir/sbAutoSwitchChangeToRouterConfirmFile.txt"
	nbMemberChangeRouter_file="$dir/nbMemberChangeRouterFile.txt"
	backhaulBSS_setting_file="$dir/backhaulBSS_settingFile.dat"
	touch $backhaulBSS_setting_file
	ControllerMac=$(cat "/sys/class/net/${1}/address")
	writeBSS $backhaulBSS_setting_file "${ControllerMac} ${10} ${11} ${12} ${13}"

	touch $config_file
	touch $sbhNewConf_file
	touch $sbhRstAp_file
	touch $sbhRmtMng_file
	touch $sbMfGetFirmwareStatus_file
	touch $sbFmGetFirmwareStatus_file
	touch $sbMfStartFirmwareDownload_file
	touch $sbFmStartFirmwareDownload_file
	touch $sbMfPollingFirmwareDownload_file
	touch $sbFmPollingFirmwareDownload_file
	touch $sbMfGetFirmwareValidation_file
	touch $sbFmGetFirmwareValidation_file
	touch $nbhRstApCmd_file
	touch $nbhRmtCmd_file
	touch $nbFmGetFirmwareStatus_file
	touch $nbMfGetFirmwareStatus_file
	touch $nbFmStartFirmwareDownload_file
	touch $nbMfStartFirmwareDownload_file
	touch $nbFmPollingFirmwareDownload_file
	touch $nbMfPollingFirmwareDownload_file
	touch $nbFmGetFirmwareValidation_file
	touch $nbMfGetFirmwareValidation_file
	touch $roletype_file
	touch $sbAutoSwitchToRouterConfr_file
	touch $nbMemberChangeRouter_file

	{
		echo "user ${14}"
		echo "port $3"
		echo "allow_anonymous false"
		echo "password_file $6"
	} >"${7}"

	echo "$4:$5" >"$6"

	{
		echo "bridge-interface-name :$1"
		echo "backhaul-sta-interface-name :${16}"
		echo "port-number :$3"
		echo "user-name :$4"
		echo "user-password :$5"
		echo "config-file-path :$config_file"
		echo "password-file-path :$6"
		echo "mosquitto-config-file-path :$7"
		echo "mosquitto-broker-file-path :$8"
		echo "backhaulBSS_setting_file_path :$backhaulBSS_setting_file"
		echo "file_nb_hnap_new_config :$nbhNewConf_file"
		echo "file_nb_hnap_reset_ap_cmd :$nbhRstApCmd_file"
		echo "file_nb_hnap_remote_cmd :$nbhRmtCmd_file"
		echo "file_nbFm_hnap_get_fw_status :$nbFmGetFirmwareStatus_file"
		echo "file_nbFm_hnap_start_fw_dwnld_cmd :$nbFmStartFirmwareDownload_file"
		echo "file_nbFm_hnap_polling_fw_dwnld_cmd :$nbFmPollingFirmwareDownload_file"
		echo "file_nbFm_hnap_get_fw_validate :$nbFmGetFirmwareValidation_file"
		echo "file_sbFm_hnap_get_fw_status :$sbFmGetFirmwareStatus_file"
		echo "file_sbFm_hnap_start_fw_dwnld_cmd :$sbFmStartFirmwareDownload_file"
		echo "file_sbFm_hnap_polling_fw_dwnld_cmd :$sbFmPollingFirmwareDownload_file"
		echo "file_sbFm_hnap_get_fw_validate_cmd :$sbFmGetFirmwareValidation_file"
		echo "file_role_type :$roletype_file"
		echo "file_sb_hnap_new_config :$sbhNewConf_file"
		echo "file_sb_hnap_reset_ap :$sbhRstAp_file"
		echo "file_sb_hnap_remote_manage :$sbhRmtMng_file"
		echo "file_sb_auto_switch_to_router_confirmation :$sbAutoSwitchToRouterConfr_file"
		echo "file_nb_member_change_router :$nbMemberChangeRouter_file"
		echo "file_nbMf_hnap_get_fw_status :$nbMfGetFirmwareStatus_file"
		echo "file_nbMf_hnap_start_fw_dwnld_cmd :$nbMfStartFirmwareDownload_file"
		echo "file_nbMf_hnap_polling_fw_dwnld_cmd :$nbMfPollingFirmwareDownload_file"
		echo "file_nbMf_hnap_get_fw_validate :$nbMfGetFirmwareValidation_file"
		echo "file_sbMf_hnap_get_fw_status :$sbMfGetFirmwareStatus_file"
		echo "file_sbMf_hnap_start_fw_dwnld_cmd :$sbMfStartFirmwareDownload_file"
		echo "file_sbMf_hnap_polling_fw_dwnld_cmd :$sbMfPollingFirmwareDownload_file"
		echo "file_sbMf_hnap_get_fw_validate_cmd :$sbMfGetFirmwareValidation_file"
		echo "log_status_file_path :${15}"
	} >$config_file

	echo "Creation of config file \"EasyMeshDaemon_config.txt\" done..."

fi
exit 0
