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

#ifndef CORE_HPP
#define CORE_HPP

// #include <alpaca/alpaca.h>
// #include <fixed_string.hpp>
#include <algorithm>
#include <ctre.hpp>
#include <ranges>
#include <string_view>

namespace oloproxx_engine::core {
	namespace details {
		template< class T > constexpr std::string_view get_meta_engine_name( )
		{
			std::string_view func_sig = __FUNCSIG__;
			auto		 start	  = func_sig.find_first_of( "[" );
			auto		 end	  = func_sig.find_first_of( "]" );
			return func_sig.substr( start + 5, end - start - 5 );
		}
	}    // namespace details

	// Initialize the engine
	API_ENGINE_CORE void init( );
	API_ENGINE_CORE void shutdown( );

	API_ENGINE_CORE int& exit_code( );
	API_ENGINE_CORE void exit( bool force = false );

	class API_ENGINE_CORE __IEngine
	{
	protected:
		__IEngine( ) = default;

	public:
		virtual void startup( )	 = 0;
		virtual void shutdown( ) = 0;
	};

	template< class T > class IEngine : public __IEngine
	{};

}    // namespace oloproxx_engine::core

#endif	  //CORE_HPP
