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

#include "iconfig.h"

#include "tier0/platform.h"

#include "tier1/tier1.h"

#include "utlhashdict.h"

#include <utlhashtable.h>
#include <utlmap.h>

#include <string>
#include <variant>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CGeneralConfig : public CTier1AppSystem< IConfig >
{
	typedef CTier1AppSystem< IConfig > BaseClass;

public:
	CGeneralConfig( ) {
		m_configs.SetLessFunc( []( const std::string& lhs, const std::string& rhs ) { return lhs < rhs; } );

		using namespace std::string_literals;

		m_configs.Insert( "engine/name", "Game"s );
		m_configs.Insert( "engine/version", MAKE_VERSION( 0, 0, 0 ) );

	};

	~CGeneralConfig( ) { m_configs.Purge( ); };

public:
	InitReturnVal_t Init( ) override;
	void		Shutdown( ) override;
	bool		Connect( CreateInterfaceFn factory ) override;
	void		Disconnect( ) override;

	void* QueryInterface( const char* pInterfaceName ) override
	{
		if ( Q_strcmp( pInterfaceName, CLIENTCONFIG_INTERFACE_VERSION ) == 0 ) return this;
		return nullptr;
	}

public:
	const char* GetString( const char* key, const char* defVal = nullptr ) override;
	float	    GetFloat( const char* key, float defVal = 0.0f ) override;
	int64	    GetInt( const char* key, int64 defVal = 0 ) override;
	const char* GetConfigName( ) override;
	const char* GetConfgiVersion( ) override;


private:
	struct Node_t
	{
		std::variant< int64, float, std::string > data;
		enum cass
		{
			T_INT,
			T_FLOAT,
			T_STRING
		} type;
		Node_t( ) : type{ T_STRING } { data = std::string( ); }
		Node_t( const std::string& str ) : type{ T_STRING } { data = str; }
		Node_t( const int64 i64 ) : data{ }, type{ T_INT } { data = i64; }
		explicit Node_t( const float fl ) : data{ }, type{ T_FLOAT } { data = fl; }
		~Node_t( ) { data.index( ); }
	};

	CUtlMap< std::string, Node_t > m_configs;
};

static CGeneralConfig s_GeneralConfig;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CGeneralConfig, IConfig, ENGINECONFIG_INTERFACE_VERSION, s_GeneralConfig );

InitReturnVal_t CGeneralConfig::Init( )
{
	auto retVal = BaseClass::Init( );
	if ( retVal != INIT_OK ) return retVal;
	return INIT_OK;
}

void CGeneralConfig::Shutdown( ) { BaseClass::Shutdown( ); }

bool CGeneralConfig::Connect( CreateInterfaceFn factory ) { return BaseClass::Connect( factory ); }
void CGeneralConfig::Disconnect( ) { BaseClass::Disconnect( ); }

const char* CGeneralConfig::GetString( const char* key, const char* defVal )
{
	auto idx = m_configs.Find( key );
	if ( m_configs.IsValidIndex( idx ) ) {
		const Node_t& node = m_configs[ idx ];
		if ( node.type != Node_t::T_STRING ) Error( "CClinetConfig::GetFloat(%s) is not a string", key );
		return std::get< std::string >( node.data ).c_str( );
	}
	return nullptr;
}

int64 CGeneralConfig::GetInt( const char* key, int64 defVal )
{
	auto idx = m_configs.Find( key );
	if ( m_configs.IsValidIndex( idx ) ) {
		const Node_t& node = m_configs[ idx ];
		if ( node.type != Node_t::T_INT ) Error( "CClinetConfig::GetFloat(%s) is not a integer", key );
		return std::get< int64 >( node.data );
	}
	return 0;
}

float CGeneralConfig::GetFloat( const char* key, float defVal )
{
	auto idx = m_configs.Find( key );
	if ( m_configs.IsValidIndex( idx ) ) {
		const Node_t& node = m_configs[ idx ];
		if ( node.type != Node_t::T_FLOAT ) Error( "CClinetConfig::GetFloat(%s) is not a float", key );
		return std::get< float >( node.data );
	}
	return 0;
}

const char* CGeneralConfig::GetConfigName( ) { return "clinet"; }
const char* CGeneralConfig::GetConfgiVersion( ) { return "debug"; }
