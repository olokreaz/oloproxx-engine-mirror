//
// Created by olokr on 05.08.2025.
//

#ifndef COMPILER_H
#define COMPILER_H

#include "appframework/IAppSystem.h"
#include "filesystem.h"
#include "tier1/interface.h"

#include "tier1/utlbuffer.h"
#include "appframework/IAppSystem.h"

class KeyValues;

#define __UNLOCK_GUARD
#define USE_NAMESPACE_TIER1
#include "smartptr.h"

#define COMPILER_INTERFACE_VERSION "ScriptMgr001"

struct ScriptInterfaceDesc_t
{
	const char* name;
	const char* decl;
};

#define DECLARE_SCRIPT_INTERFACE(NAME, DECL) \
static const ScriptInterfaceDesc_t NAME##_desc = { #NAME, "struct " #DECL }; \
struct DECL

DECLARE_SCRIPT_INTERFACE(ChatFilter,
ChatFilter {
    virtual bool Filter(const char* msg) = 0;
});

namespace scripts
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
		//   "$code"                 "bool filter(const char* msg, CSteamID usrID) {...}\m void main(void count, void**) { extern void
		//   c_api_observer_reg(void*, const char*); c_api_observer_reg(&filter, "chat_entry"); }"
		//   "$path"                 "filter.c"
		//   "$type"                 "observer"
		//   "$group"                "chat"
		// }
		//=============================================================================//
		virtual ScriptHandle_t LoadScript(KeyValues* opts) = 0;
		virtual void* Lookup(ScriptHandle_t module, const char* symbolName) = 0;

		//=============================================================================//
		// RegistrateInterfaceScript - подгрузка динамического интерфейса для скрипат
		//
		// ScriptMgr_DeclareScriptInterface( NAME, {decl} )
		//
		//
		//
		//=============================================================================//
		virtual void RegistrateInterfaceScript(const char* name, const char* decl) = 0;

	};

}



#endif	  // COMPILER_H
