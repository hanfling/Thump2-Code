/*
** qgl_irix.c -- modified by Sebastian Kaufel 2026
**
** This file implements the operating system binding of GL to QGL function
** pointers.  When doing a port of Quake2 you must implement the following
** two functions:
**
** QGL_Init() - loads libraries, assigns function pointers, etc.
** QGL_Shutdown() - unloads libraries, NULLs function pointers
*/
#define QGL
#include "../ref_gl/gl_local.h"

static FILE *log_fp = NULL;

#define QGLFN(fn,pfn) pfn q##fn;
#include "../ref_gl/qglfn.h"
#undef QGLFN

void ( APIENTRY * qglColorTableEXT)( int, int, int, int, int, const void * );

/*
** QGL_Shutdown
**
** Unloads the specified DLL then nulls out all the proc pointers.
*/
void QGL_Shutdown( void )
{
	#define QGLFN(fn,pfn) q##fn = NULL;
	#include "../ref_gl/qglfn.h"
	#undef QGLFN

	qglColorTableEXT             = NULL;
}

/*
** QGL_Init
**
** This is responsible for binding our qgl function pointers to 
** the appropriate GL stuff.  In Windows this means doing a 
** LoadLibrary and a bunch of calls to GetProcAddress.  On other
** operating systems we need to do the right thing, whatever that
** might be.
** 
*/
qboolean QGL_Init( const char *dllname )
{
	#define QGLFN(fn,pfn) q##fn = GPA( #fn );
	#include "../ref_gl/qglfn.h"
	#undef QGLFN

	qglColorTableEXT = glColorTableSGI;
	qglColorTableEXT = 0;

	return true;
}

void GLimp_EnableLogging( qboolean enable )
{
	if ( enable )
	{
		if ( !log_fp )
		{
			struct tm *newtime;
			time_t aclock;
			char buffer[1024];

			time( &aclock );
			newtime = localtime( &aclock );

			asctime( newtime );

			sprintf( buffer, "%s/gl.log", ri.FS_Gamedir() ); 
			log_fp = fopen( buffer, "wt");

			fprintf( log_fp, "%s\n", asctime( newtime ) );
		}
	}
	else
	{

	}
}


void GLimp_LogNewFrame( void )
{
	fprintf( log_fp, "*** R_BeginFrame ***\n");
}


