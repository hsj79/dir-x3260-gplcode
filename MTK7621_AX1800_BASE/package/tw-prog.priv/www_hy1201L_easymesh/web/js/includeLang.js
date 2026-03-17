var DebugMode=0;
var G_Language="zh-cn";//中文版本
//var G_Language="en-us";//英文版本

var G_GreenPlugin=0;//隐藏绿色上网插件页面
//var G_GreenPlugin=1;//显示绿色上网插件页面

function detectLanguage()
{
	var HNAP = new HNAP_XML();
	// Detect Language
	/*if (localStorage.getItem('language') === null)
	{
		InitLANG("en-us");
	}
	else
	{
		InitLANG(localStorage.language);
	}*/
	//alert($.cookie('language'));
	/*
	if($.cookie('language')==null || $.cookie('language')==undefined)
	{
		var result_xml = new StringDoc();
		if (result_xml != null)
		{
			result_xml.Set("GetSysLang");
			HNAP.SetXMLAsync("GetSysLang", result_xml, function(xml)	{	GetLangResult_1nd(xml);	});
		}
	}
	else
	{
		InitLANG($.cookie('language'));
		G_Language = $.cookie('language');
	}
	*/

	InitLANG(G_Language);
}

function GetLangResult_1nd(result_xml)
{
	var GetLangResult_1nd = result_xml.Get("GetSysLangResponse/GetSysLangResult");

	if (GetLangResult_1nd == "OK")
	{
		var lang = result_xml.Get("GetSysLangResponse/language");
		//alert(lang);
		//InitLANG(lang);
		G_Language = lang;
		 $.cookie('language', lang, {path: '/' }); 
		location.reload();
		
	}
}
detectLanguage();

//检测当前工作模式
function detectWorkMode()
{
	var HNAP = new HNAP_XML();
	var result_xml = new StringDoc();
	if (result_xml != null)
	{
		result_xml.Set("GetNetworkModeSettings");
		HNAP.SetXMLAsync("GetNetworkModeSettings", result_xml, function(xml)	{	GetWorkModeResult_1nd(xml);	});
	}
}
function GetWorkModeResult_1nd(result_xml)
{
	var GetLangResult_1nd = result_xml.Get("GetNetworkModeSettingsResponse/GetNetworkModeSettingsResult");
	if (GetLangResult_1nd == "OK")
	{
		var work_mode = result_xml.Get("GetNetworkModeSettingsResponse/global_network_mode");
		if(work_mode == "")
		{
			work_mode = "bridge";
		}
		$.cookie('work_mode', work_mode, { path: '/' });
		window.location.reload();
	}
}

//设置某个标签中的任意文字内容，解决某些浏览器SSID显示兼容性问题
function setInnerText(element, text) {
	if (typeof element.textContent == "string") {
		element.textContent = text;
	} else if(typeof element.innerText == "string") {
		element.innerText = text;
	} else {
		element.innerHTML = text;
	}
}