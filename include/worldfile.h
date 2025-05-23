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
// Created by olokr on 04.04.2025.
//

#ifndef WORLD_FILE_H
#define WORLD_FILE_H

#pragma once

#include <nvector.h>

#define IDWORLDHEADER	(('O'<<24)+('O'<<16)+('W'<<8)+'D')
#define IDSECTIONHEADER	(('O'<<24)+('O'<<16)+('S'<<8)+'C')

#ifndef _DEF_BYTE_
#define _DEF_BYTE_
typedef unsigned char	byte;
typedef unsigned short	word;
#endif

struct chunk_header_t {
	word chunk_id;
	word flags;
};

typedef struct chunk_version1_t {
	chunk_header_t header;
	byte *data; // max 4096 blocks
} chunk_t;

struct chunk_table_element_t {
	word chunk_id;
	chunk_t * pData;
};

struct chunk_tanle_t {
	word chunk_count;
	chunk_table_element_t *pTable;
};

struct section_header_t {
	word section_id;
	chunk_tanle_t table;
};

typedef struct world_section_verison1_t {
	const word MAGIC = IDSECTIONHEADER;
	const word VERSION = 1;
	word chunk_count;
	chunk_t *pChunks;
} world_section_t;

typedef struct world_version1_t {
	const word MAGIC = IDWORLDHEADER;
	const word VERSION = 1;
	char world_name[64];
} world_t;

#endif // WORLD_FILE_H