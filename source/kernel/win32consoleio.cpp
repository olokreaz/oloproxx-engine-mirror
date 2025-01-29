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

#include <kernel/win32consoleio.hpp>

#include <fcntl.h>
#include <io.h>
#include <windows.h>

#include <iostream>

// bool oloproxx::kernel::win32::SetupWin32ConsoleIO( )
// {
//
// 	bool newConsole( false );
//
// 	if ( GetFileType( GetStdHandle( STD_OUTPUT_HANDLE ) ) == FILE_TYPE_UNKNOWN ) {
// 		if ( !AttachConsole( ( DWORD )-1 ) ) {
// 			newConsole = true;
// 			AllocConsole( );
// 		}
//
// 		*stdout = *_fdopen( _open_osfhandle( reinterpret_cast< intptr_t >( GetStdHandle( STD_OUTPUT_HANDLE ) ), _O_TEXT ), "w" );
// 		setvbuf( stdout, nullptr, _IONBF, 0 );
//
// 		*stdin = *_fdopen( _open_osfhandle( reinterpret_cast< intptr_t >( GetStdHandle( STD_INPUT_HANDLE ) ), _O_TEXT ), "r" );
// 		setvbuf( stdin, nullptr, _IONBF, 0 );
//
// 		*stderr = *_fdopen( _open_osfhandle( reinterpret_cast< intptr_t >( GetStdHandle( STD_ERROR_HANDLE ) ), _O_TEXT ), "w" );
// 		setvbuf( stdout, nullptr, _IONBF, 0 );
//
// 		std::ios_base::sync_with_stdio( );
// 	}
//
// 	return newConsole;
// }

bool oloproxx::kernel::win32::SetupWin32ConsoleIO( )
{
	bool newConsole = false;

	if ( GetFileType( GetStdHandle( STD_OUTPUT_HANDLE ) ) == FILE_TYPE_UNKNOWN ) {
		if ( !AttachConsole( ( DWORD )-1 ) ) {
			newConsole = true;
			AllocConsole( );
		}

		FILE* fDummy;
		freopen_s( &fDummy, "CONOUT$", "w", stdout );
		freopen_s( &fDummy, "CONOUT$", "w", stderr );
		freopen_s( &fDummy, "CONIN$", "r", stdin );

		setvbuf( stdout, nullptr, _IONBF, 0 );
		setvbuf( stderr, nullptr, _IONBF, 0 );
		setvbuf( stdin, nullptr, _IONBF, 0 );

		std::ios_base::sync_with_stdio( true );
		OutputDebugStringA( "Console setup complete\n" );
	}

	return newConsole;
}
