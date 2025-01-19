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

#include <kernel/logger.hpp>

class CLogger : public oloproxx::kernel::ILogger
{
public:
	constexpr std::string_view interface_name( ) override
	{
	}
	oloproxx::kernel::EStatusInit initialize( ) override
	{
	}
	~CLogger( ) override;
	void shutdown( ) override;
};

__INTERFACE_INSTANCE_IMPL( oloproxx::kernel::ILogger, CLogger, logger )
