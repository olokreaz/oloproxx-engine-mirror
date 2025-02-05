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

#if defined( _WIN32 ) && !defined( _X360 )
	#define WIN32_LEAN_AND_MEAN
	// 0x0601 gives us access to Windows 7 features. We have to be careful not to
	// depend on these features because we still support Windows XP.
	#define _WIN32_WINNT 0x0601
	#include <assert.h>
	#include <windows.h>
#endif

// tier0
#include "tier0/basetypes.h"
#include "tier0/dbg.h"
#include "tier0/dbgflag.h"
#ifdef STEAM
	#include "tier0/memhook.h"
#endif
#include "tier0/validator.h"

// First include standard libraries
#include "tier0/valve_off.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#ifdef OSX
	#include <malloc/malloc.h>
#else
	#include <malloc.h>
#endif
#include "tier0/valve_minmax_off.h"    // GCC 4.2.2 headers screw up our min/max defs.
#include "tier0/valve_minmax_on.h"     // GCC 4.2.2 headers screw up our min/max defs.

#include <assert.h>
#include <ctype.h>
#include <limits.h>
#include <memory.h>
#include <stddef.h>

#include <map>
#ifdef POSIX
	#include <ctype.h>
	#include <limits.h>
	#define _MAX_PATH PATH_MAX
#endif

#include "tier0/valve_on.h"
