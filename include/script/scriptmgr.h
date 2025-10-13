//
// Created by olokr on 05.08.2025.
//

#ifndef COMPILER_H
#define COMPILER_H

#include "appframework/IAppSystem.h"

#include "script/scriptinterface.h"

#define SCRIPTMGR_INTERFACE_VERSION "ScriptMgr001"

FORWARD_DECLARE_HANDLE( ScriptHandle_t );
#define SCRIPT_HANDLE_INVALID ((ScriptHandle_t)-1)


enum EScriptLoadFalgs
{
	// Load script from code and cache (convert to dll), and/or load dll directly
	SCRIPT_LOAD_WITH_CACHE = 1 << 0,

	// Load and verify the signature. If the signature is invalid, we unload it and show a dialog box. If already in the game, if on the loading stage, we throw an error.
	SCRIPT_LOAD_VALIDATE_SIG = 1 << 1,

	// Load
	SCRIPT_LOAD_INTERFACE = 1 << 2
};

enum EScriptStageFlag
{
	// Script is loaded (not ready to execute)
	SCRIPT_STAGE_LOADED = 1 << 0,

	// Script is ready to execute
	SCRIPT_STAGE_READY_TO_EXECUTE = 1 << 1,
};

abstract_class IScriptMgr : IAppSystem
{
public:
	// cotr
	IScriptMgr( ) {}
	virtual ~IScriptMgr( ) {}

	virtual ScriptHandle_t LoadFromFile( const char* pPath, const char* pPathID, const char* pScriptInterface = nullptr ) = 0;
	virtual void* Lookup( ScriptHandle_t module, const char* symbolName )					      = 0;

	//=============================================================================//
	// RegistrateInterfaceScript - подгрузка динамического интерфейса для скрипат
	// ScriptMgr_DeclareScriptInterface( NAME, {decl} )
	//
	//=============================================================================//
	virtual void  RegistrateInterfaceScript( const char* name, const char* decl )	   = 0;
	virtual void* RequestInterfaceInstance( const char* name, ScriptHandle_t hScript ) = 0;

	template<typename TInterface> TInterface* FactoryInterface(const char* pPath)
	{

	}

};

extern IScriptMgr* g_pScriptMgr;


#endif	  // COMPILER_H
