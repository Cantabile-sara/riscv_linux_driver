savedcmd_quard_star_dma_drv.mod := printf '%s\n'   quard_star_dma_drv.o | awk '!x[$$0]++ { print("./"$$0) }' > quard_star_dma_drv.mod
