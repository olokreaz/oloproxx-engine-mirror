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

#ifndef UTILS_HPP
#define UTILS_HPP

#include <llvm/ADT/StringRef.h>

namespace oloproxx_engine::core::utils {
	constexpr size_t hash( const llvm::StringRef str )
	{
		size_t hash = 5381;
		for ( const auto& c : str ) hash = ( hash << 5 ) + hash + c;
		return hash;
	}
}    // namespace oloproxx_engine::core::utils

#endif	  //UTILS_HPP
