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
// Created by olokr on 16.01.2025.
//

#include <kernel/console.hpp>

class CConsole : public oloproxx::IConsole
{
public:
	CConsole( )
	{
	}
	~CConsole( )
	{
	}
	bool attach_console( ) override
	{
		bool newConsole( false );

		if ( GetFileType( GetStdHandle( STD_OUTPUT_HANDLE ) ) == FILE_TYPE_UNKNOWN ) {

			if ( !AttachConsole( static_cast< DWORD >( -1 ) ) ) {
				newConsole = true;
				AllocConsole( );
			}

			*stdout = *_fdopen( _open_osfhandle( reinterpret_cast< intptr_t >( GetStdHandle( STD_OUTPUT_HANDLE ) ), _O_TEXT ), "w" );
			setvbuf( stdout, NULL, _IONBF, 0 );

			*stdin = *_fdopen( _open_osfhandle( reinterpret_cast< intptr_t >( GetStdHandle( STD_INPUT_HANDLE ) ), _O_TEXT ), "r" );
			setvbuf( stdin, NULL, _IONBF, 0 );

			*stderr = *_fdopen( _open_osfhandle( reinterpret_cast< intptr_t >( GetStdHandle( STD_ERROR_HANDLE ) ), _O_TEXT ), "w" );
			setvbuf( stdout, NULL, _IONBF, 0 );

			std::ios_base::sync_with_stdio( );
		}

		return newConsole;
	}
	int print( const char* ) override
	{
		return 0;
	}
};

oloproxx::IConsole* oloproxx::console( )
{
	static CConsole console;
	return &console;
}
