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
// Created by olokr on 10.03.2025.
//

#pragma once

#include "appframework/IAppSystem.h"
#include "tier0/platform.h"
#include "tier1/interface.h"

#define CLIENTCONFIG_INTERFACE_VERSION "ClientConfig"
#define ENGINECONFIG_INTERFACE_VERSION "EngineConfig"
#define SERVERCONFIG_INTERFACE_VERSION "ServerConfig"

abstract_class IConfig : public IAppSystem
{
public:
	virtual const char* GetString( const char* key, const char* defVal = nullptr ) = 0;
	virtual float	    GetFloat( const char* key, float defVal = 0.0f )	       = 0;
	virtual int64	    GetInt( const char* key, int64 defVal = 0 )		       = 0;

	virtual const char* GetConfigName( )	= 0;
	virtual const char* GetConfgiVersion( ) = 0;
};
