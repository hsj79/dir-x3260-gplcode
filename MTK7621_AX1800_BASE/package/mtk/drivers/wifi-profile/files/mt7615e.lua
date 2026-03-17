#!/usr/bin/lua
-- Alternative for OpenWrt's /sbin/wifi.
-- Copyright Not Reserved.
-- Hua Shao <nossiac@163.com>

package.path = '/lib/wifi/?.lua;'..package.path

local vif_prefix = {"ra", "rai", "rae", "rax", "ray", "raz",
    "apcli", "apclix", "apclii", "apcliy", "apclie", "apcliz", }

local function esc(x)
   return (x:gsub('%%', '%%%%')
            :gsub('^%^', '%%^')
            :gsub('%$$', '%%$')
            :gsub('%(', '%%(')
            :gsub('%)', '%%)')
            :gsub('%.', '%%.')
            :gsub('%[', '%%[')
            :gsub('%]', '%%]')
            :gsub('%*', '%%*')
            :gsub('%+', '%%+')
            :gsub('%-', '%%-')
            :gsub('%?', '%%?'))
end

function lookup_wireless(ifname)

	local name=nil
	local hidden=0
	local disabled=0
	local uci  = require "luci.model.uci".cursor()
	
	uci:foreach("wireless", "wifi-iface", function(s)
		local lcName = s[".name"]
		name = uci:get("wireless", lcName, "ifname")
		
		if ifname == name then
			hidden=uci:get("wireless", lcName, "hidden") or 0
			disabled=uci:get("wireless", lcName, "disabled") or 0
			return
		end
	end)
--	nixio.syslog("debug", "lookup_wireless: disabled="..disabled.." hidden="..hidden.." ")
	return disabled,hidden
end

function add_vif_into_lan(vif)
    local mtkwifi = require("mtkwifi")
    local brvifs = mtkwifi.__trim( mtkwifi.read_pipe("uci get network.lan.ifname"))

    if not string.match(brvifs, esc(vif)) then
        --nixio.syslog("debug", "add "..vif.." into lan")
        -- brvifs = brvifs.." "..vif
        -- os.execute("uci set network.lan.ifname=\""..brvifs.."\"") --netifd will down vif form /etc/config/network
        -- os.execute("uci commit")
        -- os.execute("ubus call network.interface.lan add_device \"{\\\"name\\\":\\\""..vif.."\\\"}\"")
        os.execute("ubus -t 5 wait_for network.interface.lan") -- sometimes br-lan is not ready yet
        os.execute("brctl addif br-lan "..vif.." 2>/dev/null") -- double insurance for rare failure
		if mtkwifi.exists("/proc/sys/net/ipv6/conf/"..vif.."/disable_ipv6") then
			os.execute("echo 1 > /proc/sys/net/ipv6/conf/"..vif.."/disable_ipv6")
		end
    else
        nixio.syslog("debug", vif.." is already added into lan")
    end
--    brvifs = string.split(mtkwifi.__trim((mtkwifi.read_pipe("ls /sys/class/net/br-lan/brif/"))))
--    for _,vif in ipairs(brvifs) do
--        nixio.syslog("debug", "brvif = "..vif)
--    end
end

function del_vif_from_lan(vif)
    local mtkwifi = require("mtkwifi")
    local brvifs = mtkwifi.__trim(mtkwifi.read_pipe("uci get network.lan.ifname"))
    if string.match(brvifs, esc(vif)) then
        -- brvifs = mtkwifi.__trim(string.gsub(brvifs, esc(vif), ""))
        --nixio.syslog("debug", "del "..vif.." from lan")
        -- os.execute("uci set network.lan.ifname=\""..brvifs.."\"")
        -- os.execute("uci commit")
        -- os.execute("ubus call network.interface.lan remove_device \"{\\\"name\\\":\\\""..vif.."\\\"}\"")
        if mtkwifi.exists("/proc/sys/net/ipv6/conf/"..vif.."/disable_ipv6") then
            os.execute("echo 0 > /proc/sys/net/ipv6/conf/"..vif.."/disable_ipv6")
        end
        os.execute("brctl delif br-lan "..vif.." 2>/dev/null")
    end
end

