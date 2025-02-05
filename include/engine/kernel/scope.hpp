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
// Created by olokr on 30.01.2025.
//

#pragma once
#include <utility>

namespace oloproxx::utils {
	namespace details {
		template< class CallableT > concept Callable = requires( CallableT c ) { c( ); };
	}    // namespace details

	template< details::Callable Callable > class CScopeCallbackT
	{
		Callable m_callback;

	public:
		CScopeCallbackT( )				     = delete;
		CScopeCallbackT( const CScopeCallbackT& )	     = delete;
		CScopeCallbackT& operator=( const CScopeCallbackT& ) = delete;
		CScopeCallbackT( CScopeCallbackT&& other ) noexcept
		{
			if ( this != &other ) {
				m_callback = std::move( other.m_callback );
				other.Disable( );
			}
		}

		CScopeCallbackT& operator=( CScopeCallbackT&& other ) noexcept
		{
			if ( this != &other ) {
				m_callback = std::move( other.m_callback );
				other.Disable( );
			}
			return *this;
		}

		CScopeCallbackT( Callable&& callback ) : m_callback( std::forward< Callable >( callback ) ) {}

		void Disable( )
		{
			m_callback = [] {};
		}

		~CScopeCallbackT( ) { m_callback( ); }
	};
}    // namespace oloproxx::utils
