//
// Created by olokr on 05.08.2025.
//

#ifndef COMPILER_H
#define COMPILER_H

#include "appframework/IAppSystem.h"

#include "scirpt/scriptinterface.h"

#define SCRIPTMGR_INTERFACE_VERSION "ScriptMgr001"

FORWARD_DECLARE_HANDLE( ScriptHandle_t );
#define SCRIPT_HANDLE_INVALID ((ScriptHandle_t)0)

enum EScriptKind
{
	SCRIPT_KIND_SYMBOL = 0,
	SCRIPT_KIND_INTERFACE,
};
enum EScriptLoadType_t
{
	LOAD_TYPE_MEMORY = 0,
	LOAD_TYPE_FILE,
};

abstract_class IScriptMgr : IAppSystem
{
public:
	// cotr
	IScriptMgr( ) {}
	virtual ~IScriptMgr( ) {}

	virtual ScriptHandle_t LoadFromFile( const char* pPath, const char* pPathID, const char* pScriptInterface = nullptr ) = 0;
	virtual void*	       Lookup( ScriptHandle_t module, const char* symbolName )					      = 0;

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
