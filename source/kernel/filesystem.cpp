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
#include <kernel/filesystem.hpp>

#include <boost/filesystem.hpp>

class CFile : public oloproxx::kernel::IFile
{
public:
	CFile( const std::filesystem::path& path )
	{
	}
};

class CDirectory : public oloproxx::kernel::IDirectory
{
public:
	CDirectory( const std::filesystem::path& path )
	{
	}

	awaitable< bool > exist( )
	{
		//
		co_return false;
	}
};

class CFilesystem : public oloproxx::kernel::IFilesystem
{
public:
	oloproxx::kernel::EStatusInit initialize( ) override
	{
	}

	void shutdown( ) override
	{
	}

	std::unique_ptr< oloproxx::kernel::IFile > open_file( const std::filesystem::path& path ) override
	{
		auto pFile = std::make_unique< CFile >( path );
		assert( pFile && "Didn't create a file object." );
		return pFile;
	}

	std::unique_ptr< oloproxx::kernel::IDirectory > open_directory( const std::filesystem::path& path ) override
	{
		auto pDirectory = std::unique_ptr< CDirectory >( new CDirectory( path ) );
	}

	~CFilesystem( ) override;
};
