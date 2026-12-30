savedcmd_my_test_dev.mod := printf '%s\n'   my_test_dev.o | awk '!x[$$0]++ { print("./"$$0) }' > my_test_dev.mod
