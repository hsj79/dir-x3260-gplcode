
$(document).ready( function() {
   var str=location.href; //取得整个地址栏
   var start=str.lastIndexOf("/");
   var page="";
   if(start>-1)
   {
  	 page=str.substring(start+1,str.length+1);
   }
   switch(page)
   {
   case "DhcpServer.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#lidhcpsever').addClass("submenucurent");
   break;
   
   case "AdvMacBindIp.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#liipbandmac').addClass("submenucurent");
   break;  
  
   case "Upnp.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#liupnp').addClass("submenucurent");
   break;   
  
   case "Staticroute.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#listaticrouter').addClass("submenucurent");
   break;    
 
   case "Ddns.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#liddns').addClass("submenucurent");
   break; 
   
   case "WorkMode.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#liworkmode').addClass("submenucurent");
   break;

  case "GreenPlugin.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#ligreenplugin').addClass("submenucurent");
   break;
/*   
   case "Elink.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#lielink').addClass("submenucurent");
   break;

   case "TR069.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#litr069').addClass("submenucurent");
   break;  
*/   
   case "VLAN.html":
  $('#lang_netWorkSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_netWorkSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#netWorkSetup_menuId').removeClass("hide").addClass("show");
  $('#livlan').addClass("submenucurent");
   break;
 
   case "Advwireless.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liadvwlanset').addClass("submenucurent");
   break;
   /*
   case "AdvWlanAccess.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liwirelesscontrol').addClass("submenucurent");
   break;   
   */
   case "AdvWlanAccess.html":
  $('#lang_securitySetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_securitySetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#securitySetUp_menuId').removeClass("hide").addClass("show");
  $('#liwirelesscontrol').addClass("submenucurent");
   break; 

   case "Guestwireless.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liguestwlansetup').addClass("submenucurent");
   break;   
   
   case "WiFiTimer.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liwifitimer').addClass("submenucurent");
   break;   
   
   case "WPS.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liwps').addClass("submenucurent");
   break; 
   
   case "Wifiunity.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liwifiunity').addClass("submenucurent");
   break; 

  case "FrequencyPriority.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#lifrequencypriority').addClass("submenucurent");
   break; 

  case "Repeater.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#lirepeater').addClass("submenucurent");
   break; 
/* 
 case "aWiFi.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liawifi').addClass("submenucurent");
   break;
 */  
   case "WirelessRoaming.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liwirelessroaming').addClass("submenucurent");
   break;
/*   
  case "SharePortSetup.html":
  $('#lang_usbSetUp').removeClass("leftmenuh3").addClass("menucurent");
  break;
*/
   case "WhiteList.html":
  $('#lang_wirelessSetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_wirelessSetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#wirelessSetUp_menuId').removeClass("hide").addClass("show");
  $('#liwhite').addClass("submenucurent");
   break;
   
 case "Firewall.html":
  $('#lang_securitySetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_securitySetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#securitySetUp_menuId').removeClass("hide").addClass("show");
  $('#lifirewall').addClass("submenucurent");
   break;    
  
   case "Dmz.html":
  $('#lang_securitySetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_securitySetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#securitySetUp_menuId').removeClass("hide").addClass("show");
  $('#lidmz').addClass("submenucurent");
   break;  
 
   case "PortForward.html":
  $('#lang_securitySetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_securitySetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#securitySetUp_menuId').removeClass("hide").addClass("show");
  $('#liportforward').addClass("submenucurent");
   break;   
 
   case "MacFilter.html":
  $('#lang_securitySetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_securitySetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#securitySetUp_menuId').removeClass("hide").addClass("show");
  $('#liipfilter').addClass("submenucurent");
   break;    
 
  case "MacAuthen.html":
  $('#lang_securitySetUp').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_securitySetUp').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#securitySetUp_menuId').removeClass("hide").addClass("show");
  $('#limacauthen').addClass("submenucurent");
   break; 
 
   case "SNTP.html":
  $('#lang_systemSetup').removeClass("leftmenuh3").addClass("menucurent");
   $('#ic_systemSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#systemSetup_menuId').removeClass("hide").addClass("show");
  $('#litime').addClass("submenucurent");
   break;     
 
   case "account.html":
  $('#lang_systemSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_systemSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#systemSetup_menuId').removeClass("hide").addClass("show");
  $('#liaccount').addClass("submenucurent");
   break;  
 
   case "Backup.html":
  $('#lang_systemSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_systemSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#systemSetup_menuId').removeClass("hide").addClass("show");
  $('#libackup').addClass("submenucurent");
   break;  
 /*  
   case "ApClone.html":
  $('#lang_systemSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_systemSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#systemSetup_menuId').removeClass("hide").addClass("show");
  $('#liapclone').addClass("submenucurent");
   break;  
*/   
   case "FirmwareUpdate.html":
  $('#lang_systemSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_systemSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#systemSetup_menuId').removeClass("hide").addClass("show");
  $('#liupgrade').addClass("submenucurent");
   break;  
   
   case "reboot.html":
  $('#lang_systemSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_systemSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#systemSetup_menuId').removeClass("hide").addClass("show");
  $('#lireboot').addClass("submenucurent");
   break;    
 
   case "Diagnosis.html":
  $('#lang_systemSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_systemSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#systemSetup_menuId').removeClass("hide").addClass("show");
  $('#lidiag').addClass("submenucurent");
   break; 
   
   case "RouterInfo.html":
  $('#lang_systemSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_systemSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#systemSetup_menuId').removeClass("hide").addClass("show");
  $('#lirouterinfo').addClass("submenucurent");
   break;   
   
    case "DeviceInfo.html":
  $('#lang_statusSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_statusSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#statusSetup_menuId').removeClass("hide").addClass("show");
  $('#lidevice').addClass("submenucurent");
   break;
   
   case "InternetInfo.html":
  $('#lang_statusSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_statusSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#statusSetup_menuId').removeClass("hide").addClass("show");
  $('#liinternet').addClass("submenucurent");
   break;
   
    case "UserInfo.html":
  $('#lang_statusSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_statusSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#statusSetup_menuId').removeClass("hide").addClass("show");
  $('#liuser').addClass("submenucurent");
   break;
 
   case "WirelessInfo.html":
  $('#lang_statusSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_statusSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#statusSetup_menuId').removeClass("hide").addClass("show");
  $('#liwireless').addClass("submenucurent");
   break;
   
  case "AndlinkInfo.html":
  $('#lang_statusSetup').removeClass("leftmenuh3").addClass("menucurent");
  $('#ic_statusSetup').removeClass("ic-menu_down").addClass("select-ic-menu_up");
  $('#statusSetup_menuId').removeClass("hide").addClass("show");
  $('#liandlink').addClass("submenucurent");
   break;
 }

});


