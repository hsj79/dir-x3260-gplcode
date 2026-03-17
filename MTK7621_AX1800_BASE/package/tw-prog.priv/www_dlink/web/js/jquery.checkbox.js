/* gitbranch:special/DIR-X3260_1.00a $ Revision:1647326 $ Date:2021-03-19_11:37:53 $ */
/*!
 * jQuery Checkbox Plugin v1.0.0
 *
 * Copyright 2013 jumi
 * Released under the MIT license
 */
!function(e){var t="mousedown",a="mouseup mouseout",n="click";e(document).ready((function(){void 0!==jQuery.mobile&&1==jQuery.mobile.support.touch&&(n="tap",t="touchstart",a="touchend")})),e.fn.checkbox=function(){!function(o){var s='<label for="'+o.attr("id")+'"></label>',c='<span class="chkbox_disabled">'+I18N("j","Disabled")+'</span><span class="chkbox_enabled">'+I18N("j","Enabled")+"</span>";(s=e(s)).on(t,(function(t){e(this).addClass("active")})),s.on(a,(function(t){t.preventDefault(),e(this).removeClass("active")})),s.on(n,(function(t){t.preventDefault(),t=e(this).attr("for"),(t=e("#"+t)).trigger("click")})),o.addClass("chkbox"),o.after(s.append(c))}(this)}}(jQuery);