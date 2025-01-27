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

#include <boost/asio.hpp>
#include <boost/filesystem.hpp>
#include <parallel_hashmap/phmap.h>

#include <fast_io.h>
#include <fast_io_core.h>
#include <fast_io_device.h>
#include <fast_io_hosted.h>
#include <fast_io_legacy.h>

#include <filesystem>

namespace fio = fast_io;
using namespace oloproxx::kernel::fs;

struct oloproxx::kernel::fs::handel_t
{
	fio::native_file file;
	std::string_view path;
};

class CFilesystem : public IFilesystem
{
	phmap::flat_hash_map< std::string, handel_t > m_files;

public:
	CFilesystem( ) = default;
	oloproxx::kernel::EStatusInit initialize( ) override { return oloproxx::kernel::eInterfaceStatusInitOk; }
	void			      shutdown( ) override {}

	handel_t* open( const std::string_view path, EFilesystemOpenMode mode ) override { return &m_files[ path ]; }

	void close( const handel_t* h ) override
	{
		auto handel = m_files[ h->path ];
		fio::flush( handel.file );
		handel.file.close( );
		m_files.erase( h->path );
	}

	void			   mapped_file( const std::string_view path ) override {}
	std::vector< std::string > directory( const std::string_view path ) override { return { }; }
};

__INTERFACE_INSTANCE_IMPL( oloproxx::kernel::fs, IFilesystem, filesystem, CFilesystem )
