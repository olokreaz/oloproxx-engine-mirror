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
// Created by olokr on 29.01.2025.
//

#include <kernel/reporter.hpp>

#include <fast_io.h>
#include <windows.h>

#include <cstdarg>
#include <stdexcept>

static unsigned short g_InitialColor	  = 0xFFFF;
static unsigned short g_LastColor	  = 0xFFFF;
static unsigned short g_BadColor	  = 0xFFFF;
static WORD	      g_BackgroundFlags	  = 0xFFFF;
static bool	      g_bGotInitialColors = false;
extern bool	      g_bQuiet;

static void GetInitialColors( );
static WORD SetConsoleTextColor( int red, int green, int blue, int intensity );
static void RestoreConsoleTextColor( WORD color );
void	    PrintExitStuff( );

class CReporter : public IReporter
{
protected:
	EStatusInit initialize( ) override;
	void	    shutdown( ) override;

public:
	CReporter( );
	~CReporter( ) override;
	void _Msg( std::string_view msg ) override;
	void _Warning( std::string_view msg ) override;
	void _Error( std::string_view msg ) override;
};

__INTERFACE_INSTANCE_IMPL( IReporter, Report, CReporter );

CReporter::CReporter( ) {}
CReporter::~CReporter( ) {}

EStatusInit CReporter::initialize( ) { return eInterfaceStatusInitOk; }
void	    CReporter::shutdown( ) {}

void CReporter::_Msg( const std::string_view msg ) { fast_io::io::print( msg ); }

void CReporter::_Warning( const std::string_view msg )
{
	WORD old = SetConsoleTextColor( 1, 1, 0, 1 );

	fast_io::io::print( msg );

	RestoreConsoleTextColor( old );
}

void CReporter::_Error( const std::string_view msg )
{
	const WORD old = SetConsoleTextColor( 1, 0, 0, 1 );

	printf( "\n************ ERROR ************\n" );
	printf( "%s\n", msg.data( ) );
	printf( "*******************************\n" );
	PrintExitStuff( );

	RestoreConsoleTextColor( old );

	TerminateProcess( GetCurrentProcess( ), 100 );
}

static void GetInitialColors( )
{
	if ( g_bGotInitialColors ) return;

	g_bGotInitialColors = true;

	// Get the old background attributes.
	CONSOLE_SCREEN_BUFFER_INFO oldInfo;
	GetConsoleScreenBufferInfo( GetStdHandle( STD_OUTPUT_HANDLE ), &oldInfo );
	g_InitialColor = g_LastColor = oldInfo.wAttributes & ( FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY );
	g_BackgroundFlags	     = oldInfo.wAttributes & ( BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY );

	g_BadColor = 0;
	if ( g_BackgroundFlags & BACKGROUND_RED ) g_BadColor |= FOREGROUND_RED;
	if ( g_BackgroundFlags & BACKGROUND_GREEN ) g_BadColor |= FOREGROUND_GREEN;
	if ( g_BackgroundFlags & BACKGROUND_BLUE ) g_BadColor |= FOREGROUND_BLUE;
	if ( g_BackgroundFlags & BACKGROUND_INTENSITY ) g_BadColor |= FOREGROUND_INTENSITY;
}

static WORD SetConsoleTextColor( int red, int green, int blue, int intensity )
{
	GetInitialColors( );

	WORD ret = g_LastColor;

	g_LastColor = 0;
	if ( red ) g_LastColor |= FOREGROUND_RED;
	if ( green ) g_LastColor |= FOREGROUND_GREEN;
	if ( blue ) g_LastColor |= FOREGROUND_BLUE;
	if ( intensity ) g_LastColor |= FOREGROUND_INTENSITY;

	// Just use the initial color if there's a match...
	if ( g_LastColor == g_BadColor ) g_LastColor = g_InitialColor;

	SetConsoleTextAttribute( GetStdHandle( STD_OUTPUT_HANDLE ), g_LastColor | g_BackgroundFlags );
	return ret;
}

static void RestoreConsoleTextColor( WORD color )
{
	SetConsoleTextAttribute( GetStdHandle( STD_OUTPUT_HANDLE ), color | g_BackgroundFlags );
	g_LastColor = color;
}

void PrintExitStuff( )
{
	if ( !g_bQuiet ) {
		puts( "Press a key to quit.\n" );
		std::getchar( );
	}
}
