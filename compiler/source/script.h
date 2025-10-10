/**
 * @file script.h
 * @author DonlgopolovVV
 * @brief Бриф.
 * @version 0.1
 * @date 10.10.2025
 *
 * @copyright Copyright (c) 2025
 *
 */

#ifndef OLOPROXX_ENGINE_SCRIPT_H
#define OLOPROXX_ENGINE_SCRIPT_H

#include "llvm_pch.h"

#include <memory>

class CScriptFile
{
public:
	CScriptFile(const clang::CompilerInvocation& civ);
	~CScriptFile();

private:
	std::unique_ptr<clang::CompilerInstance> CI;
	llvm::orc::ThreadSafeModule TSM;

};

#endif // OLOPROXX_ENGINE_SCRIPT_H

