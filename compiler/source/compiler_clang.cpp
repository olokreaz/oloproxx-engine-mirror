//
// Created by olokr on 07.08.2025.
//


// #include <clang/Frontend/CompilerInstance.h>
// #include <clang/Frontend/CompilerInvocation.h>
//
namespace std
{
	using byte = unsigned char;
}
#include <clang/Frontend/FrontendActions.h>
// #include <clang/Frontend/PreprocessorOutputOptions.h>
#include <clang/Lex/PreprocessorOptions.h>

#include <clang/Basic/TargetInfo.h>
#include <clang/Basic/DiagnosticOptions.h>
#include <clang/Basic/FileManager.h>
#include <clang/Basic/SourceManager.h>
#include <clang/Basic/LangOptions.h>
#include <clang/Frontend/CompilerInstance.h>
#include <clang/Frontend/CompilerInvocation.h>
#include <clang/Frontend/TextDiagnosticPrinter.h>
#include <clang/Frontend/Utils.h>
#include <clang/Lex/HeaderSearchOptions.h>
#include <clang/CodeGen/CodeGenAction.h>

#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/MemoryBuffer.h>
#include <llvm/Support/InitLLVM.h>
#include <llvm/Support/VirtualFileSystem.h>
#include <llvm/ADT/StringMap.h>

#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>

#include <llvm/IR/LLVMContext.h>
#include "llvm/IR/Module.h"

#include "KeyValues.h"
#include "fmtstr.h"
#include "smartptr.h"


// NOTE: This must be the last file included!
#include "tier0/memdbgon.h"


EXPORT


void __init_llvm_printer( )
{
	llvm::InitializeNativeTarget( );
	llvm::InitializeNativeTargetAsmParser( );
	llvm::InitializeNativeTargetAsmPrinter( );
}

static CLockPtr<llvm::LLVMContext> CreateLLVMContext() { return CLockPtr( std::make_unique< llvm::LLVMContext >( ).release( ) ); }



class CCodeC_CPP
{
public:
	CCodeC_CPP( ) {}
	~CCodeC_CPP( ) {}

	const char* GetKind( ) override { return ""; }
	ELoadType_t GetLoadType( ) override;

	const char* GetPath( ) override;

	const char* GetCode( ) override;
	size_t	    GetCodeSize( ) override;

	bool Init( KeyValues* kv ) override;

	bool LoadFromMomory( const char* pData, size_t size ) override;
	bool LoadFromFile( const char* pFullPath, const char* pPathID ) override;

private:
	CLockPtr<llvm::MemoryBuffer> m_pBuffer{};
	CLockPtr<clang::CompilerInstance> CI;
	CLockPtr<llvm::Module> M;
};

ELoadType_t CCodeC_CPP::GetLoadType( ) { return { }; }

const char* CCodeC_CPP::GetPath( ) { return nullptr; }

const char* CCodeC_CPP::GetCode( ) { return nullptr; }
size_t CCodeC_CPP::GetCodeSize( ) { return 0; }

