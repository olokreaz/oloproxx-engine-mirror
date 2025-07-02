#include "imaterialsystem.h"

#include "tier2/tier2.h"

#include "vulkansystem/IRenderBackend.h"
#include <stdexcept>

// memdbgon must be the last include file in a .cpp file!!!
#include "memdbgon.h"

class CMaterialSystem : public CTier2AppSystem< IMaterialSystem >
{
	typedef CTier2AppSystem< IMaterialSystem > BaseClass;

public:
	void*		QueryInterface( const char* pInterfaceName ) override;
	bool		Connect( CreateInterfaceFn factory ) override;
	InitReturnVal_t Init( ) override;
	void		Shutdown( ) override;
	void		Disconnect( ) override;

public:
	CMaterialSystem( ) {}
	~CMaterialSystem( ) {}
	CreateInterfaceFn Init( const char* pShaderAPIDLL, IMaterialProxyFactory* pMaterialProxyFactory, CreateInterfaceFn fileSystemFactory, CreateInterfaceFn cvarFactory ) override;
	void SetShaderAPI( const char* pShaderAPIDLL ) override;
	void SetAdapter( int nAdapter, int nFlags ) override;
	void ModInit( ) override;
	void ModShutdown( ) override;
	void SetThreadMode( MaterialThreadMode_t mode, int nServiceThread ) override;
	MaterialThreadMode_t GetThreadMode( ) override;
	bool IsRenderThreadSafe( ) override;
	void ExecuteQueued( ) override;
	IMaterialSystemHardwareConfig* GetHardwareConfig( const char* pVersion, int* returnCode ) override;
	bool UpdateConfig( bool bForceUpdate ) override;
	bool OverrideConfig( const MaterialSystem_Config_t& config, bool bForceUpdate ) override;
	const MaterialSystem_Config_t& GetCurrentConfigForVideoCard( ) const override;
	bool GetRecommendedConfigurationInfo( int nDXLevel, KeyValues* pKeyValues ) override;
	int GetDisplayAdapterCount( ) const override;
	int GetCurrentAdapter( ) const override;
	void GetDisplayAdapterInfo( int adapter, MaterialAdapterInfo_t& info ) const override;
	int GetModeCount( int adapter ) const override;
	void GetModeInfo( int adapter, int mode, MaterialVideoMode_t& info ) const override;
	void AddModeChangeCallBack( ModeChangeCallbackFunc_t func ) override;
	void GetDisplayMode( MaterialVideoMode_t& mode ) const override;
	bool SetMode( void* hwnd, const MaterialSystem_Config_t& config ) override;
	bool SupportsMSAAMode( int nMSAAMode ) override;
	const MaterialSystemHardwareIdentifier_t& GetVideoCardIdentifier( ) const override;
	void SpewDriverInfo( ) const override;
	void GetDXLevelDefaults( uint& max_dxlevel, uint& recommended_dxlevel ) override;
	void GetBackBufferDimensions( int& width, int& height ) const override;
	ImageFormat GetBackBufferFormat( ) const override;
	bool SupportsHDRMode( HDRType_t nHDRModede ) override;
	bool AddView( void* hwnd ) override;
	void RemoveView( void* hwnd ) override;
	void SetView( void* hwnd ) override;
	void BeginFrame( float frameTime ) override;
	void EndFrame( ) override;
	void Flush( bool flushHardware ) override;
	void SwapBuffers( ) override;
	void EvictManagedResources( ) override;
	void ReleaseResources( ) override;
	void ReacquireResources( ) override;
	void AddReleaseFunc( MaterialBufferReleaseFunc_t func ) override;
	void RemoveReleaseFunc( MaterialBufferReleaseFunc_t func ) override;
	void AddRestoreFunc( MaterialBufferRestoreFunc_t func ) override;
	void RemoveRestoreFunc( MaterialBufferRestoreFunc_t func ) override;
	void ResetTempHWMemory( bool bExitingLevel ) override;
	void HandleDeviceLost( ) override;
	int ShaderCount( ) const override;
	int GetShaders( int nFirstShader, int nMaxCount, IShader** ppShaderList ) const override;
	int ShaderFlagCount( ) const override;
	const char* ShaderFlagName( int nIndex ) const override;
	void GetShaderFallback( const char* pShaderName, char* pFallbackShader, int nFallbackLength ) override;
	IMaterialProxyFactory* GetMaterialProxyFactory( ) override;
	void SetMaterialProxyFactory( IMaterialProxyFactory* pFactory ) override;
	void EnableEditorMaterials( ) override;
	void SetInStubMode( bool bInStubMode ) override;
	void DebugPrintUsedMaterials( const char* pSearchSubString, bool bVerbose ) override;
	void DebugPrintUsedTextures( ) override;
	void ToggleSuppressMaterial( const char* pMaterialName ) override;
	void ToggleDebugMaterial( const char* pMaterialName ) override;
	bool UsingFastClipping( ) override;
	int StencilBufferBits( ) override;
	void SuspendTextureStreaming( ) override;
	void ResumeTextureStreaming( ) override;
	void UncacheAllMaterials( ) override;
	void UncacheUnusedMaterials( bool bRecomputeStateSnapshots ) override;
	void CacheUsedMaterials( ) override;
	void ReloadTextures( ) override;
	void ReloadMaterials( const char* pSubString ) override;
	IMaterial* CreateMaterial( const char* pMaterialName, KeyValues* pVMTKeyValues ) override;
	IMaterial* FindMaterial( const char* pMaterialName, const char* pTextureGroupName, bool complain, const char* pComplainPrefix ) override;
	bool IsMaterialLoaded( const char* pMaterialName ) override;
	MaterialHandle_t FirstMaterial( ) const override;
	MaterialHandle_t NextMaterial( MaterialHandle_t h ) const override;
	MaterialHandle_t InvalidMaterial( ) const override;
	IMaterial* GetMaterial( MaterialHandle_t h ) const override;
	int GetNumMaterials( ) const override;
	void SetAsyncTextureLoadCache( void* hFileCache ) override;
	ITexture* FindTexture( const char* pTextureName, const char* pTextureGroupName, bool complain, int nAdditionalCreationFlags ) override;
	bool IsTextureLoaded( const char* pTextureName ) const override;
	ITexture* CreateProceduralTexture( const char* pTextureName, const char* pTextureGroupName, int w, int h, ImageFormat fmt, int nFlags ) override;
	void BeginRenderTargetAllocation( ) override;
	void EndRenderTargetAllocation( ) override;
	ITexture* CreateRenderTargetTexture( int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth ) override;

