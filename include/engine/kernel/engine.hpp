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
// Created by olokr on 14.01.2025.
//

#ifndef ENGINE_HPP
#define ENGINE_HPP

#include <engine/kernel/meta.hpp>
#include <string_view>

namespace oloproxx_engien {
	class IEngine
	{

	protected:
		IEngine( ) = default;

	public:
		virtual void			   init( )     = 0;
		virtual void			   shutdown( ) = 0;
		virtual constexpr std::string_view get_name( ) = 0;
	};

	template< class T > class TEngine : public IEngine
	{
		static inline auto x = 0;

	public:
		virtual void init( ) override	  = 0;
		virtual void shutdown( ) override = 0;

		constexpr std::string_view get_name( ) override
		{
			return oloproxx_engine::core::meta::extract_type_name< T >( );
		}
	};

	class CEngine : TEngine< CEngine >
	{
		CEngine( ) = default;
	};
}    // namespace oloproxx_engien

#endif	  //ENGINE_HPP
