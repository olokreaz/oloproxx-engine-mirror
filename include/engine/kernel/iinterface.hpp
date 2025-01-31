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

#include <engine/kernel/core.hpp>
#include <engine/kernel/meta.hpp>

#define __INTERFACE_INSTANCE( Interface, name ) Interface& name( );
#define __INTERFACE_INSTANCE_IMPL( Space, Interface, Name, IMPL )                                                                                                                                                                                        \
	::IMPL				g_##Name;                                                                                                                                                                                                        \
	Space::Interface*		g_p##Name	    = &g_##Name;                                                                                                                                                                                 \
	::oloproxx::kernel::IInterface* g_pInterface_##Name = &g_##Name;                                                                                                                                                                                 \
	Space::Interface&		Name( ) { return g_##Name; }

namespace oloproxx::kernel {
	enum EStatusInit
	{
		eInterfaceStatusInitOk	  = 0,
		eInterfaceStatusInitError = 1,
	};

	abstract_class IInterface
	{
		friend void oloproxx::kernel::init( const char* cmdline );
		friend void oloproxx::kernel::shutdown( );

	protected:
		IInterface( )			  = default;
		virtual EStatusInit initialize( ) = 0;
		virtual void	    shutdown( )	  = 0;

	public:
		virtual constexpr std::string_view interface_name( ) = 0;

		virtual ~IInterface( ) = default;
	};

	template< class T > class CInterfaceT : public IInterface
	{
	protected:
		CInterfaceT( ) {}

	public:
		// TInterface( const TInterface& )		    = delete;
		// TInterface( const TInterface&& )	    = delete;
		// TInterface& operator=( const TInterface&& ) = delete;
		// TInterface& operator=( const TInterface& )  = delete;

		virtual ~CInterfaceT( ) override = default;

		constexpr std::string_view interface_name( ) override { return oloproxx::kernel::meta::extract_type_name< T >( ); }
	};
}    // namespace oloproxx::kernel

#endif	  //IINTERFACE_HPP
