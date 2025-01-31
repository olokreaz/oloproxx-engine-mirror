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

#include "kernel/filesystem.hpp"
#include "kernel/logger.hpp"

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
	phmap::flat_hash_map< std::string, FileHandle_t > m_files;

protected:
	oloproxx::kernel::EStatusInit initialize( ) override { return oloproxx::kernel::eInterfaceStatusInitOk; }
	void			      shutdown( ) override {}

public:
	CFilesystem( ) = default;
	~CFilesystem( ) override;
	FileHandle_t Open( const char* filename, const char* options, unsigned flags, int64* size ) override;
	void	     Close( FileHandle_t file ) override;
	void	     Seek( FileHandle_t file, int64 pos, FileSystemSeek_t seekType ) override;
	long	     Tell( FileHandle_t file ) override;
	int	     Eof( FileHandle_t file ) override;
	int	     Read( void* dest, size_t destSize, size_t size, FileHandle_t file ) override;
	int	     Write( const void* src, size_t size, FileHandle_t file ) override;
	bool	     SetMode( FileHandle_t file, FileMode_t mode ) override;
	int	     Error( FileHandle_t file ) override;
	int	     Flush( FileHandle_t file ) override;
	int64	     Size( FileHandle_t file ) override;
	void	     SetBufferSize( FileHandle_t file, unsigned nBytes ) override;
	int	     Stat( FileHandle_t file, struct _stat64i32* buf ) override;

protected:
	FILE*  FS_fopen( const char* filename, const char* options, unsigned flags, int64* size ) override;
	void   FS_setbufsize( FILE* fp, unsigned nBytes ) override;
	void   FS_fclose( FILE* fp ) override;
	void   FS_fseek( FILE* fp, int64 pos, int seekType ) override;
	long   FS_ftell( FILE* fp ) override;
	int    FS_feof( FILE* fp ) override;
	size_t FS_fread( void* dest, size_t destSize, size_t size, FILE* fp ) override;
	size_t FS_fwrite( const void* src, size_t size, FILE* fp ) override;
	bool   FS_setmode( FILE* fp, FileMode_t mode ) override;
	int    FS_ferror( FILE* fp ) override;
	int    FS_fflush( FILE* fp ) override;
	int    FS_stat( const char* path, struct _stat64i32* buf ) override;
};

__INTERFACE_INSTANCE_IMPL( oloproxx::kernel, IFilesystem, FileSystem, CFilesystem )

CFilesystem::~CFilesystem( ) {}

FileHandle_t CFilesystem::Open( const char* filename, const char* options, unsigned flags, int64* size ) { throw std::logic_error( "Not implemented" ); }

void CFilesystem::Close( FileHandle_t file ) { throw std::logic_error( "Not implemented" ); }

void CFilesystem::Seek( FileHandle_t file, int64 pos, FileSystemSeek_t seekType ) { throw std::logic_error( "Not implemented" ); }

long CFilesystem::Tell( FileHandle_t file ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::Eof( FileHandle_t file ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::Read( void* dest, size_t destSize, size_t size, FileHandle_t file ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::Write( const void* src, size_t size, FileHandle_t file ) { throw std::logic_error( "Not implemented" ); }

bool CFilesystem::SetMode( FileHandle_t file, FileMode_t mode ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::Error( FileHandle_t file ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::Flush( FileHandle_t file ) { throw std::logic_error( "Not implemented" ); }

int64 CFilesystem::Size( FileHandle_t file ) { throw std::logic_error( "Not implemented" ); }

void CFilesystem::SetBufferSize( FileHandle_t file, unsigned nBytes ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::Stat( FileHandle_t file, struct _stat64i32* buf ) { throw std::logic_error( "Not implemented" ); }
//
FILE* CFilesystem::FS_fopen( const char* filename, const char* options, unsigned flags, int64* size ) { throw std::logic_error( "Not implemented" ); }

void CFilesystem::FS_setbufsize( FILE* fp, unsigned nBytes ) { throw std::logic_error( "Not implemented" ); }

void CFilesystem::FS_fclose( FILE* fp ) { throw std::logic_error( "Not implemented" ); }

void CFilesystem::FS_fseek( FILE* fp, int64 pos, int seekType ) { throw std::logic_error( "Not implemented" ); }

long CFilesystem::FS_ftell( FILE* fp ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::FS_feof( FILE* fp ) { throw std::logic_error( "Not implemented" ); }

size_t CFilesystem::FS_fread( void* dest, size_t destSize, size_t size, FILE* fp ) { throw std::logic_error( "Not implemented" ); }

size_t CFilesystem::FS_fwrite( const void* src, size_t size, FILE* fp ) { throw std::logic_error( "Not implemented" ); }

bool CFilesystem::FS_setmode( FILE* fp, FileMode_t mode ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::FS_ferror( FILE* fp ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::FS_fflush( FILE* fp ) { throw std::logic_error( "Not implemented" ); }

int CFilesystem::FS_stat( const char* path, struct _stat64i32* buf ) { throw std::logic_error( "Not implemented" ); }

// DeepSeek: openrouter.ai token key: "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"
