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

#ifndef LOGGER_HPP
#define LOGGER_HPP
#pragma once

#include <engine/kernel/iinterface.hpp>
#include <engine/kernel/utils.hpp>

#include <fmt/core.h>

#include <source_location>
#include <stdexcept>

enum ELoggerSeverityLevel : uint8_t
{
	eLoggerSeverityLevelTrace   = 0,
	eLoggerSeverityLevelDebug   = 1,
	eLoggerSeverityLevelInfo    = 2,
	eLoggerSeverityLevelWarning = 3,
	eLoggerSeverityLevelError   = 4,
	eLoggerSeverityLevelFatal   = 5,
};

abstract_class ILogger : public CInterfaceT< ILogger >
{
	template< typename... T > inline auto __LogImpl( ELoggerSeverityLevel lvl, fmt::format_string< T... > fmt, T && ... args ) -> std::string
	{
		auto msg = vformat( fmt, fmt::make_format_args( args... ) );
		//
		this->Log( lvl, std::move( msg ) );
	}

public:
	virtual void Log( ELoggerSeverityLevel lvl, const std::string_view message ) = 0;

	template< class... Args > void Trace( fmt::format_string< Args... > format, Args && ... args ) { this->__LogImpl( eLoggerSeverityLevelTrace, format, std::forward< Args >( args )... ); };
	template< class... Args > void Debug( fmt::format_string< Args... > format, Args && ... args ) { this->__LogImpl( eLoggerSeverityLevelDebug, format, std::forward< Args >( args )... ); };
	template< class... Args > void Info( fmt::format_string< Args... > format, Args && ... args ) { this->__LogImpl( eLoggerSeverityLevelInfo, format, std::forward< Args >( args )... ); };
	template< class... Args > void Warning( fmt::format_string< Args... > format, Args && ... args ) { this->__LogImpl( eLoggerSeverityLevelWarning, format, std::forward< Args >( args )... ); };
	template< class... Args > void Error( fmt::format_string< Args... > format, Args && ... args ) { this->__LogImpl( eLoggerSeverityLevelError, format, std::forward< Args >( args )... ); };
	template< class... Args > void Fatal( fmt::format_string< Args... > format, Args && ... args ) { this->__LogImpl( eLoggerSeverityLevelFatal, format, std::forward< Args >( args )... ); };

	virtual ~ILogger( ) override = default;
};

__INTERFACE_INSTANCE( ILogger, Logger );

template< class... Args > void Trace( fmt::format_string< Args... > format, Args&&... args ) { Logger( ).Trace( format, args... ); }
template< class... Args > void Debug( fmt::format_string< Args... > format, Args&&... args ) { Logger( ).Debug( format, args... ); }
template< class... Args > void Info( fmt::format_string< Args... > format, Args&&... args ) { Logger( ).Info( format, args... ); }
template< class... Args > void Warning( fmt::format_string< Args... > format, Args&&... args ) { Logger( ).Warning( format, args... ); }
template< class... Args > void Error( fmt::format_string< Args... > format, Args&&... args ) { Logger( ).Error( format, args... ); }
template< class... Args > void Fatal( fmt::format_string< Args... > format, Args&&... args ) { Logger( ).Fatal( format, args... ); }

#endif	  //LOGGER_HPP
