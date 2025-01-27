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

namespace oloproxx::kernel {

	enum ESeverityLevel : uint8_t
	{
		eSeverityLevelTrace   = 0,
		eSeverityLevelDebug   = 1,
		eSeverityLevelInfo    = 2,
		eSeverityLevelWarning = 3,
		eSeverityLevelError   = 4,
		eSeverityLevelFatal   = 5,
	};

	API_ENGINE_KERNEL constexpr std::string_view severity_level_to_string( ESeverityLevel level )
	{
		constexpr std::string_view levels[] = { "TRACE", "DEBUG", "INFO", "WARNING", "ERROR", "FATAL" };
		return levels[ level ];
	}

	API_ENGINE_KERNEL constexpr ESeverityLevel severity_level_from_string( std::string_view level )
	{
		using namespace std::string_view_literals;
		switch ( utils::const_hash( level ) ) {
			case utils::const_hash( "TRACE"sv ):   return eSeverityLevelTrace;
			case utils::const_hash( "DEBUG"sv ):   return eSeverityLevelDebug;
			case utils::const_hash( "INFO"sv ):    return eSeverityLevelInfo;
			case utils::const_hash( "WARNING"sv ): return eSeverityLevelWarning;
			case utils::const_hash( "ERROR"sv ):   return eSeverityLevelError;
			case utils::const_hash( "FATAL"sv ):   return eSeverityLevelFatal;
			default:			       return eSeverityLevelFatal;
		}
	}

	abstract_class ILogger : public TInterface< ILogger >
	{
	public:
		virtual void log( ESeverityLevel lvl, std::string && message, std::source_location loc ) = 0;

		template< class... Args > void __log_impl( ESeverityLevel lvl, const std::string_view format, Args... args, std::source_location loc = std::source_location::current( ) )
		{
			const auto messages = fmt::vformat( format, fmt::make_format_args( std::forward< Args >( args )... ) );
			this->log( lvl, std::move( messages ), loc );
		}
		template< class... Args > inline void trace( const std::string_view format, Args... args, std::source_location loc = std::source_location::current( ) )
		{
			this->__log_impl( eSeverityLevelTrace, format, args..., loc );
		};
		template< class... Args > inline void debug( const std::string_view format, Args... args, std::source_location loc = std::source_location::current( ) )
		{
			this->__log_impl( eSeverityLevelDebug, format, args..., loc );
		};
		template< class... Args > inline void info( const std::string_view format, Args... args, std::source_location loc = std::source_location::current( ) )
		{
			this->__log_impl( eSeverityLevelInfo, format, args..., loc );
		};
		template< class... Args > inline void warning( const std::string_view format, Args... args, std::source_location loc = std::source_location::current( ) )
		{
			this->__log_impl( eSeverityLevelWarning, format, args..., loc );
		};
		template< class... Args > inline void error( const std::string_view format, Args... args, std::source_location loc = std::source_location::current( ) )
		{
			this->__log_impl( eSeverityLevelError, format, args..., loc );
		};
		template< class... Args > inline void fatal( const std::string_view format, Args... args, std::source_location loc = std::source_location::current( ) )
		{
			this->__log_impl( eSeverityLevelFatal, format, args..., loc );
		};

		virtual ~ILogger( ) override = default;
	};

	__INTERFACE_INSTANCE( ILogger, logger );

}    // namespace oloproxx::kernel

#endif	  //LOGGER_HPP
