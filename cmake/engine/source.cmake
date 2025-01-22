##############################################################
######################## Source Files ########################
##############################################################


set_src_and_include( SOURCE_ENGINE_KERNEL
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/kernel
                     ${CMAKE_CURRENT_SOURCE_DIR}/include/engine/kernel
                     #[[######################]]
                     # INTERFACES
                     iinterface
                     win32consoleio
                     filesystem
                     core utils
                     logger dbg
                     engine
                     )