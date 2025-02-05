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
// Created by olokr on 29.01.2025.
//

#pragma once

#include <engine/kernel/iinterface.hpp>

#include <fmt/core.h>

abstract_class IReporter : public CInterfaceT< IReporter >
{
protected:
	virtual void _Msg( std::string_view msg )     = 0;
	virtual void _Warning( std::string_view msg ) = 0;
	virtual void _Error( std::string_view msg )   = 0;

public:
	virtual ~IReporter( ) = default;
	template< class... T > void Msg( fmt::format_string< T... > Fmt, T && ... args )
	{
		auto msg = fmt::vformat( Fmt, fmt::make_format_args( args... ) );
		_Msg( msg );
	}
	template< class... T > void Warning( fmt::format_string< T... > Fmt, T && ... args )
	{
		auto msg = fmt::vformat( Fmt, fmt::make_format_args( args... ) );
		_Warning( msg );
	}
	template< class... T > void Error( fmt::format_string< T... > Fmt, T && ... args )
	{
		auto msg = fmt::vformat( Fmt, fmt::make_format_args( args... ) );
		_Error( msg );
	}
};

__INTERFACE_INSTANCE( IReporter, Report )

template< class... T > inline void Msg( fmt::format_string< T... > Fmt, T&&... args ) { Report( ).Msg( Fmt, std::forward< T >( args )... ); }
template< class... T > inline void Warning( fmt::format_string< T... > Fmt, T&&... args ) { Report( ).Warning( Fmt, std::forward< T >( args )... ); }
template< class... T > inline void Error( fmt::format_string< T... > Fmt, T&&... args ) { Report( ).Error( Fmt, std::forward< T >( args )... ); }
