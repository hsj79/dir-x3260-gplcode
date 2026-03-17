function Onloadmenu()
{
	var isMobile = false;
	if(navigator.userAgent.match(/iPad|Android|webOS|iPhone|iPod|BlackBerry/i)) {
		isMobile = true;
	}else {
		isMobile = false;
	}
	if(isMobile)
	{
		document.getElementById("divphonepage").style.display="";
	}
	else
	{
		document.getElementById("divphonepage").style.display="none";
	}
	
	if($.cookie('language')==null || $.cookie('language')==undefined)
	{
		document.getElementById("languageword").innerHTML="切至英文";
		$("#languageimg").removeClass("en_language").addClass("en_language");
	}
	else if($.cookie('language')=="zh-cn")
	{
		document.getElementById("languageword").innerHTML="切至英文";
		$("#languageimg").removeClass("en_language").addClass("en_language");
	}
	else if($.cookie('language')=="en-us")
	{
		document.getElementById("languageword").innerHTML="Chinese";
		$("#languageimg").removeClass("cn_language").addClass("cn_language");
	}
	$("#divphonepage").click(function(){
		$("#phoneimg").removeClass("phoneimghover").removeClass("phoneimg").addClass("phoneimgactive");
		$("#phoneword").removeClass("bsword").addClass("bswordhover");
		location.href ="MobileIndex.html";
	});
	
	var str=location.href; //取得整个地址栏
   var start=str.lastIndexOf("/");
   var page="";
   if(start>-1)
   {
  	 page=str.substring(start+1,str.length+1);
   }
   switch(page)
   {
   case "Home.html":
  $('#want_home_id').removeClass("menulist").addClass("menulistcurrent");
   break;   
   case "Network.html":
  $('#want_internet_id').removeClass("menulist").addClass("menulistcurrent");
   break;    
   case "Wireless.html":
  $('#want_wirless_id').removeClass("menulist").addClass("menulistcurrent");
   break;   
   case "EasyMesh.html":
   $('#want_easymesh_id').removeClass("menulist").addClass("menulistcurrent");
   break;
   case "Parentcontrol.html":
   $('#want_parentcontrol_id').removeClass("menulist").addClass("menulistcurrent");
   break;    
   case "QoSControl.html":
   $('#want_qos_id').removeClass("menulist").addClass("menulistcurrent");
   break;    
   case "Devices.html":
   $('#want_guestwireless_id').removeClass("menulist").addClass("menulistcurrent");
   break;
   default:
   $('#want_more_id').removeClass("menulist").addClass("menulistcurrent");
   break;    
   }	
	
}

function LoadFooter()
{
	var str="<div align='center' style='background-color:#f4f4f4; height:47px; width:100%;min-width:1160px;'>";
	 str+="<div class='headline'></div>";
	 str+="<div id='foot' style='height:47px; line-height:47px;'>";
	 str+="</div></div>";
	document.getElementById("footer").innerHTML = str;
}

function LoadDetectRouter()
{
		var str="<div  class='AlertPopRect'>";
		 str+="<table style='width:426px; margin-top:20px;' align='center'><tbody><tr><td align='center' style='font-size:14px;color:#666666; '>"+I18N("j","Commom_Router_not_Connected")+"</td></tr>";
		 str+="<tr style='height:15px; '></tr>";
		 str+="<tr> <td align='center'><input type='button' class='styled_button_ss' id='Save_edit_pop_btn' value='' onclick='CheckHTMLStatus(\"\")'></td></tr>";
		 str+="</tbody></table></div>";
		document.getElementById("DetectRouterConnection").innerHTML = str;
		document.getElementById("Save_edit_pop_btn").value = I18N("j","Commom_Retry");
}

function LoadSaveMessage()
{
	var str="<div class='AlertPopRect'>";
	str+="<div id='waitSettingFinish'>";
	str+="<div class='pull-left' style='margin-left:48px;margin-top:37px;'>";
	str+="<img src='/image/submit.gif' width='48' height='48' />";
	str+="</div>";
	str+="<div class='pull-left' style='margin-left:30px;font-size:14px;color:#666666;'>";
	str+="<table style='height:126px;width:250px;' align='center'>";
	str+="<tr align='left'>";
	str+="<td id='dialog_msg_black2'>"+I18N("j","Commom_Save_Config")+"</td>";
	str+="</tr></table>";
	str+="</div>";
	str+="</div></div>";
	document.getElementById("CreatePopAlertMessage").innerHTML = str;
	
}

