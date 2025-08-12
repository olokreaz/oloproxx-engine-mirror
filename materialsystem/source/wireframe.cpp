//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
// $Header: $
// $NoKeywords: $
//===========================================================================//

#include "shaderlib/cshader.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef _WIN32
namespace Wireframe
{
	typedef CBaseShader CBaseClass;
	static const char  *s_HelpString = "";
	static const char  *s_Name	 = "Wireframe";
	static int	    s_nFlags	 = 0;
	class CShaderParam;
	static CUtlVector< CShaderParam * > s_ShaderParams;
	static CShaderParam		   *s_pShaderParamOverrides[ NUM_SHADER_MATERIAL_VARS ];
	class CShaderParam
	{
	public:
		CShaderParam( ShaderMaterialVars_t var, ShaderParamType_t type, const char *pDefaultParam, const char *pHelp, int nFlags )
		{
			m_Info.m_pName	       = "override";
			m_Info.m_Type	       = type;
			m_Info.m_pDefaultValue = pDefaultParam;
			m_Info.m_pHelp	       = pHelp;
			m_Info.m_nFlags	       = nFlags;
			do {
				if ( !( !s_pShaderParamOverrides[ var ] ) )
				{
					_SpewInfo( SPEW_ASSERT, "wireframe.cpp", 15 );
					SpewRetval_t retAssert = _SpewMessage( "%s", static_cast< const char * >( ( const tchar * )CDbgFmtMsg(
												     ( "Shader parameter override duplicately defined!" ) ) ) );
					CallAssertFailedNotifyFunc( "wireframe.cpp", 15,
								    ( const tchar * )CDbgFmtMsg( ( "Shader parameter override duplicately defined!" ) ) );
					( ( void )0 );
					if ( retAssert == SPEW_DEBUGGER )
					{
						if ( !ShouldUseNewAssertDialog( )
						     || DoNewAssertDialog(
								     "wireframe.cpp", 15,
								     ( const tchar * )CDbgFmtMsg( ( "Shader parameter override duplicately defined!" ) ) ) )
						{
							__debugbreak( );
						}
						if ( false )
							_ExitOnFatalAssert( "wireframe.cpp", 15 );
					}
				}
			}
			while ( 0 );
			s_pShaderParamOverrides[ var ] = this;
			m_Index			       = var;
		}
		CShaderParam( const char *pName, ShaderParamType_t type, const char *pDefaultParam, const char *pHelp, int nFlags )
		{
			m_Info.m_pName	       = pName;
			m_Info.m_Type	       = type;
			m_Info.m_pDefaultValue = pDefaultParam;
			m_Info.m_pHelp	       = pHelp;
			m_Info.m_nFlags	       = nFlags;
			m_Index		       = NUM_SHADER_MATERIAL_VARS + s_ShaderParams.Count( );
			s_ShaderParams.AddToTail( this );
		}
		operator int( ) { return m_Index; }
		const char	 *GetName( ) { return m_Info.m_pName; }
		ShaderParamType_t GetType( ) { return m_Info.m_Type; }
		const char	 *GetDefault( ) { return m_Info.m_pDefaultValue; }
		int		  GetFlags( ) const { return m_Info.m_nFlags; }
		const char	 *GetHelp( ) { return m_Info.m_pHelp; }

