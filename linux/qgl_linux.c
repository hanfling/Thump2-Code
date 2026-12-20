/*
** qgl_linux.c -- modified by Sebastian Kaufel 2026
**
** This file implements the operating system binding of GL to QGL function
** pointers.  When doing a port of Quake2 you must implement the following
** two functions:
**
** QGL_Init() - loads libraries, assigns function pointers, etc.
** QGL_Shutdown() - unloads libraries, NULLs function pointers
*/
#include <float.h>
#include "../ref_gl/gl_local.h"
#include "glw_linux.h"

//#include <GL/fxmesa.h>
#include <GL/glx.h>

#include <dlfcn.h>

const char so_file[] = "/etc/quake2.conf";

/*
//FX Mesa Functions
fxMesaContext (*qfxMesaCreateContext)(GLuint win, GrScreenResolution_t, GrScreenRefresh_t, const GLint attribList[]);
fxMesaContext (*qfxMesaCreateBestContext)(GLuint win, GLint width, GLint height, const GLint attribList[]);
void (*qfxMesaDestroyContext)(fxMesaContext ctx);
void (*qfxMesaMakeCurrent)(fxMesaContext ctx);
fxMesaContext (*qfxMesaGetCurrentContext)(void);
void (*qfxMesaSwapBuffers)(void);
*/

//GLX Functions
XVisualInfo * (*qglXChooseVisual)( Display *dpy, int screen, int *attribList );
GLXContext (*qglXCreateContext)( Display *dpy, XVisualInfo *vis, GLXContext shareList, Bool direct );
void (*qglXDestroyContext)( Display *dpy, GLXContext ctx );
Bool (*qglXMakeCurrent)( Display *dpy, GLXDrawable drawable, GLXContext ctx);
void (*qglXCopyContext)( Display *dpy, GLXContext src, GLXContext dst, GLuint mask );
void (*qglXSwapBuffers)( Display *dpy, GLXDrawable drawable );

#define QGLFN(fn,pfn) pfn q##fn;
#include "../ref_gl/qglfn.h"
#undef QGLFN

void ( APIENTRY * qglColorTableEXT)( int, int, int, int, int, const void * );
void ( APIENTRY * qgl3DfxSetPaletteEXT)( GLuint * );

/*
** QGL_Shutdown
**
** Unloads the specified DLL then nulls out all the proc pointers.
*/
void QGL_Shutdown( void )
{
	if ( glw_state.OpenGLLib )
	{
		dlclose ( glw_state.OpenGLLib );
		glw_state.OpenGLLib = NULL;
	}

	glw_state.OpenGLLib = NULL;

	#define QGLFN(fn,pfn) q##fn = NULL;
	#include "../ref_gl/qglfn.h"
	#undef QGLFN

/*
	qfxMesaCreateContext         = NULL;
	qfxMesaCreateBestContext     = NULL;
	qfxMesaDestroyContext        = NULL;
	qfxMesaMakeCurrent           = NULL;
	qfxMesaGetCurrentContext     = NULL;
	qfxMesaSwapBuffers           = NULL;
*/
	qglXChooseVisual             = NULL;
	qglXCreateContext            = NULL;
	qglXDestroyContext           = NULL;
	qglXMakeCurrent              = NULL;
	qglXCopyContext              = NULL;
	qglXSwapBuffers              = NULL;
}

#define GPA( a ) dlsym( glw_state.OpenGLLib, a )

void *qwglGetProcAddress(char *symbol)
{
	if (glw_state.OpenGLLib)
		return GPA ( symbol );
	return NULL;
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
	if ( ( glw_state.OpenGLLib = dlopen( dllname, RTLD_LAZY | RTLD_GLOBAL ) ) == 0 )
	{
		char	fn[MAX_OSPATH];
		FILE *fp;

//		ri.Con_Printf(PRINT_ALL, "QGL_Init: Can't load %s from /etc/ld.so.conf: %s\n", 
//				dllname, dlerror());

		// try path in /etc/quake2.conf
		if ((fp = fopen(so_file, "r")) == NULL) {
			ri.Con_Printf(PRINT_ALL,  "QGL_Init(\"%s\") failed: can't open %s\n", dllname, so_file);
			return false;
		}
		fgets(fn, sizeof(fn), fp);
		fclose(fp);
		while (*fn && isspace(fn[strlen(fn) - 1]))
			fn[strlen(fn) - 1] = 0;

		strcat(fn, "/");
		strcat(fn, dllname);

		if ( ( glw_state.OpenGLLib = dlopen( fn, RTLD_LAZY ) ) == 0 ) {
			ri.Con_Printf( PRINT_ALL, "%s\n", dlerror() );
			return false;
		}
	}

	#define QGLFN(fn,pfn) q##fn = GPA( #fn );
	#include "../ref_gl/qglfn.h"
	#undef QGLFN

/*
	qfxMesaCreateContext         =  GPA("fxMesaCreateContext");
	qfxMesaCreateBestContext     =  GPA("fxMesaCreateBestContext");
	qfxMesaDestroyContext        =  GPA("fxMesaDestroyContext");
	qfxMesaMakeCurrent           =  GPA("fxMesaMakeCurrent");
	qfxMesaGetCurrentContext     =  GPA("fxMesaGetCurrentContext");
	qfxMesaSwapBuffers           =  GPA("fxMesaSwapBuffers");
*/
	qglXChooseVisual             =  GPA("glXChooseVisual");
	qglXCreateContext            =  GPA("glXCreateContext");
	qglXDestroyContext           =  GPA("glXDestroyContext");
	qglXMakeCurrent              =  GPA("glXMakeCurrent");
	qglXCopyContext              =  GPA("glXCopyContext");
	qglXSwapBuffers              =  GPA("glXSwapBuffers");

	qglColorTableEXT = 0;
	qgl3DfxSetPaletteEXT = 0;

	return true;
}

void GLimp_EnableLogging( qboolean enable )
{
	if ( enable )
	{
		if ( !glw_state.log_fp )
		{
			struct tm *newtime;
			time_t aclock;
			char buffer[1024];

			time( &aclock );
			newtime = localtime( &aclock );

			asctime( newtime );

			Com_sprintf( buffer, sizeof(buffer), "%s/gl.log", ri.FS_Gamedir() ); 
			glw_state.log_fp = fopen( buffer, "wt" );

			fprintf( glw_state.log_fp, "%s\n", asctime( newtime ) );
		}
	}
	else
	{

	}
}


void GLimp_LogNewFrame( void )
{
	fprintf( glw_state.log_fp, "*** R_BeginFrame ***\n" );
}


