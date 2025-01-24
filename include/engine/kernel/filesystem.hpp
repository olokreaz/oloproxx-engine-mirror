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
#include <filesystem>

#include "iinterface.hpp"

#include <boost/asio/awaitable.hpp>

namespace oloproxx::kernel {

	enum EFilesystemError : uint8_t
	{
	};

	enum EFileMode : uint32_t
	{
		eFileModeRead	    = 1 << 0,
		eFileModeWrite	    = 1 << 1,
		eFileModeAppend	    = 1 << 2,
		eFileModeCreate	    = 1 << 3,
		eFileModeTruncate   = 1 << 4,
		eFileModeBinary	    = 1 << 5,
		eFileModeText	    = 1 << 6,
		eFileModeRandom	    = 1 << 7,
		eFileModeSequential = 1 << 8,
		eFileModeNoBuffer   = 1 << 9,
	};

	enum EFileType : uint8_t
	{
		eFileTypeFile,
		eFileTypeDirectory,
	};

	abstract_class IDirectory;

	abstract_class IFile
	{
	public:
		template< class T > using awaitable = boost::asio::awaitable< T >;

	public:
		//
		virtual ~IFile( ) = default;
	};

	abstract_class IDirectory
	{
	public:
		template< class T > using awaitable = boost::asio::awaitable< T >;

	public:
		//
		virtual ~IDirectory( ) = default;
	};

	abstract_class IFilesystem : public TInterface< IFilesystem >
	{
	public:
		template< class T > using awaitable = boost::asio::awaitable< T >;

	public:
		/*/Sync/*/
		virtual std::unique_ptr< IFile >      open_file( const std::filesystem::path& path );
		virtual std::unique_ptr< IDirectory > open_directory( const std::filesystem::path& path );

	private:
		boost::asio::io_context* m_io_context;
	};

	__INTERFACE_INSTANCE( IFilesystem, filesystem )

}    // namespace oloproxx::kernel
