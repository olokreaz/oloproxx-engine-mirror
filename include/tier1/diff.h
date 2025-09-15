//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
// Serialization/unserialization buffer
//=============================================================================//

#ifndef DIFF_H
#define DIFF_H
#pragma once

int FindDiffs( const uint8 *NewBlock, const uint8 *OldBlock,
			  int NewSize, int OldSize, int &DiffListSize,uint8 *Output,uint32 OutSize);

int FindDiffsForLargeFiles( const uint8 *NewBlock,
			    const uint8 *OldBlock,
						   int NewSize, int OldSize, int &DiffListSize,uint8 *Output,
						   uint32 OutSize,
						   int hashsize=65536);

void ApplyDiffs( const uint8 *OldBlock, const uint8 *DiffList,
                int OldSize, int DiffListSize, int &ResultListSize,uint8 *Output,uint32 OutSize);

int FindDiffsLowMemory( const uint8 *NewBlock, const uint8 *OldBlock,
					   int NewSize, int OldSize, int &DiffListSize,uint8 *Output,uint32 OutSize);

#endif