function mt7615e_up(devname)
    local nixio = require("nixio")
    local mtkwifi = require("mtkwifi")
    local wifi_services_exist = false
    local uci  = require "luci.model.uci".cursor()
    if  mtkwifi.exists("/lib/wifi/wifi_services.lua") then
        wifi_services_exist = require("wifi_services")
    end
	
	if devname == "MT7915D.1.1" then
		os.execute("uci2dat -d MT7915D11 -f /etc/wireless/mediatek/mt7915.dbdc.b0.dat > /tmp/uci2dat_MT7915D11.log")
	--elseif devname == "MT7915D.1.2" then
		os.execute("uci2dat -d MT7915D12 -f /etc/wireless/mediatek/mt7915.dbdc.b1.dat > /tmp/uci2dat_MT7915D12.log")
	elseif devname == "MT7622.1" then
		os.execute("uci2dat -d MT7622 -f /etc/wireless/mediatek/mt7622.1.dat > /tmp/uci2dat_MT7622.log")
	--elseif devname == "MT7915.1" then
		os.execute("uci2dat -d MT7915 -f /etc/wireless/mediatek/mt7915.2.dat > /tmp/uci2dat_MT7915.log")
	end

    local devs, l1parser = mtkwifi.__get_l1dat()
    -- l1 profile present, good!
    if l1parser and devs then
        dev = devs.devname_ridx[devname]
        if not dev then
            nixio.syslog("err", "mt7615e_up: dev "..devname.." not found!")
            return
        end
        local profile = mtkwifi.search_dev_and_profile()[devname]
        local cfgs = mtkwifi.load_profile(profile)
        -- we have to bring up main_ifname first, main_ifname will create all other vifs.
        if mtkwifi.exists("/sys/class/net/"..dev.main_ifname) then
            --nixio.syslog("debug", "mt7615e_up: ifconfig "..dev.main_ifname.." up")
            local disabled,hidden = lookup_wireless(dev.main_ifname)
            --nixio.syslog("debug", "mt7615e_up: ifname="..dev.main_ifname.." up disabled="..disabled.." hidden="..hidden.." ")
			
			os.execute("ifconfig "..dev.main_ifname.." up")
			if hidden == "1" then
				os.execute("iwpriv "..dev.main_ifname.." set HideSSID=1")
			end
			
			meshenable=tonumber(uci:get("system", "@system[0]", "easymeshenable") or '0')
			if devname == "MT7915D.1.1" then
				roamenable=tonumber(uci:get("wireless", "MT7915D11", "roamenable") or '0')
				lowrssi=tonumber(uci:get("wireless", "MT7915D11", "lowrssi") or '0')
			else
				roamenable=tonumber(uci:get("wireless", "MT7915D11", "roamenable") or '0')
				lowrssi=tonumber(uci:get("wireless", "MT7915D11", "lowrssi") or '0')
			end
			--nixio.syslog("debug", "roamenable="..roamenable.." lowrssi="..lowrssi.." meshenable="..meshenable)
			if roamenable == 1 and lowrssi < 0 and meshenable ~= 1 then
				--nixio.syslog("debug", "iwpriv "..dev.main_ifname.." set KickStaRssiLow="..lowrssi)
				--nixio.syslog("debug", "iwpriv "..dev.main_ifname.." set AssocReqRssiThres="..lowrssi)
				os.execute("iwpriv "..dev.main_ifname.." set KickStaRssiLow="..lowrssi)
				os.execute("iwpriv "..dev.main_ifname.." set AssocReqRssiThres="..lowrssi)
			else
				--nixio.syslog("debug", "iwpriv "..dev.main_ifname.." set KickStaRssiLow=0")
				--nixio.syslog("debug", "iwpriv "..dev.main_ifname.." set AssocReqRssiThres=0")
				os.execute("iwpriv "..dev.main_ifname.." set KickStaRssiLow=0")
				os.execute("iwpriv "..dev.main_ifname.." set AssocReqRssiThres=0")
			end
			
			add_vif_into_lan(dev.main_ifname)
			if wifi_services_exist then
				miniupnpd_chk(devname, dev.main_ifname, true)
			end
			
			if disabled == "1" then
				if meshenable ~= 1 then				
					os.execute("ifconfig "..dev.main_ifname.." down")
				else
					os.execute("iwpriv "..dev.main_ifname.." set HideSSID=1")
				end
			end
        else
            nixio.syslog("err", "mt7615e_up: main_ifname "..dev.main_ifname.." missing, quit!")
            return
        end
        for _,vif in ipairs(string.split(mtkwifi.read_pipe("ls /sys/class/net"), "\n"))
        do
            if vif ~= dev.main_ifname and
			(  string.match(vif, esc(dev.ext_ifname).."[0-9]+")
			or (string.match(vif, esc(dev.apcli_ifname).."[0-9]+"))
			or (string.match(vif, esc(dev.wds_ifname).."[0-9]+") and
				cfgs.WdsEnable ~= "0" and cfgs.WdsEnable ~= "")
			or string.match(vif, esc(dev.mesh_ifname).."[0-9]+"))
			then
				local disabled,hidden = lookup_wireless(vif)
				--nixio.syslog("debug", "mt7615e_up: ifname="..vif.." disabled="..disabled.." hidden="..hidden.." ")

				--nixio.syslog("debug", "mt7615e_up: ifconfig "..vif.." up")
				os.execute("ifconfig "..vif.." up")
				if hidden == "1" then
					os.execute("iwpriv "..vif.." set HideSSID=1")
				end
				
				--if string.match(vif, esc(dev.apcli_ifname).."[0-9]+") and cfgs.ApCliEnable == "1" then
				--	os.execute("iwpriv "..vif.." set ApCliEnable=1")
				--	os.execute("iwpriv "..vif.." set ApCliAutoConnect=3")
				--end
				
				add_vif_into_lan(vif)
				if wifi_services_exist and string.match(vif, esc(dev.ext_ifname).."[0-9]+") then
					miniupnpd_chk(devname, vif, true)
				end
				if disabled == "1" and string.match(vif, esc(dev.ext_ifname).."[0-9]+") then
					if meshenable ~= 1 then				
						os.execute("ifconfig "..vif.." down")
					else
						os.execute("iwpriv "..vif.." set HideSSID=1")
					end
				end
            end
        end
        os.execute("iwpriv "..dev.main_ifname.." set hw_nat_register=1")
        if wifi_services_exist then
             d8021xd_chk(devname, dev.ext_ifname, dev.main_ifname, true)
        end
    elseif mtkwifi.exists("/etc/wireless/mt7615e/"..devname..".dat") then
        for _, pre in ipairs(vif_prefix) do
            -- we have to bring up root vif first, root vif will create all other vifs.
            if mtkwifi.exists("/sys/class/net/"..pre.."0") then
                --nixio.syslog("debug", "mt7615e_up: ifconfig "..pre.."0 up")
                os.execute("ifconfig "..pre.."0 up")
                add_vif_into_lan(pre.."0")
                if wifi_services_exist then
                    miniupnpd_chk(devname, pre.."0", true)
                end
            end

            for _,vif in ipairs(string.split(mtkwifi.read_pipe("ls /sys/class/net"), "\n"))
            do
                -- nixio.syslog("debug", "mt7615e_up: navigate "..pre)
                if string.match(vif, pre.."[1-9]+") then
                    --nixio.syslog("debug", "mt7615e_up: ifconfig "..vif.." up")
                    os.execute("ifconfig "..vif.." up")
                    add_vif_into_lan(vif)
                    if wifi_services_exist then
                        miniupnpd_chk(devname, vif, true)
                    end
                -- else nixio.syslog("debug", "mt7615e_up: skip "..vif..", prefix not match "..pre)
                end
            end
            if wifi_services_exist  then
                d8021xd_chk(devname,pre,pre.."0",true)
            end
        end
    else nixio.syslog("debug", "mt7615e_up: skip "..devname..", config not exist")
    end
	
	wifi_guest_set(devname)

    -- M.A.N service
    if mtkwifi.exists("/etc/init.d/man") then
        os.execute("/etc/init.d/man stop")
        os.execute("/etc/init.d/man start")
    end

    os.execute(" rm -rf /tmp/mtk/wifi/mt7615e*.need_reload")