	ITexture* CreateNamedRenderTargetTextureEx( const char* pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth, unsigned textureFlags, unsigned renderTargetFlags ) override;
	ITexture* CreateNamedRenderTargetTexture( const char* pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth, bool bClampTexCoords, bool bAutoMipMap ) override;
	ITexture* CreateNamedRenderTargetTextureEx2( const char* pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth, unsigned textureFlags, unsigned renderTargetFlags ) override;
	void BeginLightmapAllocation( ) override;
	void EndLightmapAllocation( ) override;
	int AllocateLightmap( int width, int height, int offsetIntoLightmapPage[ 2 ], IMaterial* pMaterial ) override;
	int AllocateWhiteLightmap( IMaterial* pMaterial ) override;
	void UpdateLightmap( int lightmapPageID, int lightmapSize[ 2 ], int offsetIntoLightmapPage[ 2 ], float* pFloatImage, float* pFloatImageBump1, float* pFloatImageBump2, float* pFloatImageBump3 ) override;
	int GetNumSortIDs( ) override;
	void GetSortInfo( MaterialSystem_SortInfo_t* sortInfoArray ) override;
	void GetLightmapPageSize( int lightmap, int* width, int* height ) const override;
	void ResetMaterialLightmapPageInfo( ) override;
	void ClearBuffers( bool bClearColor, bool bClearDepth, bool bClearStencil ) override;
	IMatRenderContext* GetRenderContext( ) override;
	bool SupportsShadowDepthTextures( ) override;
	void BeginUpdateLightmaps( ) override;
	void EndUpdateLightmaps( ) override;
	MaterialLock_t Lock( ) override;
	void Unlock( MaterialLock_t ) override;
	ImageFormat GetShadowDepthTextureFormat( ) override;
	bool SupportsFetch4( ) override;
	IMatRenderContext* CreateRenderContext( MaterialContextType_t type ) override;
	IMatRenderContext* SetRenderContext( IMatRenderContext* ) override;
	bool SupportsCSAAMode( int nNumSamples, int nQualityLevel ) override;
	void RemoveModeChangeCallBack( ModeChangeCallbackFunc_t func ) override;
	IMaterial* FindProceduralMaterial( const char* pMaterialName, const char* pTextureGroupName, KeyValues* pVMTKeyValues ) override;
	ImageFormat GetNullTextureFormat( ) override;
	void AddTextureAlias( const char* pAlias, const char* pRealName ) override;
	void RemoveTextureAlias( const char* pAlias ) override;
	int AllocateDynamicLightmap( int lightmapSize[ 2 ], int* pOutOffsetIntoPage, int frameID ) override;
	void SetExcludedTextures( const char* pScriptName ) override;
	void UpdateExcludedTextures( ) override;
	bool IsInFrame( ) const override;
	void CompactMemory( ) override;
	void ReloadFilesInList( IFileList* pFilesToReload ) override;
	bool AllowThreading( bool bAllow, int nServiceThread ) override;
	IMaterial* FindMaterialEx( const char* pMaterialName, const char* pTextureGroupName, int nContext, bool complain, const char* pComplainPrefix ) override;
	void SetRenderTargetFrameBufferSizeOverrides( int nWidth, int nHeight ) override;
	void GetRenderTargetFrameBufferDimensions( int& nWidth, int& nHeight ) override;
	char* GetDisplayDeviceName( ) const override;
	ITexture* CreateTextureFromBits( int w, int h, int mips, ImageFormat fmt, int srcBufferSize, byte* srcBits ) override;
	void OverrideRenderTargetAllocation( bool rtAlloc ) override;
	ITextureCompositor* NewTextureCompositor( int w, int h, const char* pCompositeName, int nTeamNum, uint64 randomSeed, KeyValues* stageDesc, uint32 texCompositeCreateFlags ) override;
	void AsyncFindTexture( const char* pFilename, const char* pTextureGroupName, IAsyncTextureOperationReceiver* pRecipient, void* pExtraArgs, bool bComplain, int nAdditionalCreationFlags ) override;
	ITexture* CreateNamedTextureFromBitsEx( const char* pName, const char* pTextureGroupName, int w, int h, int mips, ImageFormat fmt, int srcBufferSize, byte* srcBits, int nFlags ) override;
	bool AddTextureCompositorTemplate( const char* pName, KeyValues* pTmplDesc, int nTexCompositeTemplateFlags ) override;
	bool VerifyTextureCompositorTemplates( ) override;

private:
	char *m_pShaderDLL;
	CSysModule *m_ShaderHInst; // Used to dynamically load the shader DLL
	CreateInterfaceFn m_ShaderAPIFactory;

private:
	IRenderBackend* m_pVulkanSystem;
};

