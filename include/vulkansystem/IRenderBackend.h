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
// Created by olokr on 23.02.2025.
//

#pragma once

#include "appframework/IAppSystem.h"

#define VULKAN_SYSTEM_INTERFACE_VERSION "RenderBackend"

abstract_class IRenderBackend : public IAppSystem
{
public:
	virtual InitReturnVal_t Init( )					     = 0;
	virtual void		Shutdown( )				     = 0;
	virtual bool		Connect( CreateInterfaceFn factory )	     = 0;
	virtual void		Disconnect( )				     = 0;
	virtual void*		QueryInterface( const char* pInterfaceName ) = 0;

	virtual int GetCurrentAdapter( )	= 0;
	virtual int GetModeCount( int adapter ) = 0;
	virtual int GetAdapterCount( )		= 0;

	virtual void AttachToWindow( void* hwnd ) = 0;
	virtual void DetachFromWindow( )	  = 0;
};