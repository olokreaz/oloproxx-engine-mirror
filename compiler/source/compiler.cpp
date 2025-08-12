//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "compiler/compiler.h"

#include "code.h"

#include <llvm/Support/TargetSelect.h>

class CCompiler : public ICompiler
{
public:
	CCompiler( );
	~CCompiler( ) override;
	void* QueryInterface( const char* pInterfaceName ) override;

	InitReturnVal_t Init( ) override;

	void Shutdown( ) override;

	bool Connect( CreateInterfaceFn factory ) override;
	void Disconnect( ) override;

	ICode*	 LoadFromFile( const char* pPath, const char* pPathId ) override;
	ICode*	 LoadFromMemory( ECodeKind_t kind, const char* pData, size_t size ) override;
	IObject* ToObject( ICode* code ) override;
};

CCompiler::CCompiler( ) {}
CCompiler::~CCompiler( ) {}

void* CCompiler::QueryInterface( const char* pInterfaceName )
{
	if ( !Q_strcmp( pInterfaceName, COMPILER_INTERFACE_VERSION ) )
		return this;
	return NULL;
}

InitReturnVal_t CCompiler::Init( )
{
	extern void __init_llvm_native_target_printer();
	__init_llvm_native_target_printer(  );



	return INIT_OK;
}

void CCompiler::Shutdown( ) {}

bool CCompiler::Connect( CreateInterfaceFn factory )
{
	g_pFullFileSystem = ( IFileSystem* )factory( FILESYSTEM_INTERFACE_VERSION, NULL );
	if ( !g_pFullFileSystem )
		return false;

	return true;
}

void CCompiler::Disconnect( ) { g_pFullFileSystem = NULL; }

ICode* CCompiler::LoadFromFile( const char* pPath, const char* pPathId ) { return nullptr; }

ICode* CCompiler::LoadFromMemory( ECodeKind_t kind, const char* pData, size_t size )
{
	ICodeInternal* code = nullptr;

	switch ( kind )
	{
		case COMPILE_KIND_CPP:	code = Compiler_CreateCode_CPP( ); break;
//		case COMPILE_KIND_GLSL: code = Compiler_CreateCode_GLSL( ); break;
		default: return nullptr;
	}

	if ( !code )
		return nullptr;

	if ( !code->LoadFromMomory( pData, size ) || !code->IsValid( ) )
	{
		Warning( "[CCompiler::LoadFromMemory] Failed to load code from memory\n" );
		delete code;
		return nullptr;
	}

	return code;
}

IObject* CCompiler::ToObject( ICode* code ) { return nullptr; }
