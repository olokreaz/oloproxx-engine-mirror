//
// Created by olokr on 06.09.2025.
//

#ifndef OLOPROXX_ENGINE_SCRIPTINTERFACE_H
#define OLOPROXX_ENGINE_SCRIPTINTERFACE_H

struct ScriptInterfaceDesc_t
{
	const char* name;
	const char* decl;
};

#define DECLARE_SCRIPT_INTERFACE( NAME, DECL )                                                                                                                \
	static const ScriptInterfaceDesc_t		   NAME##_desc = { #NAME, "struct " #NAME " " #DECL };                                                 \
	struct NAME : public api::script::IScriptInterface DECL

namespace api::script
{
	class IScriptInterface
	{
	public:
		virtual const char* GetName( )	      = 0;
		virtual const char* GetDescription( ) = 0;

		virtual ~IScriptInterface( ) {}
	};
}    // namespace api::script

#endif	  // OLOPROXX_ENGINE_SCRIPTINTERFACE_H
