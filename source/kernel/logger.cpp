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
//
#include <boost/log/attributes/constant.hpp>
#include <boost/log/attributes/named_scope.hpp>
#include <boost/log/attributes/scoped_attribute.hpp>
//
#include <boost/log/core.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/sinks/async_frontend.hpp>
#include <boost/log/sinks/text_ostream_backend.hpp>
#include <boost/log/sources/logger.hpp>
#include <boost/log/sources/severity_channel_logger.hpp>
#include <boost/log/trivial.hpp>
#include <boost/log/utility/setup/common_attributes.hpp>
#include <boost/log/utility/setup/console.hpp>
#include <boost/log/utility/setup/file.hpp>
#include <boost/scope_exit.hpp>
#include <boost/shared_ptr.hpp>

namespace logging  = boost::log;
namespace src	   = logging::sources;
namespace sinks	   = boost::log::sinks;
namespace keywords = boost::log::keywords;
namespace expr	   = boost::log::expressions;

std::string_view ExtractFuncName( const std::string_view func_name )
{
	auto pos = func_name.find_first_of( '(' );
	if ( pos == std::string_view::npos ) return func_name;
	std::string_view tmp = func_name.substr( 0, pos );
	pos		     = tmp.find_last_of( ' ' );
	tmp		     = tmp.substr( pos + 1 );
	return tmp;
}

std::string_view ExtractFileName( const std::string_view file_name )
{
	auto pos = file_name.find_last_of( "\\/" );
	if ( pos == std::string_view::npos ) return file_name;
	return file_name.substr( pos + 1 );
}

#include <kernel/scope.hpp>

class CLogger final : public oloproxx::kernel::ILogger
{
	src::severity_logger< logging::trivial::severity_level > m_logger;
	static thread_local std::string				 m_scooped_name;

public:
	CLogger( )  = default;
	~CLogger( ) = default;
	oloproxx::kernel::EStatusInit initialize( ) override
	{
		logging::add_common_attributes( );
		logging::add_console_log( std::clog, logging::keywords::format = "[%TimeStamp%] [%Severity%] %Message%" );
		logging::add_file_log( logging::keywords::file_name	      = "logs/app_%N.log",
				       logging::keywords::rotation_size	      = 10 * 1024 * 1024,    // 10 MB
				       logging::keywords::time_based_rotation = logging::sinks::file::rotation_at_time_point( 0, 0, 0 ),
				       logging::keywords::format	      = "[%TimeStamp%] [%Severity%] %Message%" );

		return oloproxx::kernel::eInterfaceStatusInitOk;
	}
	void shutdown( ) override {}

	void Log( oloproxx::kernel::ESeverityLevel lvl, const std::string_view message, const std::source_location loc ) override
	{
		const auto boost_severity = static_cast< logging::trivial::severity_level >( lvl );
		BOOST_LOG_SEV( m_logger, boost_severity ) << ExtractFileName( loc.file_name( ) ) << ":" << loc.line( ) << " " << ExtractFuncName( loc.function_name( ) ) << "(...): " << message;
	}

	auto scooped_name( std::string name )
	{
		m_scooped_name = std::move( name );
		return oloproxx::utils::CScopeCallbackT( [] { m_scooped_name.clear( ); } );
	}
};

__INTERFACE_INSTANCE_IMPL( oloproxx::kernel, ILogger, Logger, CLogger );