bool CCodeC_CPP::LoadFromMomory( const char* pData, size_t size ) { return false; }
bool CCodeC_CPP::LoadFromFile( const char* pFullPath, const char* pPathID ) { return false; }
bool CCodeC_CPP::Init( KeyValues* kv )
{
	// 0) Подготовка исходника из памяти
	const char* codeStr = kv ? kv->GetString("$code") : "";
	const char* nameStr = kv ? kv->GetString("name", "unnamed-scripts") : "unnamed-scripts";

	m_pBuffer = llvm::MemoryBuffer::getMemBuffer(codeStr,
	                                             CFmtStr("<input:%s>", nameStr).Get()).release();

	// 1) Создаём CompilerInvocation и настраиваем таргет (с возможностью переопределить хост)
	clang::CompilerInvocation invocation;

	{
		auto& TO = invocation.getTargetOpts();
		const char* kvTriple   = kv ? kv->GetString("$triple", "")   : "";
		const char* kvCPU      = kv ? kv->GetString("$cpu", "")      : "";
		const char* kvFeatures = kv ? kv->GetString("$features", "") : "";

		TO.Triple = (kvTriple && kvTriple[0]) ? kvTriple : llvm::sys::getDefaultTargetTriple();

		if (kvCPU && kvCPU[0])
			TO.CPU = kvCPU;
		else
			TO.CPU = std::string(llvm::sys::getHostCPUName());

		TO.Features.clear();
		if (kvFeatures && kvFeatures[0]) {
			CUtlStringList parts{};
			CUtlString fstr = kvFeatures;
			fstr.Trim(" \t");
			parts.SplitString(fstr, ",;");
			for (const auto& f : parts) {
				CUtlString feat = f; feat.Trim(" \t");
				if (feat.IsEmpty()) continue;
				char c0 = feat[0];
				if (c0 != '+' && c0 != '-') feat = CFmtStr("+%s", feat.Get()).Get();
				TO.Features.emplace_back(std::string(feat.Get()));
			}
		} else {
			llvm::StringMap<bool> hostFeatures;
			if (hostFeatures = llvm::sys::getHostCPUFeatures(); !hostFeatures.empty()) {
				for (const auto& f : hostFeatures) {
					TO.Features.emplace_back((f.getValue() ? "+" : "-") + std::string(f.getKey()));
				}
			}
		}
	}

	// 2) Диагностика
	CLockPtr< clang::CompilerInstance > LocalCI(new clang::CompilerInstance);
	CI = std::move(LocalCI); // сохранить в член

	// 3) Язык/стандарт, фронтенд-входы
	{
		clang::FrontendOptions& FE = invocation.getFrontendOpts();

		clang::Language lang;
		CUtlString sLang = kv ? kv->GetString("$lang") : "";
		sLang.ToUpper();
		switch ( Q_hash( sLang.Get() ) )
		{
			case Q_hash("C"):   lang = clang::Language::C;   break;
			case Q_hash("CPP"):
			case Q_hash("C++"):
			case Q_hash("CXX"):
			default:            lang = clang::Language::CXX; break;
		}

		// Поддержка выбора стандарта C++ через $cxxstd: 17/20/23/26
		auto& LangOpts = invocation.getLangOpts();
		{
			unsigned stdv = kv ? kv->GetInt("$cxxstd", 0) : 0;
			llvm::Triple T(invocation.getTargetOpts().Triple);
			clang::LangStandard::Kind LStd = clang::LangStandard::lang_unspecified;
			if (lang == clang::Language::CXX) {
				if      (stdv >= 26) LStd = clang::LangStandard::lang_cxx26;
				else if (stdv >= 23) LStd = clang::LangStandard::lang_cxx23;
				else if (stdv >= 20) LStd = clang::LangStandard::lang_cxx20;
				else if (stdv >= 17) LStd = clang::LangStandard::lang_cxx17;
				else                 LStd = clang::LangStandard::lang_cxx26; // дефолт

			} else {
				LStd = clang::LangStandard::lang_gnu11;
			}
		}

		// Вход: буфер из RAM
		FE.Inputs.emplace_back(m_pBuffer->getMemBufferRef(), lang);
		FE.ProgramAction = clang::frontend::EmitLLVMOnly; // явно
	}

	// 4) Препроцессор: макросы и «форс-инклуды»
	{
		auto& PP = invocation.getPreprocessorOpts();

		// Макросы
		{
			CUtlStringList sMacrosDef{};
			CUtlString sMacrosStr = kv ? kv->GetString("$macros") : "";
			if ( !sMacrosStr.IsEmpty() ) {
				sMacrosStr.Trim(" \t");
				sMacrosDef.SplitString( sMacrosStr, ";" );
				for ( const auto& sMacro : sMacrosDef ) PP.addMacroDef( sMacro );
			}
		}
	}

	// 5) Пути поиска заголовков и Sysroot
	{
		auto& HS = invocation.getHeaderSearchOpts();
		const char* sysroot = kv ? kv->GetString("$sysroot", "") : "";
		if (sysroot && sysroot[0]) HS.Sysroot = sysroot;

		CUtlStringList idir{};
		CUtlString idirStr = kv ? kv->GetString("$includes") : "";
		if (!idirStr.IsEmpty()) {
			idirStr.Trim(" \t");
			idir.SplitString(idirStr, ";");
			for (const auto& p : idir) {
				// AddPath(Path, Group, IsFramework, IgnoreSysRoot)
				HS.AddPath(p, clang::frontend::Angled, /*IsFramework*/false, /*IgnoreSysRoot*/false);
			}
		}
	}

	// 6) CodeGen/Optimization/Reloc/CodeModel/Debug для JIT
	{
		auto& CG = invocation.getCodeGenOpts();

		// Оптимизации: $opt = 0/1/2/3/ "s" (size)
		CUtlString optStr = kv ? kv->GetString("$opt", "") : "";
		optStr.ToLower();
		if      (optStr == "0") CG.OptimizationLevel = 0;
		else if (optStr == "1") CG.OptimizationLevel = 1;
		else if (optStr == "2") CG.OptimizationLevel = 2;
		else if (optStr == "3") CG.OptimizationLevel = 3;
		else if (optStr == "s" || optStr == "z") { CG.OptimizationLevel = 2; CG.OptimizeSize = 1; }
		else { CG.OptimizationLevel = 2; } // дефолт O2

		// Relocation model: $reloc = static/pic/pie/dynamic-no-pic
		CUtlString relocStr = kv ? kv->GetString("$reloc", "") : "";
		relocStr.ToLower();
		if      (relocStr == "static")        CG.RelocationModel = llvm::Reloc::Static;
		else if (relocStr == "pic")           CG.RelocationModel = llvm::Reloc::PIC_;
		else if (relocStr == "pie")           CG.RelocationModel = llvm::Reloc::PIC_; // PIE обрабатывается как PIC на уровне IR
		else if (relocStr == "dynamic-no-pic")CG.RelocationModel = llvm::Reloc::DynamicNoPIC;
		else                                  CG.RelocationModel = llvm::Reloc::PIC_; // ORC обычно ожидает PIC

		// CodeModel: $codemodel = tiny/small/kernel/medium/large
		CUtlString cmStr = kv ? kv->GetString("$codemodel", "") : "";
		cmStr.ToLower();
		if      (cmStr == "tiny")   CG.CodeModel = "tiny";
		else if (cmStr == "small")  CG.CodeModel = "small";
		else if (cmStr == "kernel") CG.CodeModel = "kernel";
		else if (cmStr == "medium") CG.CodeModel = "medium";
		else if (cmStr == "large")  CG.CodeModel = "large";
		else                        CG.CodeModel = "small";

		// Отладка: $dbg = none/line/full
		CUtlString dbgStr = kv ? kv->GetString("$dbg", "") : "";
		dbgStr.ToLower();
		if      (dbgStr == "full") CG.setDebugInfo(llvm::codegenoptions::FullDebugInfo);
		else if (dbgStr == "line") CG.setDebugInfo(llvm::codegenoptions::DebugLineTablesOnly);
		else                       CG.setDebugInfo(llvm::codegenoptions::NoDebugInfo);

		// Разное полезное для JIT
		CG.DataSections = true;
		CG.FunctionSections = true;
	}

	// 7) Виртуальная файловая система: Overlay(RealFS, InMemoryFS)
	llvm::IntrusiveRefCntPtr<llvm::vfs::InMemoryFileSystem> memFS = new llvm::vfs::InMemoryFileSystem(/*UseNormalizedPaths=*/true);
	{
		// Пополнение RAM-FS из $vfs: формат "path=content;path2=content2"
		// CUtlString vfsStr = kv ? kv->GetString("$vfs", "") : "";
		// if (!vfsStr.IsEmpty()) {
		// 	CUtlStringList entries; vfsStr.SplitString(vfsStr, ";");
		// 	for (const auto& e : entries) {
		// 		const char* s = e.Get();
		// 		const char* eq = strchr(s, '=');
		// 		if (!eq) continue;
		// 		std::string path(s, eq - s);
		// 		std::string content(eq + 1);
		// 		auto buf = llvm::MemoryBuffer::getMemBufferCopy(content, path);
		// 		memFS->addFile(path, /*ModificationTime*/0, std::move(buf));
		// 	}
		// }
		// Также можем отдать основной код под путём из $virt_main (или использовать фиктивное имя)
		// const char* virtMain = kv ? kv->GetString("$virt_main", "") : "";
		// if (virtMain && virtMain[0]) {
		// 	memFS->addFile(virtMain, 0, llvm::MemoryBuffer::getMemBuffer(codeStr, virtMain));
		// }
	}

	llvm::IntrusiveRefCntPtr<llvm::vfs::OverlayFileSystem> overlayFS =
		new llvm::vfs::OverlayFileSystem(llvm::vfs::getRealFileSystem());
	overlayFS->pushOverlay(memFS);

	// 8) FileManager/SourceManager поверх overlayFS
	{
		clang::FileSystemOptions fso;
		auto FM = std::make_unique<clang::FileManager>(fso, overlayFS);
		auto SM = std::make_unique<clang::SourceManager>(CI->getDiagnostics(), *FM);

		CI->setFileManager(FM.release());
		CI->setSourceManager(SM.release());
	}

	{
		auto& DiagOpts = invocation.getDiagnosticOpts();
		DiagOpts.ShowColors = 0;
		DiagOpts.Pedantic = true;
		DiagOpts.ShowCarets = true;
		DiagOpts.ShowLine = true;
		DiagOpts.ShowLineNumbers = true;
		DiagOpts.UseANSIEscapeCodes = false;

		std::string DiagText;
		auto DiagStream = std::make_unique<llvm::raw_string_ostream>(DiagText);

		auto diagPrinter = std::make_unique<clang::TextDiagnosticPrinter>(*DiagStream, DiagOpts);
		CI->createDiagnostics(*overlayFS, diagPrinter.release(), /*ShouldOwnClient*/true);
		if (!CI->hasDiagnostics())
			return false;
	}


	// 9) Завершить настройку CompilerInstance: TargetInfo, Preprocessor, AST
	{
		// Передаём Invocation в CI
		CI->getInvocation(  ) = std::move(invocation);

		// TargetInfo
		clang::TargetOptions& TO = CI->getInvocation().getTargetOpts();
		auto TInfo = clang::TargetInfo::CreateTargetInfo(CI->getDiagnostics(), TO);
		if (!TInfo) return false;
		CI->setTarget(TInfo);

		// PP/AST
		CI->createPreprocessor(clang::TU_Complete);
		CI->createASTContext();
	}

	// 10) Контекст LLVM и выполнение EmitLLVMOnlyAction -> llvm::Module
	{
		auto ctx = CreateLLVMContext();
		clang::EmitLLVMOnlyAction action(ctx.Get(  ));

		// Для входа из буфера BeginSourceFile сам возьмёт из FrontendOpts.Inputs
		if (!CI->ExecuteAction(action))
			return false;

		M = action.takeModule().release(  );

		if (!M.IsValid(  )) return false;

		// Важное: модуль должен иметь корректный triple и datalayout под JIT
		if (M->getTargetTriple().empty())
			M->setTargetTriple(CI->getTarget().getTriple());
		if (M->getDataLayout().isDefault())
			M->setDataLayout(CI->getCodeGenOpts(  ).CodeModel);
	}

	return M.IsValid(  );
}



// ===========================================================
// Allocate Code for C/CPP
// ===========================================================
ICodeInternal* Compiler_CreateCode_CPP( ) { return new CCodeC_CPP( ); }
