//    Copyright 2025 olokreZ ( Долгополов Василий Васильевич | Dolgopolov Vasily Vasilievich )
//
//    Licensed under the Apache License, Version 2.0 (the "License");
//    you may not use this file except in compliance with the License.
//    You may obtain a copy of the License at
//
//        http://www.apache.org/licenses/LICENSE-2.0
//
//    Unless required by applicable law or agreed to in writing, software
//    distributed under the License is distributed on an "AS IS" BASIS,
//    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//    See the License for the specific language governing permissions and
//    limitations under the License.

//
// Created by olokr on 18.01.2025.
//

#include <kernel/dbg.hpp>
#undef assert

#include <fmt/core.h>

#include <windows.h>
// +++++++++++++++++++++++++++++++++
#include <dbghelp.h>

#include <stacktrace>
#include <stdexcept>
#include <string>

#pragma comment( lib, "dbghelp.lib" )

std::string address_to_function_name( void* address )
{
	HANDLE process = GetCurrentProcess( );
	if ( !SymInitialize( process, nullptr, TRUE ) ) throw std::runtime_error( "Failed to initialize symbol handler" );

	char	     symbolBuffer[ sizeof( SYMBOL_INFO ) + 256 ];
	SYMBOL_INFO* symbol  = reinterpret_cast< SYMBOL_INFO* >( symbolBuffer );
	symbol->SizeOfStruct = sizeof( SYMBOL_INFO );
	symbol->MaxNameLen   = 255;

	std::string result;
	if ( SymFromAddr( process, reinterpret_cast< DWORD64 >( address ), nullptr, symbol ) ) result = symbol->Name;
	else result = fmt::format( "0x{}", address );

	SymCleanup( process );
	return result;
}

class CDbg : public oloproxx::kernel::IDbg
{
	bool m_bRaise_on_assert{ true };

public:
	CDbg( ) = default;

protected:
	oloproxx::kernel::EStatusInit initialize( ) override { return oloproxx::kernel::eInterfaceStatusInitOk; }
	void			      shutdown( ) override {}

public:
	void assertion( std::string_view expr, const std::source_location src ) override
	{
		auto	    message = fmt ::format( "\n\nFunction: {}\n\nFile: {}\n\nLine: {}\n\nColumn: {}\n\nAssertion failed: assert({})\n\n", src.function_name( ), src.file_name( ), src.line( ), src.column( ), expr );
		const auto  st	    = std::stacktrace::current( );
		std::string trace_lines;
		for ( auto i = 1; i < st.size( ); ++i ) {    // start from 1 to skip the current frame
			const auto& frame = st[ i ];
			trace_lines += fmt::format( "[{}]  {}: {}:{}\n", i - 1, address_to_function_name( frame.native_handle( ) ), frame.source_file( ), frame.source_line( ) );
		}
		message += fmt::format( "\n\nStack trace:\n\n{}", trace_lines );
		MessageBoxA( nullptr, message.c_str( ), "Assertion failed", MB_ICONERROR | MB_OK );
		if ( m_bRaise_on_assert ) oloproxx::kernel::nuke( );
	}

	void assertion( bool expr, std::string_view message, const std::source_location src ) override
	{
		if ( expr ) return;
		this->assertion( message, src );
	}
	void raise_on_assert( const bool raise ) { m_bRaise_on_assert = raise; }
};

__INTERFACE_INSTANCE_IMPL( oloproxx::kernel, IDbg, dbg, CDbg )
