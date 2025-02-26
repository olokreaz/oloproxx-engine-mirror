cmake_minimum_required( VERSION 3.22 )
project( tier1 )


if ( NOT DEFINED TIER1_LIB_TYPE )
	if ( DEFINED TIIER0_SHARED )
		set( TIER1_LIB_TYPE "shared" )
	else ()
		set( TIER1_LIB_TYPE "static" )
	endif ()
endif ()


set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/tier1
                     bitbuf
                     byteswap
                     characterset
                     checksum_crc
                     checksum_md5
                     checksum_sha1
                     commandbuffer
                     convar
                     datamanager
                     diff
                     fileio
                     generichash
                     ilocalize
                     interface
                     KeyValues
                     keyvaluesjson
                     kvpacker
                     lzmaDecoder
                     lzss
                     mempool
                     memstack
                     NetAdr
                     newbitbuf
                     pathmatch
                     pathmatch_casefolding
                     processor_detect
                     #                     processor_detect_linux
                     qsort_s
                     rangecheckedvar
                     reliabletimer
                     snappy
                     snappy-internal
                     snappy-sinksource
                     sparsematrix
                     splitstring
                     stringpool
                     strtools
                     strtools_unicode
                     tier1
                     tokenreader
                     undiff
                     uniqueid
                     utlbinaryblock
                     utlbuffer
                     utlbufferutil
                     utlstring
                     utlsymbol
                     )

create_target( TARGET_NAME tier1
               TARGET_TYPE "lib"
               NAME tier1
               VERSION 1 0 0
               SOURCE ${SOURCE} ${BASE_DIR}/utils/lzma/C/LzmaDec.c
               INCLUDE_PUBLIC ${PUBLIC_DIR}
               INCLUDE_PRIVATE ${PUBLIC_DIR}/tier1 ${PUBLIC_DIR}/tier0
               LIBS #[[tier0]] RPCRT4
               DEFINES PUBLIC UTLMEMORY_TRACK
               )

#ignoring -Wregister
target_compile_options( tier1 PRIVATE
                        -Wno-register
                        )

#target_sources( tier1 PRIVATE
#
#                )