function HideEnLanguageLogo()
{
	if(G_Language=="en-us")
	{
		$(".logo_img").hide();
		$(".qrcode").hide();
	}
}

function LoadHeader()
{
	var work_mode = $.cookie('work_mode');
	if (work_mode == null || work_mode == undefined)
	{
		detectWorkMode();//如果未定义重新检测
	} else if (work_mode == "bridge")
	{
        HeaderForBridge();
    } else if (work_mode == "repeater")
    {
        HeaderForRepeater();
    } else
    {
        HeaderForRouter();
    }
    document.title=I18N("j","Login_Router_Name");
}

//路由模式的导航栏
function HeaderForRouter()
{
	var str="<div align='center' style='background-color:#2bbdd4;height:64px;width:100%;min-width:1160px;' class='clearboth' id='top_nav'>";
	str+=" <div style='width:1100px;' class='clearboth' id='nav_title'>";
	str+="<div style='margin-top:5px;' class='pull-left'><img class='logo_img' src='image/logo_02_shouye.png' width='240'></div>";
	str+="<div class='pull-left' style='margin-top:21px; display:none;'><span style='padding-left:16px; color:#FFFFFF; font-size:20px; '>"+I18N("j","Login_Router_Name")+"</span></div>";
	str+=" <div class='pull-right'>";
	str+=" <div style='margin-right:35px;margin-top:10px;cursor:pointer;display:none;' class='pull-left' onClick='setLanguage();' id='divLanguage' onmouseover='setLanguagemouseover();' onmouseout='setLanguagemouseout();'> ";
	str+="<div class='cn_language' id='languageimg'></div>";
	str+="<div class='bsword' id='languageword'>切至中文</div>";
	str+=" </div>";
	str+=" <div style='margin-top:10px;cursor: pointer;' class='pull-left' onClick='Logout();' id='divlogout' onmouseover='Logoutmouseover();' onmouseout='Logoutmouseout();'> ";
	str+="<div class='logout' id='logoutimg'></div>";
	str+="<div class='bsword' id='logoutword'>"+I18N("j","Footer_Logout")+"</div>";
	str+=" </div>";
	str+=" <div style=' margin-top:10px; margin-left:36px;cursor: pointer;' class='pull-left' id='divphonepage' onmouseover='Phonemouseover();' onmouseout='Phonemouseout();' onclick='GotoPhonePage();'>";
	str+=" <div class='phoneimg' id='phoneimg'></div>";
	str+="<div class='bsword' id='phoneword'>"+I18N("j","Footer_Mobile")+"</div>";
	str+=" </div>";
	str+=" </div>";
	str+="</div> </div>";
	str+="<div align='center' style='width:100%;min-width:1160px;' class='menu_top'>";
	str+="<div style='width:100%;height:94px;position:relative;' class='clearboth'>";
	str+="<div class='nav-bar'>";
	str+=" <div id='home' onclick='clickMainMenu(\"\Home\");'><div class='wrap-icon'><div class='menulist' id='want_home_id'><div class='nav-title'>"+I18N("j","Commom_Home")+"</div> </div></div></div>";
	str+="<div id='internet' onclick='clickMainMenu(\"\Network\");'><div class='wrap-icon'><div class='menulist' id='want_internet_id'><div class='nav-title'><span>"+I18N("j","Commom_Internet")+"</span></div></div></div></div>";
	str+=" <div id='wirless' onclick='clickMainMenu(\"\Wireless\");'><div class='wrap-icon'><div class='menulist' id='want_wirless_id'><div class='nav-title'><span>"+I18N("j","Commom_Wireless")+"</span></div></div></div></div>";
	str+="<div id='easymesh' onclick='clickMainMenu(\"\EasyMesh\");'><div class='wrap-icon'><div class='menulist' id='want_easymesh_id'><div class='nav-title'><span>"+I18N("j","EasyMesh")+"</span></div></div></div></div>";
	str+="<div id='parentcontrol' onclick='clickMainMenu(\"\Parentcontrol\");'><div class='wrap-icon'><div class='menulist' id='want_parentcontrol_id'><div class='nav-title'><span>"+I18N("j","Commom_Parent_Control")+"</span></div></div></div></div>";
	str+="<div id='qos' onclick='clickMainMenu(\"\QoSControl\");'><div class='wrap-icon'><div class='menulist' id='want_qos_id'><div class='nav-title'><span>"+I18N("j","Commom_QoS_Control")+"</span></div></div></div></div>";
	str+="<div id='guestwireless' onclick='clickMainMenu(\"\Devices\");'><div class='wrap-icon'><div class='menulist' id='want_guestwireless_id'><div class='nav-title'><span>"+I18N("j","Commom_Device_Users")+"</span></div></div></div></div>";
	str+="<div id='more' onclick='clickMainMenu(\"\DhcpServer\");'><div class='wrap-icon'><div class='menulist' id='want_more_id'><div class='nav-title'><span>"+I18N("j","Commom_More")+"</span></div></div></div></div>";
	str+="</div></div>";
	str+="<div class='headline'></div>";
	str+="</div>";
	document.getElementById("header").innerHTML = str;
	document.title=I18N("j","Login_Router_Name");
}