end

function mt7615e_down(devname)
    local nixio = require("nixio")
    local mtkwifi = require("mtkwifi")
    local wifi_services_exist = false
    if  mtkwifi.exists("/lib/wifi/wifi_services.lua") then
        wifi_services_exist = require("wifi_services")
    end

    --nixio.syslog("debug", "mt7615e_down called!")

    -- M.A.N service
    if mtkwifi.exists("/etc/init.d/man") then
        os.execute("/etc/init.d/man stop")
    end

    local devs, l1parser = mtkwifi.__get_l1dat()
    -- l1 profile present, good!
    if l1parser and devs then
        dev = devs.devname_ridx[devname]
        if not dev then
            nixio.syslog("err", "mt7615e_down: dev "..devname.." not found!")
            return
        end
        if not mtkwifi.exists("/sys/class/net/"..dev.main_ifname) then
            nixio.syslog("err", "mt7615e_down: main_ifname "..dev.main_ifname.." missing, quit!")
            return
        end
        os.execute("iwpriv "..dev.main_ifname.." set hw_nat_register=0")
        if wifi_services_exist then
            d8021xd_chk(devname,dev.ext_ifname,dev.main_ifname)
        end
        for _,vif in ipairs(string.split(mtkwifi.read_pipe("ls /sys/class/net"), "\n"))
        do
            if vif == dev.main_ifname
            or string.match(vif, esc(dev.ext_ifname).."[0-9]+")
            or string.match(vif, esc(dev.apcli_ifname).."[0-9]+")
            or string.match(vif, esc(dev.wds_ifname).."[0-9]+")
            or string.match(vif, esc(dev.mesh_ifname).."[0-9]+")
            then
                if wifi_services_exist then
                    if vif == dev.main_ifname
                    or string.match(vif, esc(dev.ext_ifname).."[0-9]+") then
                        miniupnpd_chk(devname, vif)
                    end
                end
                --nixio.syslog("debug", "mt7615e_down: ifconfig "..vif.." down")
                os.execute("ifconfig "..vif.." down")
                del_vif_from_lan(vif)
            -- else nixio.syslog("debug", "mt7615e_down: skip "..vif..", prefix not match "..pre)
            end
        end
    elseif mtkwifi.exists("/etc/wireless/mt7615e/"..devname..".dat") then
        for _, pre in ipairs(vif_prefix) do
            if wifi_services_exist then
                d8021xd_chk(devname,pre,pre.."0")
            end
            for _,vif in ipairs(string.split(mtkwifi.read_pipe("ls /sys/class/net"), "\n"))
            do
                if string.match(vif, pre.."[0-9]+") then
                    --nixio.syslog("debug", "mt7615e_down: ifconfig "..vif.."down")
                    os.execute("ifconfig "..vif.." down")
                    del_vif_from_lan(vif)
                    if wifi_services_exist then
                        miniupnpd_chk(devname, vif)
                    end
                -- else nixio.syslog("debug", "mt7615e_down: skip "..vif..", prefix not match "..pre)
                end
            end
        end
    else nixio.syslog("debug", "mt7615e_down: skip "..devname..", config not exist")
    end

    os.execute(" rm -rf /tmp/mtk/wifi/mt7615e*.need_reload")
