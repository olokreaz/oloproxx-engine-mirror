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

#include <engine/kernel/iinterface.hpp>
#include <engine/kernel/utils.hpp>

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
			case utils::const_hash( "TRACE"sv )  : return eSeverityLevelTrace;
			case utils::const_hash( "DEBUG"sv )  : return eSeverityLevelDebug;
			case utils::const_hash( "INFO"sv )   : return eSeverityLevelInfo;
			case utils::const_hash( "WARNING"sv ): return eSeverityLevelWarning;
			case utils::const_hash( "ERROR"sv )  : return eSeverityLevelError;
			case utils::const_hash( "FATAL"sv )  : return eSeverityLevelFatal;
			default				     : return eSeverityLevelFatal;
		}
	}

	abstract_class ILogger : public TInterface< ILogger >
	{
	public:
		/*


		*/
		virtual ~ILogger( ) override = default;
	};

	ILogger* logger( );

}    // namespace oloproxx::kernel

#endif	  //LOGGER_HPP