function HeaderForRepeater()
{
	var str="<div align='center' style='background-color:#2bbdd4;height:64px;width:100%;min-width:1160px;' class='clearboth' id='top_nav'>";
	str+=" <div style='width:1100px;' class='clearboth' id='nav_title'>";
	str+="<div style='margin-top:5px;' class='pull-left'><img class='logo_img' src='image/logo_02_shouye.png' width='240'></div>";
	str+="<div class='pull-left' style='margin-top:21px; display:none;'><span style='padding-left:16px; color:#FFFFFF; font-size:20px; '>"+I18N("j","Login_Router_Name")+"</span></div>";
	str+=" <div class='pull-right'>";
	str+=" <div style='margin-right:35px;margin-top:10px;cursor:pointer;display:none;' class='pull-left' onClick='setLanguage();' id='divLanguage' onmouseover='setLanguagemouseover();' onmouseout='setLanguagemouseout();'> ";
	str+="<div class='cn_language' id='languageimg'></div>";
	str+="<div class='bsword' id='languageword'>切至中文</div>";
	str+=" </div>";
	str+=" <div style='margin-top:10px;cursor: pointer;' class='pull-left' onClick='Logout();' id='divlogout' onmouseover='Logoutmouseover();' onmouseout='Logoutmouseout();'> ";
	str+="<div class='logout' id='logoutimg'></div>";
	str+="<div class='bsword' id='logoutword'>"+I18N("j","Footer_Logout")+"</div>";
	str+=" </div>";
	str+=" <div style=' margin-top:10px; margin-left:36px;cursor: pointer;' class='pull-left' id='divphonepage' onmouseover='Phonemouseover();' onmouseout='Phonemouseout();' onclick='GotoPhonePage();'>";
	str+=" <div class='phoneimg' id='phoneimg'></div>";
	str+="<div class='bsword' id='phoneword'>"+I18N("j","Footer_Mobile")+"</div>";
	str+=" </div>";
	str+=" </div>";
	str+="</div> </div>";
	str+="<div align='center' style='width:100%;min-width:1160px;' class='menu_top'>";
	str+="<div style='width:100%;height:94px;position:relative;' class='clearboth'>";
	str+="<div class='nav-bar'>";
	str+=" <div id='home' onclick='clickMainMenu(\"\Home\");'><div class='wrap-icon'><div class='menulist' id='want_home_id'><div class='nav-title'>"+I18N("j","Commom_Home")+"</div> </div></div></div>";
	str+=" <div id='wirless' onclick='clickMainMenu(\"\Wireless\");'><div class='wrap-icon'><div class='menulist' id='want_wirless_id'><div class='nav-title'><span>"+I18N("j","Commom_Wireless")+"</span></div></div></div></div>";
	str+="<div id='guestwireless' onclick='clickMainMenu(\"\Devices\");'><div class='wrap-icon'><div class='menulist' id='want_guestwireless_id'><div class='nav-title'><span>"+I18N("j","Commom_Device_Users")+"</span></div></div></div></div>";
	str+="<div id='more' onclick='clickMainMenu(\"\DhcpServer\");'><div class='wrap-icon'><div class='menulist' id='want_more_id'><div class='nav-title'><span>"+I18N("j","Commom_More")+"</span></div></div></div></div>";
	str+="</div></div>";
	str+="<div class='headline'></div>";
	str+="</div>";
	document.getElementById("header").innerHTML = str;
	document.title=I18N("j","Login_Router_Name");
}

