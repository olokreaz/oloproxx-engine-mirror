//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "llvm_pch.h"
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/IR/Verifier.h>

#include "script/scriptmgr.h"

#include "KeyValues.h"
#include "filesystem.h"
#include "tier1.h"
#include "tier2.h"
#include "tier3/tier3.h"
#include "utlbuffer.h"
#include "utlbufferutil.h"
#include "utlmap.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "memdbgon.h"

#define SCRIPTMGR_LOCK( ) AUTO_LOCK( m_Mutex )

namespace orc = llvm::orc;

struct ExecuteModule_t
{
	orc::ThreadSafeModule TSM;
	orc::JITDylib* dylib;
};

struct CompileModule_t
{
	std::unique_ptr< llvm::MemoryBuffer > buffer;
	std::unique_ptr< clang::CompilerInstance > CI;
};

struct Script_t
{
	uint64 flags;
	UtlSymId_t name;
	UtlSymId_t interfaceName;
	const char* sig;
	CompileModule_t compileModule;
	ExecuteModule_t executeModule;
};

class CScriptMgr : public CTier3AppSystem< IScriptMgr >
{
	typedef CTier3AppSystem< IScriptMgr > BaseClass;

public:
	CScriptMgr( );
	~CScriptMgr( ) override;
	void* QueryInterface( const char* pInterfaceName ) override;

	InitReturnVal_t Init( ) override;
	void Shutdown( ) override;

	bool Connect( CreateInterfaceFn factory ) override;
	void Disconnect( ) override;

	ScriptHandle_t LoadFromFile( const char* pPath, const char* pPathID, const char* pScriptInterface ) override;

	void* Lookup( ScriptHandle_t M, const char* symbolName ) override;

	void* RequestInterfaceInstance( const char* name, ScriptHandle_t hScript ) override { return nullptr; }
	void  RegistrateInterfaceScript( const char* name, const char* decl ) override;

private:
	CUtlSymbolTable	m_symbols;
	CUtlMap< CUtlSymbol, Script_t* > m_ScriptTable;
	CThreadFastMutex m_Mutex;
	std::unique_ptr<orc::LLJIT> JIT;
};

static CScriptMgr g_ScriptMgr;
IScriptMgr* g_pScriptMgr; // = &g_ScriptMgr;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CScriptMgr, IScriptMgr, SCRIPTMGR_INTERFACE_VERSION, g_ScriptMgr );

static IFileSystem* filesystem = NULL;

CScriptMgr::CScriptMgr( ) {}
CScriptMgr::~CScriptMgr( ) {}

void* CScriptMgr::QueryInterface( const char* pInterfaceName )
{
	if ( !Q_strcmp( pInterfaceName, SCRIPTMGR_INTERFACE_VERSION ) )
		return this;
	return NULL;
}

static clang::CompilerInvocation g_CInvocation;

class EngineFile : public llvm::vfs::File
{
public:
	explicit EngineFile( const char* path ) : path{ path } {}
	llvm::ErrorOr< llvm::vfs::Status > status( ) override
	{
		const char* pszName = V_GetFileName( path );

		if ( !g_pFullFileSystem->FileExists( path, "SCIRPTS" ) )
			return make_error_code( llvm::errc::no_such_file_or_directory );

		return llvm::vfs::Status( pszName, { 0, 0 }, llvm::sys::toTimePoint( 0 ), 0, 0, g_pFullFileSystem->Size( path, "SCRIPTS" ),
					  g_pFullFileSystem->IsDirectory( path, "SCRIPTS" ) ? llvm::sys::fs::file_type::directory_file
											    : llvm::sys::fs::file_type::regular_file,
					  llvm::sys::fs::perms::all_read );
	}
	llvm::ErrorOr< std::unique_ptr< llvm::MemoryBuffer > >
	getBuffer( const llvm::Twine& Name, int64_t FileSize, bool RequiresNullTerminator, bool IsVolatile ) override
	{
		if ( !g_pFullFileSystem->FileExists( path, "SCRIPTS" ) )
			return llvm::make_error_code( llvm::errc::no_such_file_or_directory );
		FileHandle_t fh = g_pFullFileSystem->Open( path, "r", "SCRIPTS" );
		if ( fh == FILESYSTEM_INVALID_HANDLE )
			return make_error_code( llvm::errc::no_such_file_or_directory );
		void* pdata = g_pFullFileSystem->AllocOptimalReadBuffer( fh );
		auto  mem   = llvm::MemoryBuffer::getMemBufferCopy( ( char* )pdata, Name );
		g_pFullFileSystem->FreeOptimalReadBuffer( pdata );
		g_pFullFileSystem->Close( fh );
		return std::move( mem );
	}
	std::error_code close( ) override { return { }; }

private:
	const char* path;
};

