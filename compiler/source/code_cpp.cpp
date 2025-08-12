//
// Created by olokr on 07.08.2025.
//

#include "code.h"

// #include <clang/Frontend/CompilerInstance.h>
// #include <clang/Frontend/CompilerInvocation.h>
//
// #include <clang/Frontend/FrontendActions.h>
// #include <clang/Frontend/PreprocessorOutputOptions.h>
// #include <clang/Lex/PreprocessorOptions.h>

// NOTE: This must be the last file included!
#include "tier0/memdbgon.h"

// #include <llvm/Support/TargetSelect.h>

// clang::CompilerInstance* g_pCI = NULL;

void __init_llvm_native_target_printer( )
{
	// llvm::InitializeNativeTarget( );
	// llvm::InitializeNativeTargetAsmParser( );
	// llvm::InitializeNativeTargetAsmPrinter( );
}

class CCodeC_CPP : public ICodeInternal
{
public:
	CCodeC_CPP( ) {}
	~CCodeC_CPP( ) {}

	ECodeKind_t GetKind( ) override { return COMPILE_KIND_CPP; }
	ELoadType_t GetLoadType( ) override;

	const char* GetPath( ) override;

	const char* GetCode( ) override;
	size_t	    GetCodeSize( ) override;

	bool IsMemory( ) override;
	bool IsFile( ) override;
	bool IsValid( ) override;

	bool Init( KeyValues* kv ) override;

	bool LoadFromMomory( const char* pData, size_t size ) override;
	bool LoadFromFile( const char* pFullPath, const char* pPathID ) override;

private:
	// clang::CompilerInstance* m_pCI;
};

ELoadType_t CCodeC_CPP::GetLoadType( ) { return { }; }

const char* CCodeC_CPP::GetPath( ) { return nullptr; }

const char* CCodeC_CPP::GetCode( ) { return nullptr; }
size_t	    CCodeC_CPP::GetCodeSize( ) { return 0; }

bool CCodeC_CPP::LoadFromMomory( const char* pData, size_t size ) { return false; }
bool CCodeC_CPP::LoadFromFile( const char* pFullPath, const char* pPathID ) { return false; }

bool CCodeC_CPP::Init( KeyValues* kv )
{
	// std::shared_ptr<clang::CompilerInvocation> pInvocation = std::make_shared<clang::CompilerInvocation>( );
	// {
	// 	auto& diagOpts = pInvocation->getDiagnosticOpts( );
	// 	diagOpts.ShowColors	 = 0;
	// 	diagOpts.Pedantic	 = true;
	// 	diagOpts.ShowCarets	 = true;
	// 	diagOpts.ShowLine	 = true;
	// 	diagOpts.ShowLineNumbers = true;
	// 	diagOpts.UseANSIEscapeCodes = false;
	// }

	return false;
}

bool CCodeC_CPP::IsFile( ) { return false; }
bool CCodeC_CPP::IsMemory( ) { return false; }
bool CCodeC_CPP::IsValid( ) { return false; }

// ===========================================================
// Allocate Code for C/CPP
// ===========================================================
ICodeInternal* Compiler_CreateCode_CPP( ) { return new CCodeC_CPP( ); }
