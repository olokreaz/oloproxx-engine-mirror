//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//

// main precompiled header for client files

#include "basetypes.h"
#include "mathlib/mathlib.h"
#include "platform.h"
#include "tier0/icommandline.h"
#include "tier0/vprof.h"
#include "tier1/convar.h"
#include "tier1/fmtstr.h"
#include "tier1/tier1.h"
#include "tier1/utlbuffer.h"
#include "event_system.h"

// struct SoundInfo_t
// {
// 	char	   *m_pSoundName;
// 	char	   *m_pSoundFile;
// 	const char *m_pSourceFile;
// };

// class CEventInfo
// {
// public:
// 	enum
// 	{
// 		EVENT_INDEX_BITS    = 8,
// 		EVENT_DATA_LEN_BITS = 11,
// 		MAX_EVENT_DATA	    = 192,    // ( 1<<8 bits == 256, but only using 192 below )
// 	};
//
// 	inline CEventInfo( )
// 	{
// 		classID	   = 0;
// 		fire_delay = 0.0f;
// 		bits	   = 0;
// 		flags	   = 0;
// 		// pSendTable   = NULL;
// 		// pClientClass = NULL;
// 		pData = NULL;
// 	}
//
// 	~CEventInfo( )
// 	{
// 		if ( pData ) delete[] pData;
// 	}
//
// 	CEventInfo( const CEventInfo &src ) : classID{ 0 }, fire_delay{ 0 }, bits{ 0 }, pData{ nullptr }, flags{ 0 } {}
//
// 	// 0 implies not in use
// 	short classID;
//
// 	// If non-zero, the delay time when the event should be fired ( fixed up on the client )
// 	float fire_delay;
//
// 	// send table pointer or NULL if send as full update
//
// 	// Length of data bits
// 	int bits;
// 	// Raw event data
// 	byte *pData;
// 	// CLIENT ONLY Reliable or not, etc.
// 	int flags;
//
// 	// clients that see that event
// };

#include "tier1/utlsymbol.h"

#include "common.h"
#include "qlimits.h"
// #include "iprediction.h"
// #include "icliententitylist.h"

#include "sysexternal.h"
// #include "cmd.h"
#include "protocol.h"
// #include "render.h"
// #include "screen.h"

#include "appframework/ilaunchermgr.h"

// #include "gl_shader.h"

#include "cdll_engine_int.h"
#include "client_class.h"
// #include "client.h"
#include "cl_main.h"
// #include "cl_pred.h"

// #include "con_nprint.h"
// #include "debugoverlay.h"
// #include "demo.h"
#include "filesystem.h"
#include "filesystem_engine.h"
#include "host.h"
#include "host_state.h"
#include "proto_version.h"
#include "sys.h"

//#ifndef SWDS            these are all fine under linux now afaik

// #include "vgui_basepanel.h"
// #include "vgui_baseui_interface.h"
// #include "vgui/IVGui.h"
// #include <vgui/IInput.h>
// #include <vgui/ILocalize.h>
// #include <vgui/IPanel.h>
// #include "vgui/IScheme.h"
// #include "vgui/ISurface.h"
// #include "vgui_controls/Controls.h"
// #include "vgui_controls/Label.h"
// #include "vgui_controls/TextEntry.h"
// #include "vgui_controls/Button.h"
// #include "vgui_controls/ComboBox.h"
// #include "vgui_controls/CheckButton.h"
// #include "vgui_controls/FileOpenDialog.h"
// #include "vgui_controls/ScrollBar.h"
// #include "vgui_controls/TreeView.h"
//#endif
