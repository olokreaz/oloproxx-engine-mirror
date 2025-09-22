//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "llvm_pch.h"

#include "scirpt/scriptmgr.h"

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

struct ExecuteModule_t
{
	llvm::orc::ThreadSafeModule TSM;
};

struct ModuleScript_t
{
	UtlSymId_t m_Name;

	ExecuteModule_t m_Execute;

	std::unique_ptr< llvm::MemoryBuffer >	   m_code;
	std::unique_ptr< clang::CompilerInstance > m_CI;
};

static clang::CompilerInvocation gs_CInv;

IFileSystem* filesystem = NULL;

class CScriptMgr : public CTier3AppSystem< IScriptMgr >
{
	typedef CTier3AppSystem< IScriptMgr > BaseClass;

public:
	CScriptMgr( );
	~CScriptMgr( ) override;
	void* QueryInterface( const char* pInterfaceName ) override;

	InitReturnVal_t Init( ) override;
	void		Shutdown( ) override;

	bool Connect( CreateInterfaceFn factory ) override;
	void Disconnect( ) override;

	ScriptHandle_t LoadFromFile( const char* pPath, const char* pPathID, const char* pScriptInterface ) override { return nullptr; }

	void* Lookup( ScriptHandle_t module, const char* symbolName ) override;

	void* RequestInterfaceInstance( const char* name, ScriptHandle_t hScript ) override { return nullptr; }
	void  RegistrateInterfaceScript( const char* name, const char* decl ) override;

private:
	CUtlSymbolTable			       m_symbols;
	CUtlMap< UtlSymId_t, ModuleScript_t* > m_ScriptTable;
	CThreadFastMutex		       m_Mutex;
};

static CScriptMgr g_ScriptMgr;
IScriptMgr*	  g_pScriptMgr = &g_ScriptMgr;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CScriptMgr, IScriptMgr, SCRIPTMGR_INTERFACE_VERSION, g_ScriptMgr );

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
	EngineFile( const char* path ) : path{ path } {}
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
		const auto  str	    = Path.str( );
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
	auto* CI	     = new clang::CompilerInstance( );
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
		Warning( "bad call sys::DynamicLibrary::LoadLibraryPermanently: %s\n", err.c_str( ) );

	auto& CI = g_CInvocation;
	{
		auto& TO     = CI.getTargetOpts( );
		TO.Triple    = llvm::sys::getDefaultTargetTriple( );
		TO.CPU	     = std::string( llvm::sys::getHostCPUName( ) );
		TO.CodeModel = "default";
		TO.Features.clear( );

		if ( llvm::StringMap< bool > hostFeatures = llvm::sys::getHostCPUFeatures( ); !hostFeatures.empty( ) )
			for ( const auto& f : hostFeatures ) TO.Features.emplace_back( ( f.getValue( ) ? "+" : "-" ) + std::string( f.getKey( ) ) );
	}

	{
		auto& LangOpts			    = CI.getLangOpts( );
		LangOpts.CPlusPlus		    = true;
		LangOpts.CPlusPlus26		    = true;
		LangOpts.CXXABI			    = clang::TargetCXXABI::Microsoft;
		LangOpts.LangStd		    = clang::LangStandard::lang_gnucxx26;
		LangOpts.CXXExceptions		    = false;
		LangOpts.Bool			    = true;
		LangOpts.WChar			    = true;
		LangOpts.Char8			    = true;
		LangOpts.EncodeCXXClassTemplateSpec = true;

		clang::FrontendOptions& FE = CI.getFrontendOpts( );
		FE.ProgramAction	   = clang::frontend::EmitLLVMOnly;
	}

	{
		auto& CG     = CI.getCodeGenOpts( );
		CG.CodeModel = "default";
		CG.setDebugInfo( llvm::codegenoptions::NoDebugInfo );
		CG.DataSections	    = true;
		CG.FunctionSections = true;
	}

	{
		CI.getAnalyzerOpts( ).AnalyzeAll = true;

		CI.getDiagnosticOpts( ).Pedantic       = true;
		CI.getDiagnosticOpts( ).PedanticErrors = true;
		CI.getDiagnosticOpts( ).ErrorLimit     = 999;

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

// compilation

// ScriptHandle_t CScriptMgr::LoadScript( KeyValues* opts )
// {
// 	using tier3::scripts::ScriptHandle_t;
// 	const char* name = opts->GetString( "$name" );
// 	const char* filename = opts->GetString( "$filename" );
//
// 	if ( ( !name && !filename ) || ( name && filename ) )
// 	{
// 		if ( name && filename )
// 			DevWarning( "Can't load name: %s or filename: %s - load all options", name, filename );
// 		DebuggerBreakIfDebugging( );
// 		return nullptr;
// 	}
//
// 	ModuleScript_t* module = nullptr;
//
// 	module->m_CI = GetCompilerInstance();
//
// 	if ( !module->m_CI )
// 		return nullptr;
//
// 	module->m_CI->getFrontendOpts(  ).Inputs.emplace_back( clang::FrontendInputFile(module->m_code->getMemBufferRef(  ), clang::Language::CXX)  );
//
// 	module->m_Execute = {  };
//
// 	return nullptr;
// }

void* CScriptMgr::Lookup( ScriptHandle_t module, const char* symbolName ) { return nullptr; }

void CScriptMgr::RegistrateInterfaceScript( const char* name, const char* decl ) {}

// TODO: добавь биндиг с C/C++ интерфейсом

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