static CMaterialSystem g_MaterialSystem;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CMaterialSystem, IMaterialSystem, MATERIAL_SYSTEM_INTERFACE_VERSION, g_MaterialSystem );

void* CMaterialSystem::QueryInterface( const char* pInterfaceName )
{
	if ( Q_strcmp( pInterfaceName, MATERIAL_SYSTEM_INTERFACE_VERSION ) == 0 )
		return this;
	return nullptr;
}

bool CMaterialSystem::Connect( CreateInterfaceFn factory )
{

	auto retVal = BaseClass::Connect( factory );
	if ( !retVal )
		return retVal;

	if ( !m_pVulkanSystem )
		m_pVulkanSystem = ( IRenderBackend* )factory( VULKAN_SYSTEM_INTERFACE_VERSION, NULL );

	return true;
}

InitReturnVal_t CMaterialSystem::Init( )
{

	auto retVal = BaseClass::Init( );
	if ( retVal != INIT_OK )
		return retVal;

	//

	//

	return INIT_OK;
}
void CMaterialSystem::Shutdown( ) { BaseClass::Shutdown( ); }
void CMaterialSystem::Disconnect( ) { BaseClass::Disconnect( ); }

//-----------------------------------------------------------------------------
// For backwards compatability
//-----------------------------------------------------------------------------
static CreateInterfaceFn s_TempCVarFactory;
static CreateInterfaceFn s_TempFileSystemFactory;

