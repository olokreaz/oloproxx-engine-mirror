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

#pragma once

#include <engine/kernel/iinterface.hpp>

#include <source_location>

#define MACRO_TO_STRING( x )   #x
#define __MACRO_TO_STRING( x ) MACRO_TO_STRING( x )
#define ASSERT( expr )	       ( void )( !!( expr ) || ( dbg( ).Assertion( #expr ), 0 ) )
#define Assert( expr )	       ASSERT( expr )

namespace oloproxx::kernel {
	abstract_class IDbg : public CInterfaceT< IDbg >
	{
	public:
		virtual void Assertion( std::string_view expr, const std::source_location src = std::source_location::current( ) )		 = 0;
		virtual void Assertion( bool expr, std::string_view message, const std::source_location src = std::source_location::current( ) ) = 0;
	};
}    // namespace oloproxx::kernel

__INTERFACE_INSTANCE( oloproxx::kernel::IDbg, dbg )

#define assert( expr ) ASSERT( expr )