end

function mt7615e_reload(devname)
	os.execute("touch /var/scan_uplink")
    local nixio = require("nixio")
    local mtkwifi = require("mtkwifi")
    local normal_reload = true
    local qsetting = false
    local path, profiles
    local devs, l1parser = mtkwifi.__get_l1dat()
    --nixio.syslog("debug", "mt7615e_reload called!")
	local uci  = require "luci.model.uci".cursor()
    if mtkwifi.exists("/lib/wifi/quick_setting.lua") then
        qsetting = true
        profiles = mtkwifi.search_dev_and_profile()
    end

    -- For one card , all interface should be down, then up
    if not devname then
        for devname, dev in pairs(devs.devname_ridx) do
                mt7615e_down(devname)
        end
        for devname, dev in mtkwifi.__spairs(devs.devname_ridx) do
            if qsetting then
                -- Create devname.last for quick setting
                path = profiles[devname]
                if not mtkwifi.exists("/tmp/mtk/wifi/"..string.match(path, "([^/]+)\.dat")..".applied") then
                    os.execute("cp -f "..path.." "..mtkwifi.__profile_previous_settings_path(path))
                else
                    os.execute("cp -f "..mtkwifi.__profile_applied_settings_path(path)..
                        " "..mtkwifi.__profile_previous_settings_path(path))
                end
            end
            mt7615e_up(devname)
        end
    else
        if qsetting then
            path = profiles[devname]
            normal_reload = quick_settings(devname, path)
        end

        if normal_reload then
            local dev = devs.devname_ridx[devname]
            assert(mtkwifi.exists(dev.init_script))
            local compatname = dev.init_compatible
            for devname, dev in pairs(devs.devname_ridx) do
                if dev.init_compatible == compatname then
                    mt7615e_down(devname)
                end
            end
         for devname, dev in mtkwifi.__spairs(devs.devname_ridx) do
                if dev.init_compatible == compatname then
                    mt7615e_up(devname)
                end
            end
        else mt7615e_up(devname) end
    end
	os.execute("echo mt7615e_reload end > /dev/console")
	os.execute("deal_scan_uplink fix")
	os.execute("rm /var/scan_uplink")