void *TempCreateInterface(const char *pName, int *pReturnCode) {
	void *pRetVal = NULL;

	if (s_TempCVarFactory) {
		pRetVal = s_TempCVarFactory(pName, pReturnCode);
		if (pRetVal)
			return pRetVal;
	}

	pRetVal = s_TempFileSystemFactory(pName, pReturnCode);
	if (pRetVal)
		return pRetVal;

	return NULL;
}


CreateInterfaceFn CMaterialSystem::Init(char const *pShaderAPIDLL,
                                        IMaterialProxyFactory *pMaterialProxyFactory,
                                        CreateInterfaceFn fileSystemFactory,
                                        CreateInterfaceFn cvarFactory) {
  SetShaderAPI(pShaderAPIDLL);

  s_TempCVarFactory = cvarFactory;
  s_TempFileSystemFactory = fileSystemFactory;
  if (!Connect(TempCreateInterface))
    return 0;

  if (Init() != INIT_OK)
    return NULL;

  // save the proxy factory
  // m_pMaterialProxyFactory = pMaterialProxyFactory;

  return m_ShaderAPIFactory;
}

void CMaterialSystem::SetShaderAPI(char const *pShaderAPIDLL) {
	if (m_ShaderAPIFactory) {
		Error("Cannot set the shader API twice!\n");
	}

	if (!pShaderAPIDLL) {
		pShaderAPIDLL = "shaderapidx9";
	}

	// m_pShaderDLL is needed to spew driver info
	Assert(pShaderAPIDLL);
	int len = Q_strlen(pShaderAPIDLL) + 1;
	m_pShaderDLL = new char[len];
	memcpy(m_pShaderDLL, pShaderAPIDLL, len);

	m_ShaderAPIFactory; // = CreateShaderAPI(pShaderAPIDLL);
	if (!m_ShaderAPIFactory) {
		// DestroyShaderAPI();
	}
}

void			       CMaterialSystem::SetAdapter( int nAdapter, int nFlags ) { throw std::logic_error( "Not implemented" ); }
void			       CMaterialSystem::ModInit( ) {}
void			       CMaterialSystem::ModShutdown( ) {}
void			       CMaterialSystem::SetThreadMode( MaterialThreadMode_t mode, int nServiceThread ) { throw std::logic_error( "Not implemented" ); }
MaterialThreadMode_t	       CMaterialSystem::GetThreadMode( ) { throw std::logic_error( "Not implemented" ); }
bool			       CMaterialSystem::IsRenderThreadSafe( ) { throw std::logic_error( "Not implemented" ); }
void			       CMaterialSystem::ExecuteQueued( ) { throw std::logic_error( "Not implemented" ); }
IMaterialSystemHardwareConfig* CMaterialSystem::GetHardwareConfig( const char* pVersion, int* returnCode ) { throw std::logic_error( "Not implemented" ); }
bool			       CMaterialSystem::UpdateConfig( bool bForceUpdate ) { throw std::logic_error( "Not implemented" ); }
bool			       CMaterialSystem::OverrideConfig( const MaterialSystem_Config_t& config, bool bForceUpdate ) { throw std::logic_error( "Not implemented" ); }
const MaterialSystem_Config_t& CMaterialSystem::GetCurrentConfigForVideoCard( ) const { throw std::logic_error( "Not implemented" ); }
bool			       CMaterialSystem::GetRecommendedConfigurationInfo( int nDXLevel, KeyValues* pKeyValues ) { throw std::logic_error( "Not implemented" ); }
int			       CMaterialSystem::GetDisplayAdapterCount( ) const { return m_pVulkanSystem->GetAdapterCount( ); }

int CMaterialSystem::GetCurrentAdapter( ) const { return m_pVulkanSystem->GetCurrentAdapter( ); }

