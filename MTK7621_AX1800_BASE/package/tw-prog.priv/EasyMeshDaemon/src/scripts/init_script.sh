#!/bin/bash

if [ $# != 15 -a $# != 16 ]
then
	echo "To create config file bridge interface name, LAN interface name, port number(on which broker will be running), uname, pswd, pswd_file_path, mosquitto_conf_file_path, mosquitto_broker_path, static bridge ip, radio, ssid, passphrase, security, host_username(for mosquitto broker), log_file_path, Backhaul STA interface name(optional) must be passed as arguments to script"
else
        sudo ifconfig $1 down
        sudo brctl delbr $1
        sudo brctl addbr $1
	echo "Creation of bridge interface is successfull..."
        sudo brctl addif $1 $2	
	sudo brctl stp bdg1 on	

	echo "Successfully added LAN interfaces to bridge..."
	sudo ifconfig $1 up
        sudo ifconfig $2 up 	
        sudo ifconfig $1 $9		
		
	echo "Assigned static IP to the bridge interface..."
        IP_FORWARD=`cat /proc/sys/net/ipv4/ip_forward`
        if [ IP_FORWARD != 1 ]
        then
		sudo echo 1 > /proc/sys/net/ipv4/ip_forward
        fi
        ALL_FORWARDING=`cat /proc/sys/net/ipv4/conf/all/forwarding`
        if [ ALL_FORWARDING != 1 ]
        then
                sudo echo 1 > /proc/sys/net/ipv4/conf/all/forwarding
        fi

	dir=$PWD
        echo "Present working directory = $dir"   
		
	config_file="$dir/EasyMeshDaemon_config.txt"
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
	nbhNewConf_bkp_file="$dir/nbHnapNewConfFile.txt.bkp"
	if [ -f $nbhNewConf_bkp_file ]
        then
		cp $nbhNewConf_bkp_file $nbhNewConf_file
	else
		echo "nbHnapNewConfFile.txt.bkp file does not exists"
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
	easyMesh_runTimeData_file="$dir/easyMesh_runTimeData.txt"
	roletype_file="/var/roleTypeFile.txt"
	sbAutoSwitchToRouterConfr_file="/var/sbAutoSwitchChangeToRouterConfirmFile.txt"
	nbMemberChangeRouter_file="/var/nbMemberChangeRouterFile.txt"

	backhaulBSS_setting_file="$dir/backhaulBSS_settingFile.dat"
	touch $backhaulBSS_setting_file
	ControllerMac=$(cat /sys/class/net/$1/address)
	./writeBSS $backhaulBSS_setting_file $ControllerMac ${10} ${11} ${12} ${13}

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

	touch $easyMesh_runTimeData_file
	touch $roletype_file
	touch $sbAutoSwitchToRouterConfr_file
	touch $nbMemberChangeRouter_file
	
	echo "bridge-interface-name :$1" > $config_file
	echo "backhaul-sta-interface-name :${16}" >> $config_file
	echo "port-number :$3" >> $config_file	
	echo "user-name :$4" >> $config_file
	echo "user-password :$5" >> $config_file
	echo "config-file-path :$config_file" >> $config_file
	echo "$4:$5" > $6
        echo "password-file-path :$6" >> $config_file

	echo "user ${14}" > $7
	echo "port $3" >> $7
	echo "allow_anonymous false" >> $7
	echo "password_file $6" >> $7

	echo "mosquitto-config-file-path :$7" >> $config_file
	echo "mosquitto-broker-file-path : $8" >> $config_file	
	echo "backhaulBSS_setting_file_path :$backhaulBSS_setting_file" >>$config_file

	echo "file_nb_hnap_new_config :$nbhNewConf_file" >> $config_file
	echo "file_nb_hnap_reset_ap_cmd :$nbhRstApCmd_file" >> $config_file
	echo "file_nb_hnap_remote_cmd :$nbhRmtCmd_file" >> $config_file
	echo "file_nbFm_hnap_get_fw_status :$nbFmGetFirmwareStatus_file" >> $config_file
        echo "file_nbFm_hnap_start_fw_dwnld_cmd :$nbFmStartFirmwareDownload_file" >> $config_file
        echo "file_nbFm_hnap_polling_fw_dwnld_cmd :$nbFmPollingFirmwareDownload_file" >> $config_file
        echo "file_nbFm_hnap_get_fw_validate :$nbFmGetFirmwareValidation_file" >> $config_file
	echo "file_sbFm_hnap_get_fw_status :$sbFmGetFirmwareStatus_file" >> $config_file
        echo "file_sbFm_hnap_start_fw_dwnld_cmd :$sbFmStartFirmwareDownload_file" >> $config_file
        echo "file_sbFm_hnap_polling_fw_dwnld_cmd :$sbFmPollingFirmwareDownload_file" >> $config_file
        echo "file_sbFm_hnap_get_fw_validate_cmd :$sbFmGetFirmwareValidation_file" >> $config_file


	echo "file_role_type :$roletype_file" >> $config_file
	echo "file_sb_hnap_new_config :$sbhNewConf_file" >> $config_file
	
	echo "file_sb_hnap_reset_ap :$sbhRstAp_file" >> $config_file
	echo "file_sb_hnap_remote_manage :$sbhRmtMng_file" >> $config_file
	echo "file_sb_auto_switch_to_router_confirmation :$sbAutoSwitchToRouterConfr_file" >> $config_file
	echo "file_nb_member_change_router :$nbMemberChangeRouter_file" >> $config_file
	echo "file_nbMf_hnap_get_fw_status :$nbMfGetFirmwareStatus_file" >> $config_file
        echo "file_nbMf_hnap_start_fw_dwnld_cmd :$nbMfStartFirmwareDownload_file" >> $config_file
        echo "file_nbMf_hnap_polling_fw_dwnld_cmd :$nbMfPollingFirmwareDownload_file" >> $config_file
        echo "file_nbMf_hnap_get_fw_validate :$nbMfGetFirmwareValidation_file" >> $config_file
	echo "file_sbMf_hnap_get_fw_status :$sbMfGetFirmwareStatus_file" >> $config_file
        echo "file_sbMf_hnap_start_fw_dwnld_cmd :$sbMfStartFirmwareDownload_file" >> $config_file
        echo "file_sbMf_hnap_polling_fw_dwnld_cmd :$sbMfPollingFirmwareDownload_file" >> $config_file
        echo "file_sbMf_hnap_get_fw_validate_cmd :$sbMfGetFirmwareValidation_file" >> $config_file

	echo "file_easyMesh_runTimeData :$easyMesh_runTimeData_file" >> $config_file
	echo "log_status_file_path : ${15}" >> $config_file
	echo "Creation of config file \"EasyMeshDaemon_config.txt\" done..."

fi
exit 0

