//
// Created by olokr on 07.08.2025.
//

#ifndef CODE_H
#define CODE_H

#include "compiler/compiler.h"

class ICodeInternal : public ICode
{
public:

	virtual ECodeKind_t	GetKind( ) = 0;
	virtual ELoadType_t	GetLoadType( ) = 0;

	virtual const char*	GetPath( ) = 0;

	virtual const char* 	GetCode( ) = 0;
	virtual size_t		GetCodeSize( ) = 0;

	virtual bool		IsMemory( ) = 0;
	virtual bool		IsFile( ) = 0;
	virtual bool		IsValid( ) = 0;

	virtual bool		Init( KeyValues* kv ) = 0;

	virtual bool		LoadFromMomory( const char* pData, size_t size ) = 0;
	virtual bool		LoadFromFile( const char* pFullPath, const char* pPathID) = 0;
};

ICodeInternal* Compiler_CreateCode_CPP( );
ICodeInternal* Compiler_CreateCode_GLSL( );

#endif // CODE_H
