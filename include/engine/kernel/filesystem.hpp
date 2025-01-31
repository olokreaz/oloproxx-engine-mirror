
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
#include "iinterface.hpp"

#include <boost/noncopyable.hpp>
#include <steam/steamtypes.h>

#include <cassert>
#include <vector>

typedef void *FileHandle_t;
typedef void *FileCacheHandle_t;

enum FileMode_t
{
	FM_BINARY,
	FM_TEXT
};

enum FileType_t
{
	FT_NORMAL,
	FT_PACK_BINARY,
	FT_PACK_TEXT,
	FT_MEMORY_BINARY,
	FT_MEMORY_TEXT
};

enum FileSystemSeek_t
{
	FILESYSTEM_SEEK_HEAD	= SEEK_SET,
	FILESYSTEM_SEEK_CURRENT = SEEK_CUR,
	FILESYSTEM_SEEK_TAIL	= SEEK_END,
};

namespace oloproxx::kernel {
	abstract_class IFilesystem : public CInterfaceT< IFilesystem >
	{
	public:
		virtual FileHandle_t Open( const char *filename, const char *options, unsigned flags, int64 *size ) = 0;
		virtual void	     Close( FileHandle_t file )							    = 0;
		virtual void	     Seek( FileHandle_t file, int64 pos, FileSystemSeek_t seekType )		    = 0;
		virtual long	     Tell( FileHandle_t file )							    = 0;
		virtual int	     Eof( FileHandle_t file )							    = 0;
		virtual int	     Read( void *dest, size_t destSize, size_t size, FileHandle_t file )	    = 0;
		virtual int	     Write( const void *src, size_t size, FileHandle_t file )			    = 0;
		virtual bool	     SetMode( FileHandle_t file, FileMode_t mode )				    = 0;
		virtual int	     Error( FileHandle_t file )							    = 0;
		virtual int	     Flush( FileHandle_t file )							    = 0;
		virtual int64	     Size( FileHandle_t file )							    = 0;
		virtual void	     SetBufferSize( FileHandle_t file, unsigned nBytes )			    = 0;
		virtual int	     Stat( FileHandle_t file, struct _stat * buf )				    = 0;

	protected:
		virtual FILE  *FS_fopen( const char *filename, const char *options, unsigned flags, int64 *size ) = 0;
		virtual void   FS_setbufsize( FILE * fp, unsigned nBytes )					  = 0;
		virtual void   FS_fclose( FILE * fp )								  = 0;
		virtual void   FS_fseek( FILE * fp, int64 pos, int seekType )					  = 0;
		virtual long   FS_ftell( FILE * fp )								  = 0;
		virtual int    FS_feof( FILE * fp )								  = 0;
		virtual size_t FS_fread( void *dest, size_t destSize, size_t size, FILE *fp )			  = 0;
		virtual size_t FS_fwrite( const void *src, size_t size, FILE *fp )				  = 0;
		virtual bool   FS_setmode( FILE * fp, FileMode_t mode )						  = 0;
		virtual int    FS_ferror( FILE * fp )								  = 0;
		virtual int    FS_fflush( FILE * fp )								  = 0;
		virtual int    FS_stat( const char *path, struct _stat *buf )					  = 0;
	};

}    // namespace oloproxx::kernel

__INTERFACE_INSTANCE( oloproxx::kernel::IFilesystem, FileSystem )
