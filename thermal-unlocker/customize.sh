#!/system/bin/sh
set_perm "$MODPATH/service.sh" 0 0 0755
set_perm "$MODPATH/module.prop" 0 0 0644
set_perm "$MODPATH/cpu_clock_limit.conf" 0 0 0644
ui_print "SD685 Thermal Unlocker & CPU Clock installed."
ui_print "Reboot to apply CPU clock limits."
