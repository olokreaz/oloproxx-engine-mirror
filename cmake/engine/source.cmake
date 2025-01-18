##############################################################
######################## Source Files ########################
##############################################################


set_src_and_include( SOURCE_ENGINE_KERNEL
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/kernel
                     ${CMAKE_CURRENT_SOURCE_DIR}/include/engine/kernel
                     #[[######################]]
                     core utils engine logger dbg
                     win32consoleio
                     iinterface
                     )