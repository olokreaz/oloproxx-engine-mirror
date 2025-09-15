cmake_minimum_required( VERSION 3.22 )
project( scripts )

find_package( LLVM CONFIG REQUIRED )
find_package( Clang CONFIG REQUIRED )

message(STATUS "LLVM_DIR = ${LLVM_DIR}")
message(STATUS "LLVM_INCLUDE_DIRS = ${LLVM_INCLUDE_DIRS}")
message(STATUS "LLVM_LIBRARY_DIRS = ${LLVM_LIBRARY_DIRS}")

list( APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}" )
include( HandleLLVMOptions )

llvm_map_components_to_libnames( llvm_lib
                                 aggressiveinstcombine
                                 analysis
                                 asmparser
                                 asmprinter
                                 binaryformat
                                 bitreader
                                 bitwriter
                                 codegen
                                 core
                                 coroutines
                                 coverage
                                 debuginfocodeview
                                 debuginfodwarf
                                 debuginfogsym
                                 debuginfomsf
                                 debuginfopdb
                                 demangle
                                 frontendopenmp
                                 fuzzmutate
                                 irreader
                                 instrumentation
                                 instcombine
                                 interpreter
                                 ipo
                                 jitlink
                                 linker
                                 lto
                                 mc
                                 mcdisassembler
                                 mcjit
                                 objcarcopts
                                 object
                                 option
                                 orcjit
                                 orcshared
                                 orctargetprocess
                                 passes
                                 profiledata
                                 remarks
                                 runtimedyld
                                 scalaropts
                                 selectiondag
                                 support
                                 tablegen
                                 target
                                 textapi
                                 transformutils
                                 vectorize
                                 windowsmanifest
                                 xray
                                 native
                                 nativecodegen
                                 )

# Платформо-зависимые библиотеки для x86/x86_64
llvm_map_components_to_libnames( llvm_x64_lib
                                 x86asmparser
                                 x86codegen
                                 x86desc
                                 x86disassembler
                                 x86info
                                 # x86utils
                                 )

set( clang_lib
     clangAnalysis
     clangAnalysisFlowSensitive
     clangAnalysisFlowSensitiveModels
     clangAPINotes
     clangAST
     clangASTMatchers
     clangBasic
     clangCodeGen
     clangCrossTU
     clangDependencyScanning
     clangDirectoryWatcher
     clangDriver
     clangDynamicASTMatchers
     clangEdit
     clangExtractAPI
     clangFormat
     clangFrontend
     clangFrontendTool
     clangHandleCXX
     clangHandleLLVM
     clangIndex
     clangIndexSerialization
     clangInterpreter
     clangLex
     clangParse
     clangRewrite
     clangRewriteFrontend
     clangSema
     clangSerialization
     clangStaticAnalyzerCheckers
     clangStaticAnalyzerCore
     clangStaticAnalyzerFrontend
     clangSupport
     clangTooling
     clangToolingASTDiff
     clangToolingInclusions
     clangToolingInclusionsStdlib
     clangToolingRefactoring
     clangToolingSyntax
     clangTransformer
     )

set_src_and_include( SOURCE
                     ${CMAKE_CURRENT_SOURCE_DIR}/source/
                     ${PUBLIC_DIR}/script
                     llvm_pch
                     
                     scriptmgr
                     )

create_target( TARGET_NAME scripts
               TARGET_TYPE dll
               NAME scripts
               VERSION 1 0 0
               SOURCE ${SOURCE}
               INSTALL_DIR bin
               INCLUDE_PUBLIC ${PUBLIC_DIR}/
               INCLUDE_PRIVATE
                        ${CLANG_INSTALL_PREFIX}/include
                        ${LLVM_INSTALL_PREFIX}/include
                        ${PUBLIC_DIR}/compiler
                        ${PUBLIC_DIR}/tier0
                        ${PUBLIC_DIR}/tier1
                        ${PUBLIC_DIR}/tier2
                        ${PUBLIC_DIR}/tier3
               DEFINES ${LLVM_DEFINITIONS}
               LIBS
               PRIVATE tier0 tier1 tier2 tier3 appframework
               PRIVATE ${llvm_lib} ${llvm_x64_lib} ${clang_lib}
               )

target_include_directories( scripts PRIVATE ${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
target_compile_definitions( scripts PRIVATE ${LLVM_DEFINITIONS} )

target_link_directories( scripts PRIVATE "${LLVM_CMAKE_DIR}/lib" )
