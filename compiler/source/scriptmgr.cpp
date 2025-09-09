//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//



namespace std
{
	using byte = unsigned char;
}

#include <clang/Basic/DiagnosticOptions.h>
#include <clang/Basic/FileManager.h>
#include <clang/Basic/LangOptions.h>
#include <clang/Basic/SourceManager.h>
#include <clang/Basic/TargetInfo.h>

#include <clang/Frontend/CompilerInstance.h>
#include <clang/Frontend/CompilerInvocation.h>
#include <clang/Frontend/FrontendActions.h>
#include <clang/Frontend/PreprocessorOutputOptions.h>
#include <clang/Frontend/TextDiagnosticPrinter.h>
#include <clang/Frontend/Utils.h>

#include <clang/Lex/HeaderSearchOptions.h>
#include <clang/Lex/PreprocessorOptions.h>

#include <clang/CodeGen/CodeGenAction.h>

#include <llvm/ADT/StringMap.h>
#include <llvm/Support/InitLLVM.h>
#include <llvm/Support/MemoryBuffer.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/VirtualFileSystem.h>

#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>

#include <llvm/ExecutionEngine/Orc/COFFVCRuntimeSupport.h>
#include <llvm/ExecutionEngine/Orc/ThreadSafeModule.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include "scirpt/scriptmgr.h"

#include "KeyValues.h"
#include "tier1.h"
#include "tier2.h"
#include "tier3/tier3.h"
#include "filesystem.h"
#include "utlbuffer.h"
#include "utlbufferutil.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "memdbgon.h"

#define SCRIPTMGR_LOCK( ) AUTO_LOCK( m_Mutex )

struct ExecuteModule_t
{
	llvm::orc::ThreadSafeModule TSM;
};

struct ModuleScript_t
{
	CUtlString		       m_Name;
	CUtlString		       m_Type;
	CUtlString		       m_Group;
	CLockPtr< llvm::MemoryBuffer > m_Code;
	ExecuteModule_t		       m_Execute;
};

static clang::CompilerInvocation gs_CInv;

class CScriptMgr : public CTier3AppSystem< tier3::scripts::IScriptMgr >
{
	typedef CTier3AppSystem< tier3::scripts::IScriptMgr > BaseClass;

public:
	CScriptMgr( );
	~CScriptMgr( ) override;
	void*		QueryInterface( const char* pInterfaceName ) override;

	InitReturnVal_t Init( ) override;
	void Shutdown( ) override;

	bool Connect( CreateInterfaceFn factory ) override;
	void Disconnect( ) override;

	//=============================================================================//
	// LoadScript – Load script code, either from a file or from memory
	// {
	//   "$code"                 "bool filter(const char* msg, CSteamID usrID) {...}\m void init() { extern void c_api_observer_reg(void*, const char*);
	//   c_api_observer_reg(&filter, "chat_entry"); }"
	//   "$name"                 "filter"
	//    or
	//   "$path"                 "filter.c"
	//   // options params
	//   "$type"                 "observer"
	//   "$group"                "chat"
	// }
	//=============================================================================//
	tier3::scripts::ScriptHandle_t LoadScript( KeyValues* opts ) override;
	void			UnloadScript( tier3::scripts::ScriptHandle_t handle ) override {}

	tier3::scripts::ScriptHandle_t FindScript( const char* scriptname ) override { return nullptr; }

	void			FindInterface( const char* name ) override {}

	void* Lookup( tier3::scripts::ScriptHandle_t module, const char* symbolName ) override;

	void AddVirtualHeader( const char* path, const char* code ) override {}

	void RegistrateInterfaceScript( const char* name, const char* decl ) override;

private:
	ModuleScript_t* LoadFromMemory( const char* pData, const char* name );
	ModuleScript_t* LoadFromFile( const char* filename );

private:
	CUtlVector< ModuleScript_t > m_Scripts;
	CThreadFastMutex	     m_Mutex;
};

static CScriptMgr g_ScriptMgr;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR_WITH_NAMESPACE( CScriptMgr, tier3::scripts::, IScriptMgr, SCRIPTMGR_INTERFACE_VERSION, g_ScriptMgr );

CScriptMgr::CScriptMgr( ) {}
CScriptMgr::~CScriptMgr( ) {}

void* CScriptMgr::QueryInterface( const char* pInterfaceName )
{
	if ( !Q_strcmp( pInterfaceName, SCRIPTMGR_INTERFACE_VERSION ) )
		return this;
	return NULL;
}

static clang::CompilerInvocation g_CInvocation; 

static CLockPtr<clang::CompilerInstance> s_GenerateCompilerInstance()
{
	auto* CI = new clang::CompilerInstance();
	CI->getInvocation(  ) = g_CInvocation;
}

