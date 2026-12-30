savedcmd_quard_star_net_drv.mod := printf '%s\n'   quard_star_net_drv.o | awk '!x[$$0]++ { print("./"$$0) }' > quard_star_net_drv.mod