//桥接模式的导航栏
function HeaderForBridge()
{
	var str="<div align='center' style='background-color:#2bbdd4;height:64px;width:100%;min-width:1160px;' class='clearboth' id='top_nav'>";
	str+=" <div style='width:1100px;' class='clearboth' id='nav_title'>";
	str+="<div style='margin-top:5px;' class='pull-left'><img class='logo_img' src='image/logo_02_shouye.png' width='240'></div>";
	str+="<div class='pull-left' style='margin-top:21px; display:none;'><span style='padding-left:16px; color:#FFFFFF; font-size:20px; '>"+I18N("j","Login_Router_Name")+"</span></div>";
	str+=" <div class='pull-right'>";
	str+=" <div style='margin-right:35px;margin-top:10px;cursor:pointer;display:none;' class='pull-left' onClick='setLanguage();' id='divLanguage' onmouseover='setLanguagemouseover();' onmouseout='setLanguagemouseout();'> ";
	str+="<div class='cn_language' id='languageimg'></div>";
	str+="<div class='bsword' id='languageword'>切至中文</div>";
	str+=" </div>";
	str+=" <div style='margin-top:10px;cursor: pointer;' class='pull-left' onClick='Logout();' id='divlogout' onmouseover='Logoutmouseover();' onmouseout='Logoutmouseout();'> ";
	str+="<div class='logout' id='logoutimg'></div>";
	str+="<div class='bsword' id='logoutword'>"+I18N("j","Footer_Logout")+"</div>";
	str+=" </div>";
	str+=" <div style=' margin-top:10px; margin-left:36px;cursor: pointer;' class='pull-left' id='divphonepage' onmouseover='Phonemouseover();' onmouseout='Phonemouseout();' onclick='GotoPhonePage();'>";
	str+=" <div class='phoneimg' id='phoneimg'></div>";
	str+="<div class='bsword' id='phoneword'>"+I18N("j","Footer_Mobile")+"</div>";
	str+=" </div>";
	str+=" </div>";
	str+="</div> </div>";
	str+="<div align='center' style='width:100%;min-width:1160px;' class='menu_top'>";
	str+="<div style='width:100%;height:94px;position:relative;' class='clearboth'>";
	str+="<div class='nav-bar'>";
	str+=" <div id='home' onclick='clickMainMenu(\"\Home\");'><div class='wrap-icon'><div class='menulist' id='want_home_id'><div class='nav-title'>"+I18N("j","Commom_Home")+"</div> </div></div></div>";
	str+=" <div id='wirless' onclick='clickMainMenu(\"\Wireless\");'><div class='wrap-icon'><div class='menulist' id='want_wirless_id'><div class='nav-title'><span>"+I18N("j","Commom_Wireless")+"</span></div></div></div></div>";
	str+="<div id='easymesh' onclick='clickMainMenu(\"\EasyMesh\");'><div class='wrap-icon'><div class='menulist' id='want_easymesh_id'><div class='nav-title'><span>"+I18N("j","EasyMesh")+"</span></div></div></div></div>";
	str+="<div id='guestwireless' onclick='clickMainMenu(\"\Devices\");'><div class='wrap-icon'><div class='menulist' id='want_guestwireless_id'><div class='nav-title'><span>"+I18N("j","Commom_Device_Users")+"</span></div></div></div></div>";
	str+="<div id='more' onclick='clickMainMenu(\"\DhcpServer\");'><div class='wrap-icon'><div class='menulist' id='want_more_id'><div class='nav-title'><span>"+I18N("j","Commom_More")+"</span></div></div></div></div>";
	str+="</div></div>";
	str+="<div class='headline'></div>";
	str+="</div>";
	document.getElementById("header").innerHTML = str;
	document.title=I18N("j","Login_Router_Name");
}

