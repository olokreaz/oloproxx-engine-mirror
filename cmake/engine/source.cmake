##############################################################
######################## Source Files ########################
##############################################################


set_src_and_include( SOURCE_ENGINE_KERNEL
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/kernel
                     ${CMAKE_CURRENT_SOURCE_DIR}/include/engine/kernel
                     #[[######################]]
                     #
                     platform #[[Win32 Implemented | Linux no Implemented]]
                     iinterface
                     win32consoleio commandline
                     filesystem
                     core utils scope
                     logger dbg reporter
                     engine scheduler threading
                     )