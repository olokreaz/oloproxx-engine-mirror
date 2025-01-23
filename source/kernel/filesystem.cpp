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
{};
class CDirectory : public oloproxx::kernel::IDirectory
{};

class CFilesystem : public oloproxx::kernel::IFilesystem
{
public:
	oloproxx::kernel::EStatusInit initialize( ) override
	{
	}

	void shutdown( ) override
	{
	}

	boost::asio::awaitable< std::unique_ptr< oloproxx::kernel::IFile > > async_open_file( const std::filesystem::path&	  path,
											      oloproxx::kernel::IFile::SOptions&& options ) override;

	boost::asio::awaitable< std::unique_ptr< oloproxx::kernel::IDirectory > > async_open_directory( const std::filesystem::path& path ) override;

	std::unique_ptr< oloproxx::kernel::IFile > sync_open_file( const std::filesystem::path&	       path,
								   oloproxx::kernel::IFile::SOptions&& options ) override;

	std::unique_ptr< oloproxx::kernel::IDirectory > sync_open_directory( const std::filesystem::path& path ) override;

	~CFilesystem( ) override;
};
