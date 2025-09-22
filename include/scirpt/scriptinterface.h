//
// Created by olokr on 06.09.2025.
//

#ifndef OLOPROXX_ENGINE_SCRIPTINTERFACE_H
#define OLOPROXX_ENGINE_SCRIPTINTERFACE_H

class ScriptInterfaceReg
{
public:
	ScriptInterfaceReg(const char* pName, const char* pDecl)
	{
		name = pName;
		decl = pDecl;
		m_pNext = s_pInterfaceRegs;
		s_pInterfaceRegs = this;
	}

	~ScriptInterfaceReg() {};

public:
	const char* name;
	const char* decl;

	ScriptInterfaceReg* m_pNext; // For the global list
	inline static ScriptInterfaceReg* s_pInterfaceRegs = 0;
};

#define DECLARE_SCRIPT_INTERFACE( NAME, DECL )                                                                                                                 \
	static const ScriptInterfaceReg	      NAME##_desc( #NAME, "struct " #NAME " " #DECL );                                                                 \
	struct NAME : public IScriptInterface DECL

class IScriptInterface
{
public:
	virtual const char* GetName( )	      = 0;
	virtual const char* GetDescription( ) = 0;

	virtual ~IScriptInterface( ) {}
};

#endif	  // OLOPROXX_ENGINE_SCRIPTINTERFACE_H