InitReturnVal_t CScriptMgr::Init( )
{
	SCRIPTMGR_LOCK( );
	llvm::InitializeNativeTarget( );
	llvm::InitializeNativeTargetAsmParser( );
	llvm::InitializeNativeTargetAsmPrinter( );

	std::string err;
	if (llvm::sys::DynamicLibrary::LoadLibraryPermanently( nullptr, &err ))
		Warning("bad call sys::DynamicLibrary::LoadLibraryPermanently: %s\n", err.c_str());

	auto& CI = g_CInvocation;
	{ // TargetOpts
		auto& TO = CI.getTargetOpts();
		TO.Triple = llvm::sys::getDefaultTargetTriple();
		TO.CPU = std::string(llvm::sys::getHostCPUName());

		TO.Features.clear();

		if ( llvm::StringMap< bool > hostFeatures = llvm::sys::getHostCPUFeatures( ); !hostFeatures.empty( ) )
			for ( const auto& f : hostFeatures )
				TO.Features.emplace_back( ( f.getValue( ) ? "+" : "-" ) + std::string( f.getKey( ) ) );
	}

	{
		auto& LangOpts = CI.getLangOpts();
		LangOpts.CPlusPlus = true;
		LangOpts.CPlusPlus26 = true;
		LangOpts.CXXABI = clang::TargetCXXABI::Microsoft;
		LangOpts.CXXExceptions = false;
		clang::FrontendOptions& FE = CI.getFrontendOpts();
		FE.ProgramAction = clang::frontend::EmitLLVMOnly;
	}

	{
		auto& CG = CI.getCodeGenOpts();
		CG.CodeModel = "large";
		CG.setDebugInfo( llvm::codegenoptions::NoDebugInfo );
		CG.DataSections = true;
		CG.FunctionSections = true;
	}

	{

	}





	return INIT_OK;
}

void CScriptMgr::Shutdown( ) { SCRIPTMGR_LOCK( ); }

bool CScriptMgr::Connect( CreateInterfaceFn factory )
{
	SCRIPTMGR_LOCK( );
	ConnectTier1Libraries( &factory, 1 );
	ConnectTier2Libraries( &factory, 1 );

	return true;
}

void CScriptMgr::Disconnect( )
{
	DisconnectTier2Libraries( );
	DisconnectTier1Libraries( );
}


// compilation

tier3::scripts::ScriptHandle_t CScriptMgr::LoadScript( KeyValues* opts )
{
	using tier3::scripts::ScriptHandle_t;
	const char* name = opts->GetString( "$name" );
	const char* filename = opts->GetString( "$filename" );

	if ( ( !name && !filename ) || ( name && filename ) )
	{
		if ( name && filename )
			DevWarning( "Can't load name: %s or filename: %s - load all options", name, filename );
		DebuggerBreakIfDebugging( );
		return nullptr;
	}

	ModuleScript_t* module = nullptr;

	if ( name )
		module = LoadFromMemory( opts->GetString( "$code" ), name );
	else
		module = LoadFromFile( filename );

	module->m_Type = opts->GetString( "$type" );
	module->m_Group = opts->GetString( "$group" );

	module->m_Execute = { };

	return nullptr;
}

void* CScriptMgr::Lookup( tier3::scripts::ScriptHandle_t module, const char* symbolName ) { return nullptr; }

void CScriptMgr::RegistrateInterfaceScript( const char* name, const char* decl ) {}

ModuleScript_t* CScriptMgr::LoadFromMemory( const char* pData, const char* name )
{
	SCRIPTMGR_LOCK( );
	ModuleScript_t* module = m_Scripts.AddToTailGetPtr( );
	module->m_Name = name;
	module->m_Code = CLockPtr(llvm::MemoryBuffer::getMemBufferCopy( pData, name ).release( ));

	return module;
}

ModuleScript_t* CScriptMgr::LoadFromFile( const char* filename )
{
	SCRIPTMGR_LOCK( );
	int idx;
	ModuleScript_t* h = &m_Scripts[ idx = m_Scripts.AddToTail( ) ];
	h->m_Name	= filename;

	const auto fs = g_pFullFileSystem;

	auto fh = fs->Open( filename, "rb", "SCRIPTS" );
	if ( !fs->IsOk( fh ) )
	{
		h = NULL;
		m_Scripts.FastRemove( idx );

		DevWarning( "Can't load file: %s", filename );
		return nullptr;
	}

	auto size = fs->Size( fh );
	void* buffer = malloc( size + 1 );
	fs->Read( buffer, size, fh );
	((char*)buffer)[size] = '\0';
	fs->Close( fh );
	fh = FILESYSTEM_INVALID_HANDLE;

	h->m_Code = CLockPtr(llvm::MemoryBuffer::getMemBuffer( (const char*)buffer, filename ).release(  ));

	free( buffer );

	 DevLog( "Load script from file: %s", filename );

	return h;
}

// TODO: добавь биндиг с C/C++ интерфейсом

DECLARE_SCRIPT_INTERFACE(TestInterfaceScript,
{
    virtual int Test(const char* msg) = 0;
});

static const char* g_szTestCodeForCompilationInerface_cppImpl =
	R"(
extern "C" void Msg(const char*, ...);
int Impl::Test(const char*)
{
	Msg("msg - %s", msg ); // [Time since the start of the program]: [test_c_impl.c]: msg - Hello World\n
	return 1;
}
)";

static const char* g_szTestCodeForCompilationInerface_cImpl =
	R"(
extern void Debug(const char*, ...);
int Test(const char* msg) // input - Hello World
{
	Debug("msg - %s", msg ); // [Time since the start of the program]: [test_c_impl.c] (debug): msg - Hello World\n
	return 1;
}
)";