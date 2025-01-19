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

#ifndef IINTERFACE_HPP
#define IINTERFACE_HPP

#include <engine/kernel/meta.hpp>

#define __INTERFACE_INSTANCE( Interface, name ) Interface* name( );
#define __INTERFACE_INSTANCE_IMPL( Interface, IMPL, name )                                                                                           \
	Interface* name( )                                                                                                                           \
	{                                                                                                                                            \
		static IMPL instance;                                                                                                                \
		return &instance;                                                                                                                    \
	}

namespace oloproxx::kernel {
	enum EStatusInit
	{
		eInterfaceStatusInitOk	  = 0,
		eInterfaceStatusInitError = 1,
	};

	abstract_class IInterface
	{
	public:
		virtual EStatusInit initialize( ) = 0;
		virtual void	    shutdown( )	  = 0;

		virtual constexpr std::string_view interface_name( ) = 0;

		virtual ~IInterface( ) = default;
	};

	template< class T, class... ArgsT > class CInterface : IInterface
	{
	protected:
		CInterface( ) = default;

	public:
		constexpr std::string_view interface_name( ) override
		{
			return oloproxx_engine::kernel::meta::extract_type_name< T >( );
		}
	};
}    // namespace oloproxx::core

#endif	  //IINTERFACE_HPP
