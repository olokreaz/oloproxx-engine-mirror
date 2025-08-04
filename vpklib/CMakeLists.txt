cmake_minimum_required( VERSION 3.22 )
project( vpklib )

#set_src_and_include( SOURCE
#                     ./
#                     ${PUBLIC_DIR}/vpklib
#                     )

create_target( TARGET_NAME vpklib
               TARGET_TYPE "lib"
               NAME vpklib
               VERSION 1 0 0
               SOURCE ${BASE_DIR}/common/simplebitstring.cpp packedstore.cpp
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/vpklib ${PUBLIC_DIR}/tier0 ${PUBLIC_DIR}/tier1
               INCLUDE
               LIBS tier0 tier1
               )


