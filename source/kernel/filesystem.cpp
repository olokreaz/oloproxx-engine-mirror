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

class CFilesystem : public oloproxx::kernel::IFilesystem
{
	phmap::flat_hash_map< std::string, void* > m_files;

public:
	CFilesystem( ) = default;
	oloproxx::kernel::EStatusInit initialize( ) override { return oloproxx::kernel::eInterfaceStatusInitOk; }
	void			      shutdown( ) override {}
};

__INTERFACE_INSTANCE_IMPL( oloproxx::kernel, IFilesystem, FileSystem, CFilesystem )

// DeepSeek: openrouter.ai token key: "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"