	private:
		ShaderParamInfo_t m_Info;
		int		  m_Index;
	};
	class CShader : public CBaseClass
	{
	public:
		virtual char const *GetFallbackShader( IMaterialVar **params ) const { return "Wireframe_DX6"; }
		char const	   *GetName( ) const { return s_Name; }
		int		    GetFlags( ) const { return s_nFlags; }
		int		    GetNumParams( ) const { return CBaseClass::GetNumParams( ) + s_ShaderParams.Count( ); }
		char const	   *GetParamName( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				return CBaseClass::GetParamName( param );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetName( );
		}
		char const *GetParamHelp( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				if ( !s_pShaderParamOverrides[ param ] )
					return CBaseClass::GetParamHelp( param );
				else
					return s_pShaderParamOverrides[ param ]->GetHelp( );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetHelp( );
		}
		ShaderParamType_t GetParamType( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				return CBaseClass::GetParamType( param );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetType( );
		}
		char const *GetParamDefault( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				if ( !s_pShaderParamOverrides[ param ] )
					return CBaseClass::GetParamDefault( param );
				else
					return s_pShaderParamOverrides[ param ]->GetDefault( );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetDefault( );
		}
		int GetParamFlags( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				if ( !s_pShaderParamOverrides[ param ] )
					return CBaseClass::GetParamFlags( param );
				else
					return s_pShaderParamOverrides[ param ]->GetFlags( );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetFlags( );
		}
		void OnInitShaderInstance( IMaterialVar **params, IShaderInit *pShaderInit, const char *pMaterialName ) {}
		void OnDrawElements( IMaterialVar		 **params,
				     IShaderShadow		  *pShaderShadow,
				     IShaderDynamicAPI		  *pShaderAPI,
				     VertexCompressionType_t	   vertexCompression,
				     CBasePerMaterialContextData **pContextDataPtr )
		{}
	};
	static CShader s_ShaderInstance;
}    // namespace Wireframe
namespace Wireframe_DX6
{
	typedef CBaseShader CBaseClass;
	static const char  *s_HelpString = "Help for Wireframe_DX6";
	static const char  *s_Name	 = "Wireframe_DX6";
	static int	    s_nFlags	 = 0;
	class CShaderParam;
	static CUtlVector< CShaderParam * > s_ShaderParams;
	static CShaderParam		   *s_pShaderParamOverrides[ NUM_SHADER_MATERIAL_VARS ];
	class CShaderParam
	{
	public:
		CShaderParam( ShaderMaterialVars_t var, ShaderParamType_t type, const char *pDefaultParam, const char *pHelp, int nFlags )
		{
			m_Info.m_pName	       = "override";
			m_Info.m_Type	       = type;
			m_Info.m_pDefaultValue = pDefaultParam;
			m_Info.m_pHelp	       = pHelp;
			m_Info.m_nFlags	       = nFlags;
			do {
				if ( !( !s_pShaderParamOverrides[ var ] ) )
				{
					_SpewInfo( SPEW_ASSERT, "wireframe.cpp", 17 );
					SpewRetval_t retAssert = _SpewMessage( "%s", static_cast< const char * >( ( const tchar * )CDbgFmtMsg(
												     ( "Shader parameter override duplicately defined!" ) ) ) );
					CallAssertFailedNotifyFunc( "wireframe.cpp", 17,
								    ( const tchar * )CDbgFmtMsg( ( "Shader parameter override duplicately defined!" ) ) );
					( ( void )0 );
					if ( retAssert == SPEW_DEBUGGER )
					{
						if ( !ShouldUseNewAssertDialog( )
						     || DoNewAssertDialog(
								     "wireframe.cpp", 17,
								     ( const tchar * )CDbgFmtMsg( ( "Shader parameter override duplicately defined!" ) ) ) )
						{
							__debugbreak( );
						}
						if ( false )
							_ExitOnFatalAssert( "wireframe.cpp", 17 );
					}
				}
			}
			while ( 0 );
			s_pShaderParamOverrides[ var ] = this;
			m_Index			       = var;
		}
		CShaderParam( const char *pName, ShaderParamType_t type, const char *pDefaultParam, const char *pHelp, int nFlags )
		{
			m_Info.m_pName	       = pName;
			m_Info.m_Type	       = type;
			m_Info.m_pDefaultValue = pDefaultParam;
			m_Info.m_pHelp	       = pHelp;
			m_Info.m_nFlags	       = nFlags;
			m_Index		       = NUM_SHADER_MATERIAL_VARS + s_ShaderParams.Count( );
			s_ShaderParams.AddToTail( this );
		}
		operator int( ) { return m_Index; }
		const char	 *GetName( ) { return m_Info.m_pName; }
		ShaderParamType_t GetType( ) { return m_Info.m_Type; }
		const char	 *GetDefault( ) { return m_Info.m_pDefaultValue; }
		int		  GetFlags( ) const { return m_Info.m_nFlags; }
		const char	 *GetHelp( ) { return m_Info.m_pHelp; }

