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

#ifndef META_HPP
#define META_HPP

#include <string_view>

namespace oloproxx::kernel::meta {
	template< class T > constexpr static inline std::string_view extract_type_name( )
	{
		constexpr std::string_view func_sig = __FUNCSIG__;

		constexpr auto start = func_sig.find_first_of( "[" );
		constexpr auto end   = func_sig.find_first_of( "]" );

		return func_sig.substr( start + 5, end - start - 5 );
	}
}    // namespace oloproxx::kernel::meta
#endif	  //META_HPP