end

function mt7615e_restart(devname)
    local nixio = require("nixio")
    local uci  = require "luci.model.uci".cursor()
    local mtkwifi = require("mtkwifi")
    local devs, l1parser = mtkwifi.__get_l1dat()
    local hwnat_en = uci:get("hwnat","global","enabled")
    --nixio.syslog("debug", "mt7615e_restart called!")

    -- if wifi driver is built-in, it's necessary action to reboot the device
    if mtkwifi.exists("/sys/module/mt_wifi") == false then
        os.execute("echo reboot_required > /tmp/mtk/wifi/reboot_required")
        return
    end

    if devname then
        local dev = devs.devname_ridx[devname]
        assert(mtkwifi.exists(dev.init_script))
        local compatname = dev.init_compatible
        for devname, dev in pairs(devs.devname_ridx) do
            if dev.init_compatible == compatname then
                mt7615e_down(devname)
            end
        end
    else
         for devname, dev in pairs(devs.devname_ridx) do
             mt7615e_down(devname)
         end
    end
    os.execute("rmmod mt_whnat")
    os.execute("/etc/init.d/fwdd stop")
    os.execute("rmmod mtfwd")
    os.execute("rmmod mt_wifi")
    os.execute("rmmod mt7622_mt_wifi")
    os.execute("rmmod mtkhnat")
    if hwnat_en then
        os.execute("rmmod hw_nat")
        os.execute("insmod /lib/modules/ralink/hw_nat.ko")
    end
    os.execute("modprobe mtkhnat")
    os.execute("modprobe mt7622_mt_wifi")
    os.execute("modprobe mt_wifi")
    os.execute("modprobe mtfwd")
    os.execute("/etc/init.d/fwdd start")
    os.execute("modprobe mt_whnat")
    if devname then
        local dev = devs.devname_ridx[devname]
        assert(mtkwifi.exists(dev.init_script))
        local compatname = dev.init_compatible
        for devname, dev in pairs(devs.devname_ridx) do
            if dev.init_compatible == compatname then
                mt7615e_up(devname)
            end
        end
    else
        for devname, dev in pairs(devs.devname_ridx) do
            mt7615e_up(devname)
        end
    end
end

function mt7615e_reset(devname)
    local nixio = require("nixio")
    local mtkwifi = require("mtkwifi")
    --nixio.syslog("debug", "mt7615e_reset called!")
    if mtkwifi.exists("/rom/etc/wireless/mediatek/") then
        os.execute("rm -rf /etc/wireless/mediatek/")
        os.execute("cp -rf /rom/etc/wireless/mediatek/ /etc/wireless/")
        mt7615e_reload(devname)
    else
        nixio.syslog("debug", "mt7615e_reset: /rom"..profile.." missing, unable to reset!")
    end
end

function mt7615e_status(devname)
    return wifi_common_status()
end

