//
// Created by olokr on 05.08.2025.
//

#ifndef COMPILER_H
#define COMPILER_H

#include "appframework/IAppSystem.h"

#include "scirpt/scriptinterface.h"

class KeyValues;

#define __UNLOCK_GUARD
#define USE_NAMESPACE_TIER1
#include "tier1/smartptr.h"

#define SCRIPTMGR_INTERFACE_VERSION "ScriptMgr001"

namespace tier3::scripts
{

	enum class EKind
	{
		SCRIPT_KIND_C,
		SCRIPT_KIND_CPP
	};
	enum class ELoadType_t
	{
		LOAD_TYPE_MEMORY = 0,
		LOAD_TYPE_FILE,
	};

	FORWARD_DECLARE_HANDLE( ScriptHandle_t );

	abstract_class IScriptMgr : IAppSystem
	{
		public:
		// cotr
		IScriptMgr( ) {}
		virtual ~IScriptMgr( ) {}

		// IAppSystem
		virtual void* QueryInterface( const char* pInterfaceName ) = 0;

		virtual InitReturnVal_t Init( ) = 0;
		virtual void Shutdown( ) = 0;

		virtual bool Connect( CreateInterfaceFn factory ) = 0;
		virtual void Disconnect( ) = 0;

		//=============================================================================//
		// LoadScript – Load script code, either from a file or from memory
		// {
		//   "$code"                 "bool filter(const char* msg, CSteamID usrID) {...}\m void init() { extern void c_api_observer_reg(void*, const char*); c_api_observer_reg(&filter, "chat_entry"); }"
		//   "$name"                 "filter"
		//    or
		//   "$path"                 "filter.c"
		// }
		//=============================================================================//
		virtual ScriptHandle_t LoadScript(KeyValues* opts) = 0;
		virtual void UnloadScript(ScriptHandle_t handle) = 0;
		virtual ScriptHandle_t FindScript(const char* scriptname) = 0;

		virtual void* Lookup(ScriptHandle_t module, const char* symbolName) = 0;

		//=============================================================================//
		// RegistrateInterfaceScript - подгрузка динамического интерфейса для скрипат
		// ScriptMgr_DeclareScriptInterface( NAME, {decl} )
		//
		//=============================================================================//
		virtual void RegistrateInterfaceScript(const char* name, const char* decl) = 0;
		virtual void FindInterface(const char* name) = 0;

		//=============================================================================//
		// Include options
		//=============================================================================//
		virtual void AddVirtualHeader(const char* path, const char* code) = 0;

	};

}



#endif	  // COMPILER_H
