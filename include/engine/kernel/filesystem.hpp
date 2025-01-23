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

	enum EFileMode : uint8_t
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
		struct SOptions
		{
			int read       : 1;
			int write      : 1;
			int append     : 1;
			int create     : 1;
			int truncate   : 1;
			int binary     : 1;
			int text       : 1;
			int random     : 1;
			int sequential : 1;
			int no_buffer  : 1;
			int reserved1  : 22;
		};

	public:
		virtual bool exists( );
		virtual bool is_type( EFileType type );

		virtual IDirectory* as_directory( );
	};

	abstract_class IDirectory
	{
	public:
		struct SOptions
		{
			int create_recursive : 1;
			int reserved1	     : 31;
		};

	public:
		virtual bool exists( );

		virtual bool remove( );

		virtual EFilesystemError create( );
		virtual EFilesystemError create_recursive( );
	};

	abstract_class IFilesystem : public TInterface< IFilesystem >
	{
	public:
		virtual boost::asio::awaitable< std::unique_ptr< IFile > >	async_open_file( const std::filesystem::path& path,
												 IFile::SOptions&&	      options
												 = IFile::SOptions{ .read = 1 } );
		virtual boost::asio::awaitable< std::unique_ptr< IDirectory > > async_open_directory( const std::filesystem::path& path );

		virtual std::unique_ptr< IFile > sync_open_file( const std::filesystem::path& path, IFile::SOptions&& options );

		virtual std::unique_ptr< IDirectory > sync_open_directory( const std::filesystem::path& path );
	};

	__INTERFACE_INSTANCE( IFilesystem, filesystem )

}    // namespace oloproxx::kernel