function initialLeftMenu() {
	var work_mode = $.cookie('work_mode');
	if(work_mode == null || work_mode == undefined)
	{
		detectWorkMode();//如果未定义重新检测
	}
	else if( work_mode == "bridge")
	{
		LeftMenuForBridge();
	} 
	else if(work_mode=="repeater")
	{
		LeftMenuForRepeater();
	}
	else
	{
		LeftMenuForRouter();
	}

	if(G_GreenPlugin == 1)
	{
		$("#ligreenplugin").show();//显示绿色上网插件页面
	}
}

//路由模式的下拉菜单
function LeftMenuForRouter()
{
 var a = "<div id='Menu'>";
 a+="<h3 id='lang_netWorkSetup' class='leftmenuh3' onClick='clickLeftMenu(\"netWorkSetup\");' style='margin-top:0px;'><div class='ic-menu_down' id='ic_netWorkSetup'></div><span>"+I18N("j","Commom_Network_Settings")+"</span></h3>";
 a+="<ul id='netWorkSetup_menuId' class='hide'>";
 a+="<li id='lidhcpsever'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"DhcpServer\");' id='lang_dhcpsever'>"+I18N("j","Commom_LAN_Settings")+"</a></li>";
 a+="<li id='liipbandmac'><a   href='javascript:void(0);' onclick='LeftMenuClickOn(\"AdvMacBindIp\");' id='lang_ipbandmac'>"+I18N("j","Commom_IPMAC_Binding")+"</a></li>";
 //a+="<li id='liupnp'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"Upnp\");' id='lang_upnp'>UPnP</a></li>";
 /*a+="<li id='litr069'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"TR069\");' id='lang_tr069'>TR-069</a></li>"; */
 //a+="<li id='listaticrouter'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Staticroute\");' id='lang_staticrouter'>"+I18N("j","Commom_Static_Route")+"</a></li>";
 //a+="<li id='liddns'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"Ddns\");' id='lang_ddns'>"+I18N("j","Commom_DDNS")+"</a></li>";
 a+="<li id='liworkmode'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"WorkMode\");' id='lang_workmode'>"+I18N("j","Commom_Work_Mode")+"</a></li>";
 /*a+="<li id='lielink'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"Elink\");' id='lang_elink'>"+I18N("j","Commom_ELink")+"</a></li>";*/
 //a+="<li id='livlan'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"VLAN\");' id='lang_vlan'>"+I18N("j","Commom_VLAN_Settings")+"</a></li>";
 a+="<li id='ligreenplugin' style='display:none;'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"GreenPlugin\");' id='lang_greenplugin'>"+I18N("j","GreenPluginHtml_Title")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_wirelessSetUp' class='leftmenuh3' onClick='clickLeftMenu(\"wirelessSetUp\");'><div class='ic-menu_down' id='ic_wirelessSetUp'></div><span>"+I18N("j","Commom_Wireless_Settings")+"</span></h3>";
 a+="<ul id='wirelessSetUp_menuId' class='hide'>";
 a+="<li id='liadvwlanset'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"Advwireless\");' id='lang_advwlanset'>"+I18N("j","Commom_Advance_Settings")+"</a></li>";
 //a+="<li id='liwirelesscontrol'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"AdvWlanAccess\");' id='lang_wirelesscontrol'>"+I18N("j","Commom_Wireless_Access_Control")+"</a></li>";
 a+="<li id='liguestwlansetup'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Guestwireless\");' id='lang_guestwlansetup'>"+I18N("j","Commom_Guest_Network")+"</a></li>";
 //a+="<li id='liwifitimer'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WiFiTimer\");' id='lang_wifitimer'>"+I18N("j","WiFiTimer")+"</a></li>";
 a+="<li id='liwps'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WPS\");' id='lang_wps'>"+I18N("j","Commom_WPS")+"</a></li>";
 //a+="<li id='liwifiunity'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Wifiunity\");' id='lang_wifiunity'>"+I18N("j","Commom_Wifi_Unity")+"</a></li>";
 a+="<li id='lifrequencypriority'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"FrequencyPriority\");' id='lang_frequencypriority'>"+I18N("j","Commom_Auto_Priority_Channel_5G")+"</a></li>";
 /*a+="<li id='liawifi'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"aWiFi\");' id='lang_awifi'>"+I18N("j","Commom_aWiFi_Settings")+"</a></li>";*/
 /*a+="<li id='liwhite'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WhiteList\");' id='lang_white'>"+I18N("j","Commom_aWiFi_Whitelist")+"</a></li>";*/
 a+="<li id='liwirelessroaming'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WirelessRoaming\");' id='lang_wirelessroaming'>"+I18N("j","Commom_Wireless_Roaming")+"</a></li>";
 a+="</ul>";
 /*a+="<h3 id='lang_usbSetUp' class='leftmenuh3' onClick='LeftMenuClickOn(\"SharePortSetup\");'><span>"+I18N("j","Commom_USB_Settings")+"</span></h3>";*/
 a+="<h3 id='lang_securitySetUp' class='leftmenuh3' onClick='clickLeftMenu(\"securitySetUp\");'><div class='ic-menu_down' id='ic_securitySetUp'></div><span>"+I18N("j","Commom_Security_Settings")+"</span></h3>";
 a+="<ul id='securitySetUp_menuId' class='hide'>";
 a+="<li id='lifirewall'><a href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Firewall\");' id='lang_firewall'>"+I18N("j","Commom_Firewall")+"</a></li>";
 a+="<li id='lidmz'><a href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Dmz\");' id='lang_dmz'>"+I18N("j","Commom_DMZ_Host")+"</a></li>";
 //a+="<li id='liportforward'><a href='javascript:void(0);'  onclick='LeftMenuClickOn(\"PortForward\");' id='lang_portforward'>"+I18N("j","Commom_Virtual_Server")+"</a></li>";
 //a+="<li id='liipfilter'><a href='javascript:void(0);'  onclick='LeftMenuClickOn(\"MacFilter\");'  id='lang_ipfilter'>"+I18N("j","Commom_IP_Filter")+"</a></li>";
 //a+="<li id='limacauthen'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"MacAuthen\");' id='lang_macauthen'>"+I18N("j","MacAuthen_Title")+"</a></li>";
 a+="<li id='liwirelesscontrol'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"AdvWlanAccess\");' id='lang_wirelesscontrol'>"+I18N("j","Commom_Wireless_Access_Control")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_systemSetup' class='leftmenuh3' onClick='clickLeftMenu(\"systemSetup\");'><div class='ic-menu_down' id='ic_systemSetup'></div><span>"+I18N("j","Commom_System_Management")+"</span></h3>";
 a+="<ul id='systemSetup_menuId' class='hide'>";
 a+="<li id='litime'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"SNTP\");' id='lang_time'>"+I18N("j","Commom_SNTP_Time")+"</a></li>";
 //a+="<li id='libackup'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"Backup\");' id='lang_backup'>"+I18N("j","Commom_Backup_Recovery")+"</a></li>";
 /*a+="<li id='liapclone'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"ApClone\");' id='lang_apclone'>"+I18N("j","Commom_Config_Sync")+"</a></li>";*/
 a+="<li id='liaccount'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"account\");' id='lang_account'>"+I18N("j","Commom_Modify_Login_Password")+"</a></li>";
 a+="<li id='liupgrade'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"FirmwareUpdate\");' id='lang_upgrade'>"+I18N("j","Commom_Firmware_Update")+"</a></li>";
 a+="<li id='lireboot'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"reboot\");' id='lang_reboot'>"+I18N("j","Commom_Reboot_Factory_Reset")+"</a></li>";
 //a+="<li id='lidiag'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"Diagnosis\");' id='lang_diag'>"+I18N("j","Commom_Log_Diagnosis")+"</a></li>";
 //a+="<li id='lirouterinfo'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"RouterInfo\");' id='lang_routerinfo'>"+I18N("j","Commom_Router_Information")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_statusSetup' class='leftmenuh3' onClick='clickLeftMenu(\"statusSetup\");'><div class='ic-menu_down' id='ic_statusSetup'></div><span>"+I18N("j","Commom_Status_Info")+"</span></h3>";
 a+="<ul id='statusSetup_menuId' class='hide'>";
 a+="<li id='lidevice'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"DeviceInfo\");' id='lang_device'>"+I18N("j","Commom_Status_Device")+"</a></li>";
 a+="<li id='liinternet'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"InternetInfo\");' id='lang_internet'>"+I18N("j","Commom_Status_Internet")+"</a></li>";
 a+="<li id='liuser'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"UserInfo\");' id='lang_user'>"+I18N("j","Commom_Status_User")+"</a></li>";
 a+="<li id='liwireless'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"WirelessInfo\");' id='lang_wireless'>"+I18N("j","Commom_Status_Wireless")+"</a></li>";
 a+="<li id='liandlink'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"AndlinkInfo\");' id='lang_andlink'>"+I18N("j","Commom_Status_Andlink")+"</a></li>";
 a+="</ul></div>";
 document.getElementById("sub_menu_container").innerHTML = a;
}

//桥模式的下拉菜单
function LeftMenuForBridge()
{
 var a = "<div id='Menu'>";
 a+="<h3 id='lang_netWorkSetup' class='leftmenuh3' onClick='clickLeftMenu(\"netWorkSetup\");' style='margin-top:0px;'><div class='ic-menu_down' id='ic_netWorkSetup'></div><span>"+I18N("j","Commom_Network_Settings")+"</span></h3>";
 a+="<ul id='netWorkSetup_menuId' class='hide'>";
 a+="<li id='lidhcpsever'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"DhcpServer\");' id='lang_dhcpsever'>"+I18N("j","Commom_LAN_Settings")+"</a></li>";
 a+="<li id='liworkmode'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"WorkMode\");' id='lang_workmode'>"+I18N("j","Commom_Work_Mode")+"</a></li>";
 /*a+="<li id='lielink'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"Elink\");' id='lang_elink'>"+I18N("j","Commom_ELink")+"</a></li>";*/
/* a+="<li id='litr069'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"TR069\");' id='lang_tr069'>TR-069</a></li>";*/
 //a+="<li id='livlan'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"VLAN\");' id='lang_vlan'>"+I18N("j","Commom_VLAN_Settings")+"</a></li>";
 a+="<li id='ligreenplugin' style='display:none;'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"GreenPlugin\");' id='lang_greenplugin'>"+I18N("j","GreenPluginHtml_Title")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_wirelessSetUp' class='leftmenuh3' onClick='clickLeftMenu(\"wirelessSetUp\");'><div class='ic-menu_down' id='ic_wirelessSetUp'></div><span>"+I18N("j","Commom_Wireless_Settings")+"</span></h3>";
 a+="<ul id='wirelessSetUp_menuId' class='hide'>";
 a+="<li id='liadvwlanset'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"Advwireless\");' id='lang_advwlanset'>"+I18N("j","Commom_Advance_Settings")+"</a></li>";
 //a+="<li id='liwirelesscontrol'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"AdvWlanAccess\");' id='lang_wirelesscontrol'>"+I18N("j","Commom_Wireless_Access_Control")+"</a></li>";
 a+="<li id='liguestwlansetup'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Guestwireless\");' id='lang_guestwlansetup'>"+I18N("j","Commom_Guest_Network")+"</a></li>";
 //a+="<li id='liwifitimer'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WiFiTimer\");' id='lang_wifitimer'>"+I18N("j","WiFiTimer")+"</a></li>";
 a+="<li id='liwps'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WPS\");' id='lang_wps'>"+I18N("j","Commom_WPS")+"</a></li>";
 //a+="<li id='liwifiunity'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Wifiunity\");' id='lang_wifiunity'>"+I18N("j","Commom_Wifi_Unity")+"</a></li>";
 a+="<li id='lifrequencypriority'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"FrequencyPriority\");' id='lang_frequencypriority'>"+I18N("j","Commom_Auto_Priority_Channel_5G")+"</a></li>";
 a+="<li id='liwirelessroaming'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WirelessRoaming\");' id='lang_wirelessroaming'>"+I18N("j","Commom_Wireless_Roaming")+"</a></li>";
 a+="</ul>";
 /*a+="<h3 id='lang_usbSetUp' class='leftmenuh3' onClick='LeftMenuClickOn(\"SharePortSetup\");'><span>"+I18N("j","Commom_USB_Settings")+"</span></h3>";*/
 a+="<h3 id='lang_securitySetUp' class='leftmenuh3' onClick='clickLeftMenu(\"securitySetUp\");'><div class='ic-menu_down' id='ic_securitySetUp'></div><span>"+I18N("j","Commom_Security_Settings")+"</span></h3>";
 a+="<ul id='securitySetUp_menuId' class='hide'>";
 //a+="<li id='limacauthen'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"MacAuthen\");' id='lang_macauthen'>"+I18N("j","MacAuthen_Title")+"</a></li>";
 a+="<li id='liwirelesscontrol'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"AdvWlanAccess\");' id='lang_wirelesscontrol'>"+I18N("j","Commom_Wireless_Access_Control")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_systemSetup' class='leftmenuh3' onClick='clickLeftMenu(\"systemSetup\");'><div class='ic-menu_down' id='ic_systemSetup'></div><span>"+I18N("j","Commom_System_Management")+"</span></h3>";
 a+="<ul id='systemSetup_menuId' class='hide'>";
 a+="<li id='litime'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"SNTP\");' id='lang_time'>"+I18N("j","Commom_SNTP_Time")+"</a></li>";
 //a+="<li id='libackup'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"Backup\");' id='lang_backup'>"+I18N("j","Commom_Backup_Recovery")+"</a></li>";
 /*a+="<li id='liapclone'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"ApClone\");' id='lang_apclone'>"+I18N("j","Commom_Config_Sync")+"</a></li>";*/
 a+="<li id='liaccount'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"account\");' id='lang_account'>"+I18N("j","Commom_Modify_Login_Password")+"</a></li>";
 a+="<li id='liupgrade'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"FirmwareUpdate\");' id='lang_upgrade'>"+I18N("j","Commom_Firmware_Update")+"</a></li>";
 a+="<li id='lireboot'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"reboot\");' id='lang_reboot'>"+I18N("j","Commom_Reboot_Factory_Reset")+"</a></li>";
 //a+="<li id='lidiag'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"Diagnosis\");' id='lang_diag'>"+I18N("j","Commom_Log_Diagnosis")+"</a></li>";
 //a+="<li id='lirouterinfo'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"RouterInfo\");' id='lang_routerinfo'>"+I18N("j","Commom_Router_Information")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_statusSetup' class='leftmenuh3' onClick='clickLeftMenu(\"statusSetup\");'><div class='ic-menu_down' id='ic_statusSetup'></div><span>"+I18N("j","Commom_Status_Info")+"</span></h3>";
 a+="<ul id='statusSetup_menuId' class='hide'>";
 a+="<li id='lidevice'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"DeviceInfo\");' id='lang_device'>"+I18N("j","Commom_Status_Device")+"</a></li>";
 a+="<li id='liinternet'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"InternetInfo\");' id='lang_internet'>"+I18N("j","Commom_Status_Internet")+"</a></li>";
 a+="<li id='liuser'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"UserInfo\");' id='lang_user'>"+I18N("j","Commom_Status_User")+"</a></li>";
 a+="<li id='liwireless'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"WirelessInfo\");' id='lang_wireless'>"+I18N("j","Commom_Status_Wireless")+"</a></li>";
 a+="<li id='liandlink'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"AndlinkInfo\");' id='lang_andlink'>"+I18N("j","Commom_Status_Andlink")+"</a></li>";
 a+="</ul></div>";
 document.getElementById("sub_menu_container").innerHTML = a;
}

function LeftMenuForRepeater()
{
 var a = "<div id='Menu'>";
 a+="<h3 id='lang_netWorkSetup' class='leftmenuh3' onClick='clickLeftMenu(\"netWorkSetup\");' style='margin-top:0px;'><div class='ic-menu_down' id='ic_netWorkSetup'></div><span>"+I18N("j","Commom_Network_Settings")+"</span></h3>";
 a+="<ul id='netWorkSetup_menuId' class='hide'>";
 a+="<li id='lidhcpsever'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"DhcpServer\");' id='lang_dhcpsever'>"+I18N("j","Commom_LAN_Settings")+"</a></li>";
 a+="<li id='liworkmode'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"WorkMode\");' id='lang_workmode'>"+I18N("j","Commom_Work_Mode")+"</a></li>";
 a+="<li id='ligreenplugin' style='display:none;'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"GreenPlugin\");' id='lang_greenplugin'>"+I18N("j","GreenPluginHtml_Title")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_wirelessSetUp' class='leftmenuh3' onClick='clickLeftMenu(\"wirelessSetUp\");'><div class='ic-menu_down' id='ic_wirelessSetUp'></div><span>"+I18N("j","Commom_Wireless_Settings")+"</span></h3>";
 a+="<ul id='wirelessSetUp_menuId' class='hide'>";
 a+="<li id='liadvwlanset'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"Advwireless\");' id='lang_advwlanset'>"+I18N("j","Commom_Advance_Settings")+"</a></li>";
 //a+="<li id='liwirelesscontrol'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"AdvWlanAccess\");' id='lang_wirelesscontrol'>"+I18N("j","Commom_Wireless_Access_Control")+"</a></li>";
/*a+="<li id='liguestwlansetup'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Guestwireless\");' id='lang_guestwlansetup'>"+I18N("j","Commom_Guest_Network")+"</a></li>";*/
 //a+="<li id='liwifitimer'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WiFiTimer\");' id='lang_wifitimer'>"+I18N("j","WiFiTimer")+"</a></li>";
 a+="<li id='lirepeater'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"Repeater\");' id='lang_repeater'>"+I18N("j","Commom_Wireless_Repeater")+"</a></li>";
 a+="<li id='liwirelessroaming'><a  href='javascript:void(0);'  onclick='LeftMenuClickOn(\"WirelessRoaming\");' id='lang_wirelessroaming'>"+I18N("j","Commom_Wireless_Roaming")+"</a></li>";
 a+="</ul>";
 /*a+="<h3 id='lang_usbSetUp' class='leftmenuh3' onClick='LeftMenuClickOn(\"SharePortSetup\");'><span>"+I18N("j","Commom_USB_Settings")+"</span></h3>";*/
 a+="<h3 id='lang_securitySetUp' class='leftmenuh3' onClick='clickLeftMenu(\"securitySetUp\");'><div class='ic-menu_down' id='ic_securitySetUp'></div><span>"+I18N("j","Commom_Security_Settings")+"</span></h3>";
 a+="<ul id='securitySetUp_menuId' class='hide'>";
 //a+="<li id='limacauthen'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"MacAuthen\");' id='lang_macauthen'>"+I18N("j","MacAuthen_Title")+"</a></li>";
 a+="<li id='liwirelesscontrol'><a  href='javascript:void(0);' onclick='LeftMenuClickOn(\"AdvWlanAccess\");' id='lang_wirelesscontrol'>"+I18N("j","Commom_Wireless_Access_Control")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_systemSetup' class='leftmenuh3' onClick='clickLeftMenu(\"systemSetup\");'><div class='ic-menu_down' id='ic_systemSetup'></div><span>"+I18N("j","Commom_System_Management")+"</span></h3>";
 a+="<ul id='systemSetup_menuId' class='hide'>";
 a+="<li id='litime'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"SNTP\");' id='lang_time'>"+I18N("j","Commom_SNTP_Time")+"</a></li>";
 //a+="<li id='libackup'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"Backup\");' id='lang_backup'>"+I18N("j","Commom_Backup_Recovery")+"</a></li>";
 /*a+="<li id='liapclone'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"ApClone\");' id='lang_apclone'>"+I18N("j","Commom_Config_Sync")+"</a></li>";*/
 a+="<li id='liaccount'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"account\");' id='lang_account'>"+I18N("j","Commom_Modify_Login_Password")+"</a></li>";
 a+="<li id='liupgrade'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"FirmwareUpdate\");' id='lang_upgrade'>"+I18N("j","Commom_Firmware_Update")+"</a></li>";
 a+="<li id='lireboot'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"reboot\");' id='lang_reboot'>"+I18N("j","Commom_Reboot_Factory_Reset")+"</a></li>";
 //a+="<li id='lidiag'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"Diagnosis\");' id='lang_diag'>"+I18N("j","Commom_Log_Diagnosis")+"</a></li>";
 //a+="<li id='lirouterinfo'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"RouterInfo\");' id='lang_routerinfo'>"+I18N("j","Commom_Router_Information")+"</a></li>";
 a+="</ul>";
 a+="<h3 id='lang_statusSetup' class='leftmenuh3' onClick='clickLeftMenu(\"statusSetup\");'><div class='ic-menu_down' id='ic_statusSetup'></div><span>"+I18N("j","Commom_Status_Info")+"</span></h3>";
 a+="<ul id='statusSetup_menuId' class='hide'>";
 a+="<li id='lidevice'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"DeviceInfo\");' id='lang_device'>"+I18N("j","Commom_Status_Device")+"</a></li>";
 a+="<li id='liinternet'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"InternetInfo\");' id='lang_internet'>"+I18N("j","Commom_Status_Internet")+"</a></li>";
 a+="<li id='liuser'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"UserInfo\");' id='lang_user'>"+I18N("j","Commom_Status_User")+"</a></li>";
 a+="<li id='liwireless'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"WirelessInfo\");' id='lang_wireless'>"+I18N("j","Commom_Status_Wireless")+"</a></li>";
 a+="<li id='liandlink'><a href='javascript:void(0);' onclick='LeftMenuClickOn(\"AndlinkInfo\");' id='lang_andlink'>"+I18N("j","Commom_Status_Andlink")+"</a></li>";
 a+="</ul></div>";
 document.getElementById("sub_menu_container").innerHTML = a;
}


function LeftMenuClickOn(menu)
{
	if(!confirmExit())
	{
		return false;
	}
	
	self.location.href =menu+".html";	
}



function ClearTable(Node, Num){
		var _num  = Num || 0;
		var Table = document.getElementById(Node);
		var Tr    = Table.getElementsByTagName('tr');
		
		for(var i = Tr.length - 1; i -_num >= 0; i--){
			Table.deleteRow(i);
		}		
	}
function CreateTable(Node,Value){
		var Table = document.getElementById(Node);
		var Tbody = Table.getElementsByTagName('tbody')[0];
		
		if(Tbody == null){
			Tbody = document.createElement('tbody');
		}
	
		for(var i = 0; i < Value.length; i++){
			var Tr = [];
			Tr[i]  = document.createElement('tr');
			
	
			if(Value[i] == undefined) continue;
			for(var j = 0; j < Value[i].length; j++){
				var Td = [];
				Td[j]  = document.createElement('td');
				Td[j].innerHTML = Value[i][j];
				Td[j].align = "center";
				Td[j].id        = Node + "_" + i.toString() + j.toString();
				Tr[i].appendChild(Td[j]);
			}
			Tbody.appendChild(Tr[i]);
		}
		Table.appendChild(Tbody);
	}


var Form = {
	Checkbox: function(Id,xValue){
		var _node = document.getElementsById(Id);
		
		switch(xValue){
			case undefined : {
				return (_node.checked == true) ? 1 : 0;
			}
			case '1' : {
				_node.checked = true;
				break;
			}
			case '0' : {
				_node.checked = false;
				break;
			}
		}
		return xValue;
	},
	Radio: function(Name,xValue){
		var _node = document.getElementsByName(Name);
		if(xValue == undefined){
			for(var i = 0; i < _node.length; i++){
				if(_node[i].checked == true){
					return _node[i].value;
				}
			}
		} else {
			for(var j = 0; j < _node.length; j++){
				if(_node[j] !== undefined && _node[j].value == xValue){
					_node[j].checked = true;
				}
			}
		}
		return xValue;
	},
	Select: function(Id,xValue){
		var _node = document.getElementsById(Id);
		
		if(xValue == undefined){
			return _node.value;
		} else {
			_node.value = xValue;
		}
		return xValue;
	},
	CreateOptions: function(nodeName,optionValue,valueArray){
		var Node = document.getElementsById(nodeName),valueOptions;
		
		Node.options.length = 0;
		if(valueArray == undefined){
			valueOptions = optionValue;
		} else {
			valueOptions = valueArray;
		}
		
		for(var i = 0; i < optionValue.length; i++){
			Node.options[i] = new Option(optionValue[i]);
			Node.options[i].value = valueOptions[i];
		}
	}
}


function SetCheckBox(id, stren, strdis, ckstatus, init)
{
	var checkbox = id+"_ck";
	var now_check;
	var status;
	
	if(init)
	{
		now_check = ckstatus;
		now_check?status=false:status=true;
	}
	else
	{
		now_check = document.getElementById(checkbox).checked;
		now_check?status=true:status=false;
		save_button_changed();
	}
	
	if(status)
	{
		document.getElementById(id).className = "checkbox_off";
		document.getElementById(id).innerHTML = '<input type="checkbox" id="'+checkbox+'" name="'+checkbox+'" checked>'+strdis;
		document.getElementById(checkbox).checked = false;
	}
	else
	{
		document.getElementById(id).className = "checkbox_on";
		document.getElementById(id).innerHTML = '<input type="checkbox" id="'+checkbox+'" name="'+checkbox+'" checked>'+stren;
		document.getElementById(checkbox).checked = true;
	}
}

function CheckHTMLStatus(a) {
    if (a != "") {
        $.ajax({
            cache: false,
            url: a + ".html",
            timeout: 5000,
            type: "GET",
            error: function() {
                document.getElementById("DetectRouterConnection").style.display = "inline"
            },
            success: function(b) {
                document.getElementById("DetectRouterConnection").style.display = "none";
                self.location.href = a + ".html"
            }
        })
    } else {
        $.ajax({
            cache: false,
            url: "./js/CheckConnection",
            timeout: 5000,
            type: "GET",
            error: function() {
                document.getElementById("DetectRouterConnection").style.display = "inline"
            },
            success: function(b) {
                document.getElementById("DetectRouterConnection").style.display = "none"
            }
        })
    }
};
var childrenIDs=["netWorkSetup","wirelessSetUp","securitySetUp","systemSetup","statusSetup"];

function clickLeftMenu(objID)
{

	 for(var i=0;i<childrenIDs.length;i++){
            if(childrenIDs[i] == objID){
				if ($("#"+objID+"_menuId").is(":hidden")){
                    $("#"+objID+"_menuId").slideDown(500);
					if($("#lang_"+objID).hasClass("menucurent"))
					{
						$("#ic_"+objID).removeClass("select-ic-menu_down").addClass("select-ic-menu_up");
					}
					else
					{
						$("#ic_"+objID).removeClass("ic-menu_down").addClass("ic-menu_up");
					}
                }else{			   
				   $("#"+objID+"_menuId").slideUp(500);
					if($("#lang_"+objID).hasClass("menucurent"))
					{
						$("#ic_"+objID).removeClass("select-ic-menu_up").addClass("select-ic-menu_down");
					}
					else
					{
						$("#ic_"+objID).removeClass("ic-menu_up").addClass("ic-menu_down");
					}	
                }
            }else{
					if($("#lang_"+childrenIDs[i]).hasClass("menucurent"))
					{
						$("#ic_"+childrenIDs[i]).removeClass("select-ic-menu_up").addClass("select-ic-menu_down");
					}
					else
					{
						$("#ic_"+childrenIDs[i]).removeClass("ic-menu_up").addClass("ic-menu_down");
					}				
				$("#"+childrenIDs[i]+"_menuId").hide();
                $("#"+childrenIDs[i]+"_menuId").slideUp(500);
            }
        }
}

function showErr(errid,errinfoid,res){
    $("#"+errid).show();
    $("#"+errinfoid).html(res);
}

function basiccontainerminiheigh()
{
  var height1=document.getElementById("basiccontent").offsetHeight;
  var height2=document.documentElement.clientHeight - 48-158-64-1;
  var height=height1>height2?height1:height2;
  document.getElementById("basiccontent").style.minHeight=height2+"px";
}

function MoreContainMiniheight()
{
	var height1=document.documentElement.clientHeight - 48-158-64-1;
	var meunheight=document.documentElement.clientHeight - 48-158-1;
	var height2=document.getElementById("sub_menu_container").offsetHeight;
	var height=height2>height1?height2:height1;
	document.getElementById("right_content").style.minHeight=height+"px";
	document.getElementById("basiccontent").style.minHeight=meunheight+"px";
}

function BeforeOnload()
{
	document.getElementById("content").style.display="none";
	document.getElementById("CreateOnloadMessage").style.display="";
}

function AfterOnload()
{
	document.getElementById("content").style.display="";
	document.getElementById("CreateOnloadMessage").style.display="none";
}

//为对象数组按值从大到小排序
var by = function(name) {
	return function(o, p) {
		var a, b;
		if (typeof o === "object" && typeof p === "object" && o && p) {
			a = parseInt(o[name]);
			b = parseInt(p[name]);
			if (a === b) {
				return 0;
			}
			if (typeof a === typeof b) {
				return a < b ? 1 : -1;
			}
				return typeof a < typeof b ? 1 : -1;
		}
		else {
			throw ("error");
		}
	}
}