class EngineFileSystem : public llvm::vfs::FileSystem
{
public:
	EngineFileSystem( ) = default;
	llvm::ErrorOr< llvm::vfs::Status > status( const llvm::Twine& Path ) override
	{
		const auto  str = Path.str( );
		const char* pszName = V_GetFileName( str.c_str( ) );

		if ( !g_pFullFileSystem->FileExists( str.c_str( ), "SCIRPTS" ) )
			return make_error_code( llvm::errc::no_such_file_or_directory );

		return llvm::vfs::Status( pszName, { 0, 0 }, llvm::sys::toTimePoint( 0 ), 0, 0, g_pFullFileSystem->Size( str.c_str( ), "SCRIPTS" ),
					  g_pFullFileSystem->IsDirectory( str.c_str( ), "SCRIPTS" ) ? llvm::sys::fs::file_type::directory_file
												    : llvm::sys::fs::file_type::regular_file,
					  llvm::sys::fs::perms::all_read );
	}
	llvm::ErrorOr< std::unique_ptr< llvm::vfs::File > > openFileForRead( const llvm::Twine& Path ) override
	{
		const auto str = Path.str( );
		return std::make_unique< EngineFile >( str.c_str( ) );
	}
	llvm::vfs::directory_iterator dir_begin( const llvm::Twine& Dir, std::error_code& EC ) override { return { }; }
	std::error_code		      setCurrentWorkingDirectory( const llvm::Twine& Path ) override { return { }; }
	llvm::ErrorOr< std::string >  getCurrentWorkingDirectory( ) const override
	{
		char szPath[ MAX_FILEPATH ];
		g_pFullFileSystem->GetCurrentDirectory( szPath, sizeof( szPath ) );
		return szPath;
	}
};

llvm::IntrusiveRefCntPtr< llvm::vfs::OverlayFileSystem > g_overlayFileSystem;

static std::unique_ptr< clang::CompilerInstance > GetCompilerInstance( )
{
	auto* CI = new clang::CompilerInstance( );
	CI->getInvocation( ) = g_CInvocation;

	CI->createFileManager( g_overlayFileSystem );
	CI->createSourceManager( CI->getFileManager( ) );
	CI->createPreprocessor( clang::TU_Complete );
	CI->createASTContext( );

	if ( CI->hasDiagnostics( ) && CI->getDiagnostics( ).hasUncompilableErrorOccurred( ) )
	{
		Warning( "uncompilable error occurred\n" );
		return std::unique_ptr< clang::CompilerInstance >( nullptr );
	};

	return std::unique_ptr< clang::CompilerInstance >( CI );
}

InitReturnVal_t CScriptMgr::Init( )
{
	SCRIPTMGR_LOCK( );

	if ( const auto retVal = BaseClass::Init( ); retVal != INIT_OK )
		return retVal;

	llvm::InitializeNativeTarget( );
	llvm::InitializeNativeTargetAsmParser( );
	llvm::InitializeNativeTargetAsmPrinter( );

	std::string err;
	if ( llvm::sys::DynamicLibrary::LoadLibraryPermanently( nullptr, &err ) )
		Warning( "Bad call sys::DynamicLibrary::LoadLibraryPermanently: %s\n", err.c_str( ) );

	llvm::orc::LLJITBuilder builder;
	auto J = builder.setNumCompileThreads( 1 ).create(  );
	if (!J)
		Error( "CScriptMgr::Init(): Failed create JIT: %s", toString(J.takeError(  )).c_str( ) );
	JIT = std::move(*J);

	clang::CompilerInvocation& CI = g_CInvocation;
	{
		clang::TargetOptions& TO = CI.getTargetOpts( );
		TO.Triple = llvm::sys::getDefaultTargetTriple( );
		TO.CPU = std::string( llvm::sys::getHostCPUName( ) );
		TO.CodeModel = "default";
		TO.Features.clear( );

		if ( llvm::StringMap< bool > hostFeatures = llvm::sys::getHostCPUFeatures( ); !hostFeatures.empty( ) )
			for ( const auto& f : hostFeatures ) TO.Features.emplace_back( ( f.getValue( ) ? "+" : "-" ) + std::string( f.getKey( ) ) );
	}

	{
		clang::LangOptions& LangOpts = CI.getLangOpts( );
		LangOpts.CPlusPlus = true;
		LangOpts.CPlusPlus26 = true;
		LangOpts.CXXABI = clang::TargetCXXABI::Microsoft;
		LangOpts.LangStd = clang::LangStandard::lang_gnucxx26;
		LangOpts.CXXExceptions = false;
		LangOpts.Bool = true;
		LangOpts.WChar = true;
		LangOpts.Char8 = true;
		LangOpts.EncodeCXXClassTemplateSpec = true;

		clang::FrontendOptions& FE = CI.getFrontendOpts( );
		FE.ProgramAction = clang::frontend::EmitLLVMOnly;
	}

	{
		clang::CodeGenOptions& CG = CI.getCodeGenOpts( );
		CG.CodeModel = "default";
		CG.setDebugInfo( llvm::codegenoptions::NoDebugInfo );
		CG.DataSections = true;
		CG.FunctionSections = true;
		CG.CodeModel = JIT->getDataLayout(  ).getStringRepresentation(  );
	}

	{
		CI.getAnalyzerOpts( ).AnalyzeAll = true;

		CI.getDiagnosticOpts( ).Pedantic = true;
		CI.getDiagnosticOpts( ).PedanticErrors = true;
		CI.getDiagnosticOpts( ).ErrorLimit = 999;

		CI.getHeaderSearchOpts( ).AddPath( "include", clang::frontend::Angled, false, false );
	}

	g_overlayFileSystem = new llvm::vfs::OverlayFileSystem( new EngineFileSystem );

	return INIT_OK;
}

