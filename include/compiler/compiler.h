//
// Created by olokr on 05.08.2025.
//

#ifndef COMPILER_H
#define COMPILER_H

#include "appframework/IAppSystem.h"
#include "filesystem.h"
#include "tier1/interface.h"

#include "tier1/utlbuffer.h"

#define COMPILER_INTERFACE_VERSION "Compiler001"


enum ECodeKind_t
{
	COMPILE_KIND_UNKNOWN = -1,
	COMPILE_KIND_CPP,
	COMPILE_KIND_GLSL,
	COMPILE_KIND_COUNT,
};

enum ELoadType_t
{
	LOAD_TYPE_UNKNOWN = 0,
	LOAD_TYPE_FILE,
	LOAD_TYPE_MEMORY,
	LOAD_TYPE_COUNT,
};

abstract_class IExecutable
{

};

abstract_class IObject
{

};

abstract_class ICode
{
	public:

	// NOTE: Base code information
	virtual ECodeKind_t GetKind() = 0;

	virtual ELoadType_t GetLoadType() = 0;
	virtual bool IsMemory() = 0;
	virtual bool IsFile() = 0;

	virtual const char* GetPath() = 0;

	virtual const char* GetCode() = 0;
	virtual size_t GetCodeSize() = 0;

	virtual bool IsValid() = 0;
};

abstract_class ICompiler : IAppSystem
{
public:
	// cotr
	ICompiler( ) {}
	virtual ~ICompiler( ) {}

	// IAppSystem
	virtual void* QueryInterface( const char* pInterfaceName ) = 0;

	virtual InitReturnVal_t Init( ) = 0;
	virtual void Shutdown( ) = 0;

	virtual bool Connect( CreateInterfaceFn factory ) = 0;
	virtual void Disconnect( ) = 0;

	// Load code
	virtual ICode* LoadFromFile(const char* pPath, const char *pPathId) = 0;
	virtual ICode* LoadFromMemory( ECodeKind_t kind, const char* pData, size_t size ) = 0;

	// Compilation/Assembling
	virtual IObject* ToObject( ICode * code ) = 0;
	virtual IExecutable* ToExecutable( IObject ** objects, size_t count ) = 0;


};



#endif	  // COMPILER_H