function setLanguage()
{
	var HNAP = new HNAP_XML();
	var language="en-us";
	if(document.getElementById("languageword").innerHTML=="切至英文")//当前语言为中文
	{
		language="en-us";
		var enclass=$('#languageimg').attr('class');
		$("#languageimg").removeClass(enclass).addClass("en_languageactive");
		$("#languageword").removeClass("bsword").addClass("bswordhover");
	}
	else//当前语言为英文
	{
		language="zh-cn";
		var cnclass=$('#languageimg').attr('class');
		$("#languageimg").removeClass(cnclass).addClass("cn_languageactive");
		$("#languageword").removeClass("bsword").addClass("bswordhover");
	}
	
	G_Lang=language;
	var result_xml = new StringDoc();
	if (result_xml != null) {
		result_xml.Set("SetSysLangSettings/language", language);
		HNAP.SetXMLAsync("SetSysLangSettings", result_xml, function(xml)	{	SetResult_Lang(xml);	});
	}
	else {	
			alert("Switching language failed！");
			refreshPage();
		}	
	
}

function SetResult_Lang(result_xml) {
	var SetResult_Lang = result_xml.Get("SetSysLangSettingsResponse/SetSysLangSettingsResult");
	if (SetResult_Lang == "OK") {
		$.cookie('language', G_Lang, {path: '/' }); 
		setTimeout("refreshPage()", 500);
	}
	if (SetResult_Lang == "ERROR") {
		alert("Switching language failed！");
		refreshPage();
	}
}
function refreshPage()
{
	window.location.reload();
	
}

function GotoPhonePage()
{
	$("#phoneimg").removeClass("phoneimghover").removeClass("phoneimg").addClass("phoneimgactive");
	$("#phoneword").removeClass("bsword").addClass("bswordhover");
	location.href ="MobileIndex.html";
}

//多语言 鼠标经过
function setLanguagemouseover()
{
	var hoverclass=$('#languageimg').attr('class');
	if($.cookie('language')==null || $.cookie('language')==undefined)
	{
		$("#languageimg").removeClass(hoverclass).addClass("en_languagehover");
	}
	else if($.cookie('language')=="zh-cn")
	{
		$("#languageimg").removeClass(hoverclass).addClass("en_languagehover");
	}
	else if($.cookie('language')=="en-us")
	{
		$("#languageimg").removeClass(hoverclass).addClass("cn_languagehover");
	}
	$("#languageword").removeClass("bsword").addClass("bswordhover");
}

//多语言 鼠标离开
function setLanguagemouseout()
{
	var hoverclass=$('#languageimg').attr('class');
	if($.cookie('language')==null || $.cookie('language')==undefined)
	{
		$("#languageimg").removeClass(hoverclass).addClass("en_language");
	}
	else if($.cookie('language')=="zh-cn")
	{
		$("#languageimg").removeClass(hoverclass).addClass("en_language");
	}
	else if($.cookie('language')=="en-us")
	{
		$("#languageimg").removeClass(hoverclass).addClass("cn_language");
	}
	$("#languageword").removeClass("bswordhover").addClass("bsword");
}

function Logoutmouseover()
{
	$("#logoutimg").removeClass("logout").addClass("logouthover");
	$("#logoutword").removeClass("bsword").addClass("bswordhover");	
	
}

function Logoutmouseout()
{
	$("#logoutimg").removeClass("logouthover").addClass("logout");
	$("#logoutword").removeClass("bswordhover").addClass("bsword");	
}

function Phonemouseover()
{
	$("#phoneimg").removeClass("phoneimg").addClass("phoneimghover");
	$("#phoneword").removeClass("bsword").addClass("bswordhover");
}

function Phonemouseout()
{
	$("#phoneimg").removeClass("phoneimghover").addClass("phoneimg");
	$("#phoneword").removeClass("bswordhover").addClass("bsword");	
}

function clickMainMenu(menu)
{
	
	if(!confirmExit())
	{
		return false;
	}
	
	window.location.href =menu+".html";
}

function Logout()
{
	$("#logoutimg").removeClass("logout").removeClass("logouthover").addClass("logoutactive");
	$("#logoutword").removeClass("bsword").addClass("bswordhover");	
	readyLogout();
}

function Initial()
{
	LoadHeader();
	Onloadmenu();
	LoadFooter();
	LoadDetectRouter();
	LoadSaveMessage();
	HideEnLanguageLogo();
}