void CScriptMgr::Shutdown( )
{
	SCRIPTMGR_LOCK( );

	BaseClass::Shutdown( );
}

bool CScriptMgr::Connect( CreateInterfaceFn factory )
{
	SCRIPTMGR_LOCK( );

	if ( !BaseClass::Connect( factory ) )
		return false;

	filesystem = ( IFileSystem* )factory( FILESYSTEM_INTERFACE_VERSION, NULL );
	if ( !filesystem )
		return false;

	return true;
}

void CScriptMgr::Disconnect( )
{
	SCRIPTMGR_LOCK( );
	DisconnectTier2Libraries( );
	DisconnectTier1Libraries( );

	filesystem = NULL;

	BaseClass::Disconnect( );
}

ScriptHandle_t CScriptMgr::LoadFromFile( const char* pPath, const char* pPathID, const char* pScriptInterface )
{
	char szFullPath[ MAX_PATH ];
	if (!filesystem->FullPathToRelativePathEx(pPath, pPathID , szFullPath, sizeof (szFullPath) ))
	{
		DevWarning( 1, "CScriptMgr::LoadFromFile(%s,%s,%s): Not found file\n" );
		DebuggerBreakIfDebugging(  );
		return SCRIPT_HANDLE_INVALID;
	}

	if ( const auto sym = m_symbols.Find( szFullPath ); sym.IsValid(  ))
	{
		DevMsg( 1, "CScriptMgr::LoadFromFile(%s,%s,%s): Already loaded\n" );
		auto idx = m_ScriptTable.Find( sym );
		if (!m_ScriptTable.IsValidIndex( idx ))
			return SCRIPT_HANDLE_INVALID;
		auto* M = m_ScriptTable.Element( idx );
		if (!M)
			return SCRIPT_HANDLE_INVALID;
		return (ScriptHandle_t)M;
	}

	FileHandle_t fh = filesystem->Open( szFullPath, "r", "SCRIPT" );
	if ( fh == FILESYSTEM_INVALID_HANDLE )
	{
		DevWarning( 1, "CScriptMgr::LoadFromFile(%s,%s,%s): Not found file\n" );
		DebuggerBreakIfDebugging(  );
		return SCRIPT_HANDLE_INVALID;
	}

	void* pdata = filesystem->AllocOptimalReadBuffer( fh );
	auto  mem   = llvm::MemoryBuffer::getMemBufferCopy( llvm::StringRef(( char* )pdata, filesystem->Size( fh ) ), szFullPath );
	filesystem->FreeOptimalReadBuffer( pdata );

	filesystem->Close( fh );

	auto sym = m_symbols.AddString( szFullPath );
	auto* M = new Script_t;
	M->flags = 0;
	M->name = sym;
	if (pScriptInterface && *pScriptInterface)
		M->interfaceName = m_symbols.AddString( pScriptInterface );
	else
		M->interfaceName = UTL_INVAL_SYMBOL;

	M->compileModule.buffer = std::move( mem );
	M->compileModule.CI = GetCompilerInstance( );

	m_ScriptTable.Insert( sym, M );

	return SCRIPT_HANDLE_INVALID;
}

void* CScriptMgr::Lookup( ScriptHandle_t M, const char* symbolName )
{
	AssertValidStringPtr( symbolName );
	Assert( M && "Module must not to empty" );
	if (!M)
		return nullptr;

	Script_t* module = (Script_t*)M;
	if ((module->flags & SCRIPT_STAGE_READY_TO_EXECUTE) == 0)
	{
		DevWarning( 1, "CScriptMgr::Lookup(%s,%s): not ready to execution\n", module->name, symbolName);
		DebuggerBreakIfDebugging(  );
		return nullptr;
	}

	Assert( JIT && module->executeModule.dylib );
	auto addr = JIT->lookup( *module->executeModule.dylib, symbolName );

	if ( !addr )
	{
		auto E = addr.takeError(  );
		DevWarning( 1, "SScriptMgr::Lookup(%s,%s): not resolved symbol: %s\n", module->name, symbolName, toString(std::move(E)).c_str(  ) );
		DebuggerBreakIfDebugging(  );
		return nullptr;
	}

	return addr->toPtr<void*>(  );
}

void CScriptMgr::RegistrateInterfaceScript( const char* name, const char* decl )
{
	auto symbol = m_symbols.AddString( name );
}


DECLARE_SCRIPT_INTERFACE( TestInterfaceScript, {

	~TestInterfaceScript() override = default;

public:
	virtual int Test( const char* msg ) = 0;
} );

static const char* g_szTestCodeForCompilationInerface_cppImpl =
		R"(
extern "C" void Msg(const char*, ...);
int Impl::Test(const char*)
{
	Msg("msg - %s", msg ); // [Time since the start of the program]: [test_c_impl.cc]: msg - Hello World\n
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
