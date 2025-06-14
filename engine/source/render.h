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
// Created by olokr on 15.03.2025.
//

#pragma once

#include <tier0/platform.h>

#include <appframework/IAppSystem.h>

#include <tier1/interface.h>

#include <mathlib/vector.h>
#include <mathlib/vmatrix.h>

#define CLIENTRENDER_INTERFACE_VERSION "ClientRender"

abstract_class IRender
{
public:
	virtual void PreInit( CreateInterfaceFn pfnConfigFactory ) = 0;
	virtual void PostInit( )				   = 0;

	virtual void FrameBegin( void ) = 0;
	virtual void FrameEnd( void )	= 0;

	virtual void ViewSetupVis( bool novis, int numorigins, const Vector origin[] ) = 0;

	// virtual void	ViewDrawFade( byte *color, IMaterial* pFadeMaterial ) = 0;

	virtual void DrawSceneBegin( void ) = 0;
	virtual void DrawSceneEnd( void )   = 0;

	//	virtual IWorldRenderList * CreateWorldList() = 0;
	//	virtual void	BuildWorldLists( IWorldRenderList *pList, WorldListInfo_t* pInfo, int iForceViewLeaf, const VisOverrideData_t* pVisData, bool bShadowDepth, float *pReflectionWaterHeight ) = 0;
	//	virtual void	DrawWorldLists( IWorldRenderList *pList, unsigned long flags, float waterZAdjust ) = 0;

	// UNDONE: these are temporary functions that will end up on the other
	// side of this interface
	// accessors
	//	virtual const Vector& UnreflectedViewOrigin() = 0;
	virtual const Vector& ViewOrigin( void ) = 0;
	virtual const QAngle& ViewAngles( void ) = 0;
	//	virtual CViewSetup const &ViewGetCurrent( void ) = 0;
	virtual const VMatrix& ViewMatrix( void )	   = 0;
	virtual const VMatrix& WorldToScreenMatrix( void ) = 0;
	virtual float	       GetFramerate( void )	   = 0;
	virtual float	       GetZNear( void )		   = 0;
	virtual float	       GetZFar( void )		   = 0;

	// Query current fov and view model fov
	virtual float GetFov( void )	      = 0;
	virtual float GetFovY( void )	      = 0;
	virtual float GetFovViewmodel( void ) = 0;

	// Compute the clip-space coordinates of a point in 3D
	// Clip-space is normalized screen coordinates (-1 to 1 in x and y)
	// Returns true if the point is behind the camera
	virtual bool ClipTransformWithProjection( const VMatrix& worldToScreen, const Vector& point, Vector* pClip ) = 0;
	// Same, using the current engine's matrices.
	virtual bool ClipTransform( Vector const& point, Vector* pClip ) = 0;

	// Compute the screen-space coordinates of a point in 3D
	// This returns actual pixels
	// Returns true if the point is behind the camera
	virtual bool ScreenTransform( Vector const& point, Vector* pScreen ) = 0;

	// virtual void Push3DView( const CViewSetup &view, int nFlags, ITexture* pRenderTarget, Frustum frustumPlanes ) = 0;
	// virtual void Push3DView( const CViewSetup &view, int nFlags, ITexture* pRenderTarget, Frustum frustumPlanes, ITexture* pDepthTexture ) = 0;
	// virtual void Push2DView( const CViewSetup &view, int nFlags, ITexture* pRenderTarget, Frustum frustumPlanes ) = 0;
	// virtual void PopView( Frustum frustumPlanes ) = 0;
	virtual void SetMainView( const Vector& vecOrigin, const QAngle& angles )				    = 0;
	virtual void ViewSetupVisEx( bool novis, int numorigins, const Vector origin[], unsigned int& returnFlags ) = 0;
	//	virtual void OverrideViewFrustum( Frustum custom ) = 0;
	//	virtual void UpdateBrushModelLightmap( model_t *model, IClientRenderable *Renderable ) = 0;
	virtual void BeginUpdateLightmaps( void )   = 0;
	virtual void EndUpdateLightmaps( void )	    = 0;
	virtual bool InLightmapUpdate( void ) const = 0;
};

extern IRender* g_EngineRenderer;
