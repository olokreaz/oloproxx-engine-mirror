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
// Created by olokr on 22.01.2025.
//

#pragma once
#include <boost/noncopyable.hpp>

#include <cassert>
#include <vector>

#include "iinterface.hpp"

namespace oloproxx::kernel::fs {

	enum EFilesystemError : uint8_t
	{
	};

	enum EFilesystemOpenMode
	{
	};
	struct handel_t;

	abstract_class IFilesystem : public TInterface< IFilesystem >
	{
	public:
		virtual void			   mapped_file( const std::string_view path ) = 0;
		virtual std::vector< std::string > directory( const std::string_view path )   = 0;

		virtual handel_t* open( const std::string_view path, EFilesystemOpenMode mode ) = 0;
		virtual void	  close( const handel_t* handle )				= 0;
	};

}    // namespace oloproxx::kernel::fs

__INTERFACE_INSTANCE( oloproxx::kernel::fs::IFilesystem, filesystem )
