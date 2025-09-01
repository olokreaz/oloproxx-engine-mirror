//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "scirpt/scriptmgr.h"

#include "KeyValues.h"

class CScriptMgr : public scripts::IScriptMgr
{
public:
	CScriptMgr( );
	~CScriptMgr( ) override;
	void* QueryInterface( const char* pInterfaceName ) override;

	InitReturnVal_t Init( ) override;

	void Shutdown( ) override;

	bool Connect( CreateInterfaceFn factory ) override;
	void Disconnect( ) override;

	scripts::ScriptHandle_t LoadScript( KeyValues* opts ) override;
	void*			Lookup( scripts::ScriptHandle_t module, const char* symbolName ) override;

	void			RegistrateInterfaceScript( const char* name, const char* decl ) override;
};

void* CScriptMgr::Lookup( scripts::ScriptHandle_t module, const char* symbolName ) { return nullptr; }
void  CScriptMgr::RegistrateInterfaceScript( const char* name, const char* decl ) {}
CScriptMgr::CScriptMgr( ) {}
CScriptMgr::~CScriptMgr( ) {}

void* CScriptMgr::QueryInterface( const char* pInterfaceName )
{
	if ( !Q_strcmp( pInterfaceName, COMPILER_INTERFACE_VERSION ) )
		return this;
	return NULL;
}

InitReturnVal_t CScriptMgr::Init( )
{
	// extern void __init_llvm_printer();
	// __init_llvm_printer(  );

	return INIT_OK;
}

void CScriptMgr::Shutdown( ) {}

bool CScriptMgr::Connect( CreateInterfaceFn factory )
{
	g_pFullFileSystem = ( IFileSystem* )factory( FILESYSTEM_INTERFACE_VERSION, NULL );
	if ( !g_pFullFileSystem )
		return false;

	return true;
}

void CScriptMgr::Disconnect( ) { g_pFullFileSystem = NULL; }

scripts::ScriptHandle_t CScriptMgr::LoadScript( KeyValues* opts ) { return nullptr; }