	private:
		ShaderParamInfo_t m_Info;
		int		  m_Index;
	};

	static CShaderParam BASETEXTURE(
			( ShaderMaterialVars_t )::BASETEXTURE, SHADER_PARAM_TYPE_TEXTURE, "shadertest/basetexture", "unused", SHADER_PARAM_NOT_EDITABLE );
	static CShaderParam FRAME( ( ShaderMaterialVars_t )::FRAME, SHADER_PARAM_TYPE_INTEGER, "0", "unused", SHADER_PARAM_NOT_EDITABLE );
	static CShaderParam BASETEXTURETRANSFORM( ( ShaderMaterialVars_t )::BASETEXTURETRANSFORM,
						  SHADER_PARAM_TYPE_MATRIX,
						  "center .5 .5 scale 1 1 rotate 0 translate 0 0",
						  "unused",
						  SHADER_PARAM_NOT_EDITABLE );
	class CShader : public CBaseClass
	{
	public:
		virtual void OnInitShaderParams( IMaterialVar **params, const char *pMaterialName )
		{
			CShader_SetFlags( params, MATERIAL_VAR_NO_DEBUG_OVERRIDE );
			CShader_SetFlags( params, MATERIAL_VAR_NOFOG );
		}

		char const *GetName( ) const { return s_Name; }
		int	    GetFlags( ) const { return s_nFlags; }
		int	    GetNumParams( ) const { return CBaseClass::GetNumParams( ) + s_ShaderParams.Count( ); }
		char const *GetParamName( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				return CBaseClass::GetParamName( param );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetName( );
		}
		char const *GetParamHelp( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				if ( !s_pShaderParamOverrides[ param ] )
					return CBaseClass::GetParamHelp( param );
				else
					return s_pShaderParamOverrides[ param ]->GetHelp( );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetHelp( );
		}
		ShaderParamType_t GetParamType( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				return CBaseClass::GetParamType( param );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetType( );
		}
		char const *GetParamDefault( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				if ( !s_pShaderParamOverrides[ param ] )
					return CBaseClass::GetParamDefault( param );
				else
					return s_pShaderParamOverrides[ param ]->GetDefault( );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetDefault( );
		}
		int GetParamFlags( int param ) const
		{
			int nBaseClassParamCount = CBaseClass::GetNumParams( );
			if ( param < nBaseClassParamCount )
				if ( !s_pShaderParamOverrides[ param ] )
					return CBaseClass::GetParamFlags( param );
				else
					return s_pShaderParamOverrides[ param ]->GetFlags( );
			else
				return s_ShaderParams[ param - nBaseClassParamCount ]->GetFlags( );
		}
		void OnInitShaderInstance( IMaterialVar **params, IShaderInit *pShaderInit, const char *pMaterialName ) {}

		void OnDrawElements( IMaterialVar		 **params,
				     IShaderShadow		  *pShaderShadow,
				     IShaderDynamicAPI		  *pShaderAPI,
				     VertexCompressionType_t	   vertexCompression,
				     CBasePerMaterialContextData **pContextDataPtr )
		{
			if ( pShaderShadow )
			{
				pShaderShadow->PolyMode( SHADER_POLYMODEFACE_FRONT_AND_BACK, SHADER_POLYMODE_LINE );

				SetModulationShadowState( );
				SetDefaultBlendingShadowState( );

				int flags = SHADER_DRAW_POSITION;
				if ( IS_FLAG_SET( MATERIAL_VAR_VERTEXCOLOR ) || IS_FLAG_SET( MATERIAL_VAR_VERTEXALPHA ) )
					flags |= SHADER_DRAW_COLOR;
				pShaderShadow->DrawFlags( flags );
			}
			if ( pShaderAPI )
				SetModulationDynamicState( );
			Draw( );
		}
	};
	static CShader s_ShaderInstance;
}    // namespace Wireframe_DX6
#endif
