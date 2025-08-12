find_package( LLVM CONFIG REQUIRED )
find_package( Clang CONFIG REQUIRED )

list( APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}" )
include( HandleLLVMOptions )
add_definitions( ${LLVM_DEFINITIONS} )

llvm_map_components_to_libnames( LLVM_ALL_LIB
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
llvm_map_components_to_libnames( LLVM_X86_64_LIB
                                 x86asmparser
                                 x86codegen
                                 x86desc
                                 x86disassembler
                                 x86info
                                 x86utils
                                 )

set( CLANG_LIBS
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

set( LLVM_ALL_LIB ${LLVM_ALL_LIB} ${LLVM_X86_64_LIB} )
set( CLANG_ALL_LIB ${CLANG_LIBS} ${LLVM_ALL_LIB} )

#add_library( clang_libs INTERFACE )
#target_link_libraries( clang_libs INTERFACE ${CLANG_LIBS} ${LLVM_ALL_LIB} ${LLVM_X86_64_LIB} )

#add_library( llvm_libs INTERFACE )
#target_link_libraries( llvm_libs INTERFACE ${LLVM_ALL_LIB} ${LLVM_X86_64_LIB} )