function mt7615e_detect(devname)
    local nixio = require("nixio")
    local mtkwifi = require("mtkwifi")
    local factry_mode = mtkwifi.__trim(mtkwifi.read_pipe("nvram get factory_mode"))
    --nixio.syslog("debug", "mt7615e_detect called!### "..devname)
	
    for _,dev in ipairs(mtkwifi.get_all_devs()) do
        local relname = string.format("%s%d%d",dev.maindev,dev.mainidx,dev.subidx)
	local device = string.format("%s.%d.%d",dev.maindev,dev.mainidx,dev.subidx)
	--nixio.syslog("debug", "mt7615e_detect called! "..relname..device)
	mac="004323451234"
	if relname == "MT7915D11" then
		bw="0"
		ifname="ra"
		wifimode="16"
		ssid="MTK_AP_2.4G"
		apcli_ifname="apcli"
		autoch_skip="'12;13'"
		if factry_mode == "0" then
			autoch="0"
			channel="6"
		else
			autoch="3"
			channel="0"
		end
		region="option region 1"
		bandset="option ht_txstream 2\n\toption ht_rxstream 2\n\toption skuenable 1\n\toption skutxpower 100\n\toption percentageenable 1\n\toption rtsthres 2347\n\toption bgprotect 1"
		print([[
config wifi-globals 'globals'
	option Smartconnect '0'
	option GuestIfname 'ra3;rax3'
	option InternetAccessOnly 'true'
	option wps_pbc '1'
	option WPSPin '0'
	
]])
	elseif relname == "MT7915D12" then
		bw="2"
		ifname="rax"
		wifimode="17"
		ssid="MTK_AP_5G"
		apcli_ifname="apclix"
		autoch_skip="'52;56;60;64'"
		if factry_mode == "0" then
			autoch="0"
			channel="36"
		else
			autoch="3"
			channel="0"
		end
		region="option aregion 0"
		bandset="option vht_sgi 1"
	end
		
	if devname == device then
        print([[
config wifi-device ]]..relname.."\n"..[[
	option type mt7615e
	option vendor ralink
	option g256qam 1
	option wifimode ]]..wifimode.."\n"..[[
	option ht_bsscoexist '0;0;0;0'
	option wmm 1
	option ht_gi 1
	]]..bandset.."\n"..[[
	option txpower 100
	option e2paccmode 2
	option country CN
	]]..region.."\n"..[[
	option bandsteering 0
	option txpreamble 1
	option ht_extcha '0;0;0;0'
	option autoch_skip ]]..autoch_skip.."\n"..[[
	option radio 1
	option wpsenable 1
	option wpsindex 0
	option ftsupport '0;0;0;0'
	option bw ]]..bw.."\n"..[[
	option autoch  ]]..autoch.."\n"..[[
	option channel ]]..channel.."\n"..[[
	option wsc_uuid_str 'd1087a18-aae3-b815-3a5b-]]..mac.."'\n"..[[
	option wsc_uuid_e 'd1087a18aae3b8153a5b]]..mac.."'\n"..[[

config wifi-iface ]]..ifname.."0\n"..[[
	option device ]]..relname.."\n"..[[
	option ifname ]]..ifname.."0\n"..[[
	option network lan
	option mode ap
	option disabled 0
	option hidden 0
	option encryption none
	option last_maclist_mode 2
	option maclist_mode 0
	option ssid ]]..ssid.."\n"..[[

config wifi-iface ]]..ifname.."1\n"..[[
	option device ]]..relname.."\n"..[[
	option ifname ]]..ifname.."1\n"..[[
	option network lan
	option mode ap
	option disabled 0
	option hidden 0
	option encryption none
	option ssid ]]..ssid.."_1\n"..[[

config wifi-iface ]]..ifname.."2\n"..[[
	option device ]]..relname.."\n"..[[
	option ifname ]]..ifname.."2\n"..[[
	option network lan
	option mode ap
	option disabled 0
	option hidden 0
	option encryption none
	option ssid ]]..ssid.."_2\n"..[[

config wifi-iface ]]..ifname.."3\n"..[[
	option device ]]..relname.."\n"..[[
	option ifname ]]..ifname.."3\n"..[[
	option network lan
	option mode ap
	option disabled 0
	option hidden 0
	option encryption none
	option ssid ]]..ssid.."_3\n"..[[

config wifi-iface ]]..ifname.."4\n"..[[
	option device ]]..relname.."\n"..[[
	option ifname ]]..ifname.."4\n"..[[
	option network lan
	option mode ap
	option disabled 0
	option hidden 1
	option encryption psk2
	option cipher ccmp
	option key 12345678 
	option ssid ]]..ssid.."_BH\n"..[[

config wifi-iface ]]..apcli_ifname.."0\n"..[[
	option device ]]..relname.."\n"..[[
	option ifname ]]..apcli_ifname.."0\n"..[[
	option network lan
	option mode sta
	option disabled 0
	option apcli_enable 0
	option apcli_ssid ''
	option rootap_bssid '00:00:00:00:00:00'
	option apcli_authmode OPEN
	option apcli_encryptype NONE
	option apcli_wpapsk ''
	option apcli_key1type 1
	option apcli_key1str ''
	option macrepeateren '0']].."\n")
		end
    end
end
