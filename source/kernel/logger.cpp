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

#include <boost/log/core.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/sinks/async_frontend.hpp>
#include <boost/log/sinks/text_ostream_backend.hpp>
#include <boost/log/sources/severity_channel_logger.hpp>
#include <boost/log/trivial.hpp>
#include <boost/log/utility/setup/common_attributes.hpp>
#include <boost/log/utility/setup/console.hpp>
#include <boost/log/utility/setup/file.hpp>
#include <boost/shared_ptr.hpp>

namespace logging  = boost::log;
namespace sinks	   = boost::log::sinks;
namespace keywords = boost::log::keywords;
namespace expr	   = boost::log::expressions;

class CLogger final : public oloproxx::kernel::ILogger
{
public:
	oloproxx::kernel::EStatusInit initialize( ) override
	{
		return oloproxx::kernel::eInterfaceStatusInitOk;
	}

	void shutdown( ) override
	{
	}
};

__INTERFACE_INSTANCE_IMPL( oloproxx::kernel, ILogger, logger, CLogger );
