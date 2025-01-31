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
// Created by olokr on 29.01.2025.
//

#pragma once

#include <engine/kernel/iinterface.hpp>

namespace oloproxx::kernel {
	abstract_class IReporter : public CInterfaceT< IReporter >
	{
	protected:
	public:
		virtual ~IReporter( )			     = default;
		virtual void Msg( const char* Fmt, ... )     = 0;
		virtual void Warning( const char* Fmt, ... ) = 0;
		virtual void Error( const char* Fmt, ... )   = 0;
	};
}    // namespace oloproxx::kernel

__INTERFACE_INSTANCE( oloproxx::kernel::IReporter, Report )