void					  CMaterialSystem::GetDisplayAdapterInfo( int adapter, MaterialAdapterInfo_t& info ) const { throw std::logic_error( "Not implemented" ); }
int					  CMaterialSystem::GetModeCount( int adapter ) const { m_pVulkanSystem->GetModeCount( adapter ); }
void					  CMaterialSystem::GetModeInfo( int adapter, int mode, MaterialVideoMode_t& info ) const { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::AddModeChangeCallBack( ModeChangeCallbackFunc_t func ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::GetDisplayMode( MaterialVideoMode_t& mode ) const { throw std::logic_error( "Not implemented" ); }
bool					  CMaterialSystem::SetMode( void* hwnd, const MaterialSystem_Config_t& config ) { throw std::logic_error( "Not implemented" ); }
bool					  CMaterialSystem::SupportsMSAAMode( int nMSAAMode ) { throw std::logic_error( "Not implemented" ); }
const MaterialSystemHardwareIdentifier_t& CMaterialSystem::GetVideoCardIdentifier( ) const { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::SpewDriverInfo( ) const { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::GetDXLevelDefaults( uint& max_dxlevel, uint& recommended_dxlevel ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::GetBackBufferDimensions( int& width, int& height ) const { throw std::logic_error( "Not implemented" ); }
ImageFormat				  CMaterialSystem::GetBackBufferFormat( ) const { throw std::logic_error( "Not implemented" ); }
bool					  CMaterialSystem::SupportsHDRMode( HDRType_t nHDRModede ) { throw std::logic_error( "Not implemented" ); }
bool					  CMaterialSystem::AddView( void* hwnd ) { return false; }
void					  CMaterialSystem::RemoveView( void* hwnd ) {}
void					  CMaterialSystem::SetView( void* hwnd ) {}
void					  CMaterialSystem::BeginFrame( float frameTime ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::EndFrame( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::Flush( bool flushHardware ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::SwapBuffers( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::EvictManagedResources( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::ReleaseResources( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::ReacquireResources( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::AddReleaseFunc( MaterialBufferReleaseFunc_t func ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::RemoveReleaseFunc( MaterialBufferReleaseFunc_t func ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::AddRestoreFunc( MaterialBufferRestoreFunc_t func ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::RemoveRestoreFunc( MaterialBufferRestoreFunc_t func ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::ResetTempHWMemory( bool bExitingLevel ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::HandleDeviceLost( ) { throw std::logic_error( "Not implemented" ); }
int					  CMaterialSystem::ShaderCount( ) const { throw std::logic_error( "Not implemented" ); }
int					  CMaterialSystem::GetShaders( int nFirstShader, int nMaxCount, IShader** ppShaderList ) const { throw std::logic_error( "Not implemented" ); }
int					  CMaterialSystem::ShaderFlagCount( ) const { throw std::logic_error( "Not implemented" ); }
const char*				  CMaterialSystem::ShaderFlagName( int nIndex ) const { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::GetShaderFallback( const char* pShaderName, char* pFallbackShader, int nFallbackLength ) { throw std::logic_error( "Not implemented" ); }
IMaterialProxyFactory*			  CMaterialSystem::GetMaterialProxyFactory( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::SetMaterialProxyFactory( IMaterialProxyFactory* pFactory ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::EnableEditorMaterials( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::SetInStubMode( bool bInStubMode ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::DebugPrintUsedMaterials( const char* pSearchSubString, bool bVerbose ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::DebugPrintUsedTextures( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::ToggleSuppressMaterial( const char* pMaterialName ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::ToggleDebugMaterial( const char* pMaterialName ) { throw std::logic_error( "Not implemented" ); }
bool					  CMaterialSystem::UsingFastClipping( ) { throw std::logic_error( "Not implemented" ); }
int					  CMaterialSystem::StencilBufferBits( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::SuspendTextureStreaming( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::ResumeTextureStreaming( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::UncacheAllMaterials( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::UncacheUnusedMaterials( bool bRecomputeStateSnapshots ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::CacheUsedMaterials( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::ReloadTextures( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::ReloadMaterials( const char* pSubString ) { throw std::logic_error( "Not implemented" ); }
IMaterial*				  CMaterialSystem::CreateMaterial( const char* pMaterialName, KeyValues* pVMTKeyValues ) { throw std::logic_error( "Not implemented" ); }
IMaterial*				  CMaterialSystem::FindMaterial( const char* pMaterialName, const char* pTextureGroupName, bool complain, const char* pComplainPrefix ) { throw std::logic_error( "Not implemented" ); }
bool					  CMaterialSystem::IsMaterialLoaded( const char* pMaterialName ) { throw std::logic_error( "Not implemented" ); }
MaterialHandle_t			  CMaterialSystem::FirstMaterial( ) const { throw std::logic_error( "Not implemented" ); }
MaterialHandle_t			  CMaterialSystem::NextMaterial( MaterialHandle_t h ) const { throw std::logic_error( "Not implemented" ); }
MaterialHandle_t			  CMaterialSystem::InvalidMaterial( ) const { throw std::logic_error( "Not implemented" ); }
IMaterial*				  CMaterialSystem::GetMaterial( MaterialHandle_t h ) const { throw std::logic_error( "Not implemented" ); }
int					  CMaterialSystem::GetNumMaterials( ) const { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::SetAsyncTextureLoadCache( void* hFileCache ) { throw std::logic_error( "Not implemented" ); }
ITexture*				  CMaterialSystem::FindTexture( const char* pTextureName, const char* pTextureGroupName, bool complain, int nAdditionalCreationFlags ) { throw std::logic_error( "Not implemented" ); }
bool					  CMaterialSystem::IsTextureLoaded( const char* pTextureName ) const { throw std::logic_error( "Not implemented" ); }
ITexture*				  CMaterialSystem::CreateProceduralTexture( const char* pTextureName, const char* pTextureGroupName, int w, int h, ImageFormat fmt, int nFlags ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::BeginRenderTargetAllocation( ) { throw std::logic_error( "Not implemented" ); }
void					  CMaterialSystem::EndRenderTargetAllocation( ) { throw std::logic_error( "Not implemented" ); }
ITexture*				  CMaterialSystem::CreateRenderTargetTexture( int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth ) { throw std::logic_error( "Not implemented" ); }
ITexture* CMaterialSystem::CreateNamedRenderTargetTextureEx( const char* pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth, unsigned textureFlags, unsigned renderTargetFlags )
{
	throw std::logic_error( "Not implemented" );
}
ITexture* CMaterialSystem::CreateNamedRenderTargetTexture( const char* pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth, bool bClampTexCoords, bool bAutoMipMap )
{
	throw std::logic_error( "Not implemented" );
}
ITexture* CMaterialSystem::CreateNamedRenderTargetTextureEx2( const char* pRTName, int w, int h, RenderTargetSizeMode_t sizeMode, ImageFormat format, MaterialRenderTargetDepth_t depth, unsigned textureFlags, unsigned renderTargetFlags )
{
	throw std::logic_error( "Not implemented" );
}
void CMaterialSystem::BeginLightmapAllocation( ) { throw std::logic_error( "Not implemented" ); }
void CMaterialSystem::EndLightmapAllocation( ) { throw std::logic_error( "Not implemented" ); }
int  CMaterialSystem::AllocateLightmap( int width, int height, int offsetIntoLightmapPage[ 2 ], IMaterial* pMaterial ) { throw std::logic_error( "Not implemented" ); }
int  CMaterialSystem::AllocateWhiteLightmap( IMaterial* pMaterial ) { throw std::logic_error( "Not implemented" ); }
void CMaterialSystem::UpdateLightmap( int lightmapPageID, int lightmapSize[ 2 ], int offsetIntoLightmapPage[ 2 ], float* pFloatImage, float* pFloatImageBump1, float* pFloatImageBump2, float* pFloatImageBump3 )
{
	throw std::logic_error( "Not implemented" );
}
int		   CMaterialSystem::GetNumSortIDs( ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::GetSortInfo( MaterialSystem_SortInfo_t* sortInfoArray ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::GetLightmapPageSize( int lightmap, int* width, int* height ) const { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::ResetMaterialLightmapPageInfo( ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::ClearBuffers( bool bClearColor, bool bClearDepth, bool bClearStencil ) { throw std::logic_error( "Not implemented" ); }
IMatRenderContext* CMaterialSystem::GetRenderContext( ) { throw std::logic_error( "Not implemented" ); }
bool		   CMaterialSystem::SupportsShadowDepthTextures( ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::BeginUpdateLightmaps( ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::EndUpdateLightmaps( ) { throw std::logic_error( "Not implemented" ); }
MaterialLock_t	   CMaterialSystem::Lock( ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::Unlock( MaterialLock_t ) { throw std::logic_error( "Not implemented" ); }
ImageFormat	   CMaterialSystem::GetShadowDepthTextureFormat( ) { throw std::logic_error( "Not implemented" ); }
bool		   CMaterialSystem::SupportsFetch4( ) { throw std::logic_error( "Not implemented" ); }
IMatRenderContext* CMaterialSystem::CreateRenderContext( MaterialContextType_t type ) { throw std::logic_error( "Not implemented" ); }
IMatRenderContext* CMaterialSystem::SetRenderContext( IMatRenderContext* ) { throw std::logic_error( "Not implemented" ); }
bool		   CMaterialSystem::SupportsCSAAMode( int nNumSamples, int nQualityLevel ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::RemoveModeChangeCallBack( ModeChangeCallbackFunc_t func ) {}
IMaterial*	   CMaterialSystem::FindProceduralMaterial( const char* pMaterialName, const char* pTextureGroupName, KeyValues* pVMTKeyValues ) { throw std::logic_error( "Not implemented" ); }
ImageFormat	   CMaterialSystem::GetNullTextureFormat( ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::AddTextureAlias( const char* pAlias, const char* pRealName ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::RemoveTextureAlias( const char* pAlias ) { throw std::logic_error( "Not implemented" ); }
int		   CMaterialSystem::AllocateDynamicLightmap( int lightmapSize[ 2 ], int* pOutOffsetIntoPage, int frameID ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::SetExcludedTextures( const char* pScriptName ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::UpdateExcludedTextures( ) { throw std::logic_error( "Not implemented" ); }
bool		   CMaterialSystem::IsInFrame( ) const { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::CompactMemory( ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::ReloadFilesInList( IFileList* pFilesToReload ) { throw std::logic_error( "Not implemented" ); }
bool		   CMaterialSystem::AllowThreading( bool bAllow, int nServiceThread ) { throw std::logic_error( "Not implemented" ); }
IMaterial*	   CMaterialSystem::FindMaterialEx( const char* pMaterialName, const char* pTextureGroupName, int nContext, bool complain, const char* pComplainPrefix ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::SetRenderTargetFrameBufferSizeOverrides( int nWidth, int nHeight ) { throw std::logic_error( "Not implemented" ); }
void		   CMaterialSystem::GetRenderTargetFrameBufferDimensions( int& nWidth, int& nHeight ) { throw std::logic_error( "Not implemented" ); }
char*		   CMaterialSystem::GetDisplayDeviceName( ) const {}

ITexture*	    CMaterialSystem::CreateTextureFromBits( int w, int h, int mips, ImageFormat fmt, int srcBufferSize, byte* srcBits ) { throw std::logic_error( "Not implemented" ); }
void		    CMaterialSystem::OverrideRenderTargetAllocation( bool rtAlloc ) { throw std::logic_error( "Not implemented" ); }
ITextureCompositor* CMaterialSystem::NewTextureCompositor( int w, int h, const char* pCompositeName, int nTeamNum, uint64 randomSeed, KeyValues* stageDesc, uint32 texCompositeCreateFlags ) { throw std::logic_error( "Not implemented" ); }
void		    CMaterialSystem::AsyncFindTexture( const char* pFilename, const char* pTextureGroupName, IAsyncTextureOperationReceiver* pRecipient, void* pExtraArgs, bool bComplain, int nAdditionalCreationFlags )
{
	throw std::logic_error( "Not implemented" );
}
ITexture* CMaterialSystem::CreateNamedTextureFromBitsEx( const char* pName, const char* pTextureGroupName, int w, int h, int mips, ImageFormat fmt, int srcBufferSize, byte* srcBits, int nFlags ) { throw std::logic_error( "Not implemented" ); }
bool	  CMaterialSystem::AddTextureCompositorTemplate( const char* pName, KeyValues* pTmplDesc, int nTexCompositeTemplateFlags ) { throw std::logic_error( "Not implemented" ); }
bool	  CMaterialSystem::VerifyTextureCompositorTemplates( ) { throw std::logic_error( "Not implemented" ); }
