/*
** glw_imp.c -- modified by Sebastian Kaufel 2026
**
** This file contains ALL Win32 specific stuff having to do with the
** OpenGL refresh.  When a port is being made the following functions
** must be implemented by the port:
**
** GLimp_EndFrame
** GLimp_Init
** GLimp_Shutdown
** GLimp_SwitchFullscreen
**
*/
#include <assert.h>
#define WINVER       0x0A00 // Win10.
#define _WIN32_WINNT 0x0A00 // Win10.
#include <windows.h>
#include "../ref_gl/gl_local.h"
#include "glw_win.h"
#include "winquake.h"

//static qboolean GLimp_SwitchFullscreen( int width, int height );
LONG WINAPI GLimp_WndProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam );
qboolean GLimp_InitGL (void);

glwstate_t glw_state;

extern cvar_t *vid_fullscreen;
extern cvar_t *vid_ref;

/*
** VID_DestroyWindow
*/
qboolean VID_DestroyWindow()
{
	if ( !wglMakeCurrent( NULL, NULL ) )
		ri.Con_Printf( PRINT_ALL, "ref_gl::R_Shutdown() - wglMakeCurrent failed\n");
	if ( glw_state.hGLRC )
	{
		if (  !wglDeleteContext( glw_state.hGLRC ) )
			ri.Con_Printf( PRINT_ALL, "ref_gl::R_Shutdown() - wglDeleteContext failed\n");
		glw_state.hGLRC = NULL;
	}
	if (glw_state.hDC)
	{
		if ( !ReleaseDC( glw_state.hWnd, glw_state.hDC ) )
			ri.Con_Printf( PRINT_ALL, "ref_gl::R_Shutdown() - ReleaseDC failed\n" );
		glw_state.hDC   = NULL;
	}
	if (glw_state.hWnd)
	{
		DestroyWindow (	glw_state.hWnd );
		glw_state.hWnd = NULL;
	}

	if ( gl_state.fullscreen )
	{
		gl_state.fullscreen = false;
	}

	return true;
}

/*
** VID_CreateWindow
*/
qboolean VID_CreateWindow( int width, int height, qboolean fullscreen )
{
	RECT			r;
	cvar_t			*vid_xpos, *vid_ypos;
	int				stylebits;
	int				x, y, w, h;
	int				exstyle;

	if (fullscreen)
	{
		exstyle = WS_EX_TOPMOST;
		stylebits = GLW_WINDOW_STYLE_FULLSCREEN;
	}
	else
	{
		exstyle = 0;
		stylebits = GLW_WINDOW_STYLE_WINDOWED;
	}

	r.left = 0;
	r.top = 0;
	r.right  = width;
	r.bottom = height;

	AdjustWindowRect (&r, stylebits, FALSE);

	w = r.right - r.left;
	h = r.bottom - r.top;

	if (fullscreen)
	{
		x = 0;
		y = 0;
	}
	else
	{
		vid_xpos = ri.Cvar_Get ("vid_xpos", "0", 0);
		vid_ypos = ri.Cvar_Get ("vid_ypos", "0", 0);
		x = vid_xpos->value;
		y = vid_ypos->value;
	}

	glw_state.hWnd = CreateWindowEx (
		 exstyle, 
		 GLW_WINDOW_CLASS_NAME,
		 WINDOW_TITLE,
		 stylebits,
		 x, y, w, h,
		 NULL,
		 NULL,
		 glw_state.hInstance,
		 NULL);

	if (!glw_state.hWnd)
		ri.Sys_Error (ERR_FATAL, "Couldn't create window");
	
	ShowWindow( glw_state.hWnd, SW_SHOW );
	UpdateWindow( glw_state.hWnd );

	// init all the gl stuff for the window
	if (!GLimp_InitGL ())
	{
		ri.Con_Printf( PRINT_ALL, "VID_CreateWindow() - GLimp_InitGL failed\n");
		return false;
	}

	SetForegroundWindow( glw_state.hWnd );
	SetFocus( glw_state.hWnd );

	// let the sound and input subsystems know about the new window
	ri.Vid_NewWindow (width, height);

	return true;
}

/*
** GLimp_SetMode
*/
rserr_t GLimp_SetMode( int *pwidth, int *pheight, int mode, qboolean fullscreen )
{
	int width, height;
	const char *win_fs[] = { "W", "FS" };

	ri.Con_Printf( PRINT_ALL, "Initializing OpenGL display\n");

	ri.Con_Printf (PRINT_ALL, "...setting mode %d:", mode );

	if ( !ri.Vid_GetModeInfo( &width, &height, mode ) )
	{
		ri.Con_Printf( PRINT_ALL, " invalid mode\n" );
		return rserr_invalid_mode;
	}

	ri.Con_Printf( PRINT_ALL, " %d %d %s\n", width, height, win_fs[fullscreen] );

	// destroy the existing window
	if (glw_state.hWnd)
	{
		//GLimp_Shutdown ();
		VID_DestroyWindow ();
	}

	if ( fullscreen )
	{
		// pull desktop resolution.
		HWND hDesktopWnd = GetDesktopWindow();
		HDC  hDesktopDC  = GetDC( hDesktopWnd );

		//int desktop_bits   = GetDeviceCaps( hDesktopDC, BITSPIXEL );
		int desktop_width  = GetDeviceCaps( hDesktopDC, HORZRES   );
		int desktop_height = GetDeviceCaps( hDesktopDC, VERTRES   );

		ReleaseDC( 0, hDesktopDC );

		ri.Con_Printf( PRINT_ALL, "...attempting fullscreen\n" );

		ri.Con_Printf( PRINT_ALL, "...using desktop display width of %d\n", desktop_width );
		ri.Con_Printf( PRINT_ALL, "...using desktop display height of %d\n", desktop_height );

		*pwidth = desktop_width;
		*pheight = desktop_height;

		gl_state.fullscreen = true;

		ri.Con_Printf( PRINT_ALL, "ok\n" );

		if ( !VID_CreateWindow (desktop_width, desktop_height, true) )
			return rserr_invalid_mode;

		return rserr_ok;
	}
	else
	{
		ri.Con_Printf( PRINT_ALL, "...setting windowed mode\n" );

		*pwidth = width;
		*pheight = height;
		gl_state.fullscreen = false;
		if ( !VID_CreateWindow (width, height, false) )
			return rserr_invalid_mode;
	}

	return rserr_ok;
}

/*
** GLimp_Shutdown
**
** This routine does all OS specific shutdown procedures for the OpenGL
** subsystem.  Under OpenGL this means NULLing out the current DC and
** HGLRC, deleting the rendering context, and releasing the DC acquired
** for the window.  The state structure is also nulled out.
** At the end nulls out all the proc pointers.
**
*/
void GLimp_Shutdown( void )
{
	VID_DestroyWindow();

	if ( glw_state.log_fp )
	{
		fclose( glw_state.log_fp );
		glw_state.log_fp = 0;
	}

	#define QGLFN(fn,pfn) q##fn = NULL;
	#include "../ref_gl/qglfn.h"
	#undef QGLFN

	qwglSwapIntervalEXT        	 = NULL;

	if ( glw_state.hInstance )
	{
		UnregisterClass (GLW_WINDOW_CLASS_NAME, glw_state.hInstance);
	}
}

/*
** GLimp_Init
**
** This routine is responsible for initializing the OS specific portions
** of OpenGL.  Under Win32 this means dealing with the pixelformats and
** doing the wgl interface stuff.
** This is also responsible for binding our qgl function pointers to 
** the appropriate GL stuff.  In Windows this means doing a 
** bunch of calls to gwglGetProcAddress or GetProcAddress.
*/
qboolean GLimp_Init( void *hinstance, void *wndproc )
{
	WNDCLASS wc;

	glw_state.hInstance = ( HINSTANCE ) hinstance;
	glw_state.wndproc   = ( WNDPROC ) wndproc;

	// Register the window class
	wc.style         = 0;
	//wc.lpfnWndProc   = (WNDPROC)wndproc;
	wc.lpfnWndProc   = GLimp_WndProc;
	wc.cbClsExtra    = 0;
	wc.cbWndExtra    = 0;
	wc.hInstance     = ( HINSTANCE ) hinstance;
	wc.hIcon         = 0;
	wc.hCursor       = LoadCursor (NULL,IDC_ARROW);
	wc.hbrBackground = (void *)COLOR_GRAYTEXT;
	wc.lpszMenuName  = 0;
	wc.lpszClassName = GLW_WINDOW_CLASS_NAME;

	if ( !RegisterClass (&wc) )
	{
		ri.Sys_Error (ERR_FATAL, "Couldn't register window class");
		return false;
	}

	#define QGLFN(fn,pfn) q##fn = (pfn)GetProcAddress( glw_state.hinstOpenGL, #fn );
	#include "../ref_gl/qglfn.h"
	#undef QGLFN

	#define GPA( a ) GetProcAddress( glw_state.hinstOpenGL, a )
	#pragma warning (disable : 4113 4133 4047 )

	qwglSwapIntervalEXT          = NULL;

	qglColorTableEXT             = NULL;

	#pragma warning (default : 4113 4133 4047 )

	// !! Focce these off as their entry points are currently not loaded (need to be loaded over wglGetProcAddress after context creation).
	ri.Cvar_Set( "gl_vertex_arrays", "0" );
	ri.Cvar_Set( "gl_ext_multitexture", "0" );
	ri.Cvar_Set( "gl_ext_pointparameters", "0" );

	return true;
}

qboolean GLimp_InitGL (void)
{
    PIXELFORMATDESCRIPTOR pfd = 
	{
		sizeof(PIXELFORMATDESCRIPTOR),	// size of this pfd
		1,								// version number
		PFD_DRAW_TO_WINDOW |			// support window
		PFD_SUPPORT_OPENGL |			// support OpenGL
		PFD_DOUBLEBUFFER,				// double buffered
		PFD_TYPE_RGBA,					// RGBA type
		24,								// 24-bit color depth
		0, 0, 0, 0, 0, 0,				// color bits ignored
		0,								// no alpha buffer
		0,								// shift bit ignored
		0,								// no accumulation buffer
		0, 0, 0, 0, 					// accum bits ignored
		32,								// 32-bit z-buffer	
		0,								// no stencil buffer
		0,								// no auxiliary buffer
		PFD_MAIN_PLANE,					// main layer
		0,								// reserved
		0, 0, 0							// layer masks ignored
    };
    int  pixelformat;
	cvar_t *stereo;
	
	stereo = ri.Cvar_Get( "cl_stereo", "0", 0 );

	/*
	** set PFD_STEREO if necessary
	*/
	if ( stereo->value != 0 )
	{
		ri.Con_Printf( PRINT_ALL, "...attempting to use stereo\n" );
		pfd.dwFlags |= PFD_STEREO;
		gl_state.stereo_enabled = true;
	}
	else
	{
		gl_state.stereo_enabled = false;
	}

	/*
	** Get a DC for the specified window
	*/
	if ( glw_state.hDC != NULL )
		ri.Con_Printf( PRINT_ALL, "GLimp_InitGL() - non-NULL DC exists\n" );

    if ( ( glw_state.hDC = GetDC( glw_state.hWnd ) ) == NULL )
	{
		ri.Con_Printf( PRINT_ALL, "GLimp_InitGL() - GetDC failed\n" );
		return false;
	}

	if ( ( pixelformat = ChoosePixelFormat( glw_state.hDC, &pfd)) == 0 )
	{
		ri.Con_Printf (PRINT_ALL, "GLimp_InitGL() - ChoosePixelFormat failed\n");
		return false;
	}
	if ( SetPixelFormat( glw_state.hDC, pixelformat, &pfd) == FALSE )
	{
		ri.Con_Printf (PRINT_ALL, "GLimp_InitGL() - SetPixelFormat failed\n");
		return false;
	}
	DescribePixelFormat( glw_state.hDC, pixelformat, sizeof( pfd ), &pfd );

	/*
	** report if stereo is desired but unavailable
	*/
	if ( !( pfd.dwFlags & PFD_STEREO ) && ( stereo->value != 0 ) ) 
	{
		ri.Con_Printf( PRINT_ALL, "...failed to select stereo pixel format\n" );
		ri.Cvar_SetValue( "cl_stereo", 0 );
		gl_state.stereo_enabled = false;
	}

	/*
	** startup the OpenGL subsystem by creating a context and making
	** it current
	*/
	if ( ( glw_state.hGLRC = wglCreateContext( glw_state.hDC ) ) == 0 )
	{
		ri.Con_Printf (PRINT_ALL, "GLimp_InitGL() - wglCreateContext failed\n");

		goto fail;
	}

    if ( !wglMakeCurrent( glw_state.hDC, glw_state.hGLRC ) )
	{
		ri.Con_Printf (PRINT_ALL, "GLimp_InitGL() - wglMakeCurrent failed\n");

		goto fail;
	}

	/*
	** print out PFD specifics 
	*/
	ri.Con_Printf( PRINT_ALL, "GL PFD: color(%d-bits) Z(%d-bit)\n", ( int ) pfd.cColorBits, ( int ) pfd.cDepthBits );

	//#define QGLFN(fn,pfn) q##fn = (pfn)wglGetProcAddress( #fn ); if ( !q##fn ) { q##fn = (pfn)GetProcAddress( glw_state.hinstOpenGL, #fn ); } if ( !q##fn ) { ri.Con_Printf( PRINT_ALL, "GLimp_InitGL() - Loading %s failed\n", #fn ); goto fail; }
	#define QGLFN(fn,pfn) q##fn = (pfn)wglGetProcAddress( #fn ); if ( !q##fn ) { q##fn = (pfn)GetProcAddress( glw_state.hinstOpenGL, #fn ); } if ( !q##fn ) { ri.Sys_Error( ERR_FATAL, "GLimp_InitGL() - Loading %s failed\n", #fn ); }	
	#include "../ref_gl/qglfn.h"
	#undef QGLFN

	return true;

fail:
	if ( glw_state.hGLRC )
	{
		wglDeleteContext( glw_state.hGLRC );
		glw_state.hGLRC = NULL;
	}

	if ( glw_state.hDC )
	{
		ReleaseDC( glw_state.hWnd, glw_state.hDC );
		glw_state.hDC = NULL;
	}
	return false;
}

/*
** GLimp_BeginFrame
*/
void GLimp_BeginFrame( float camera_separation )
{
	//if ( gl_bitdepth->modified )
	//{
		//gl_bitdepth->modified = false;
	//}

	if ( camera_separation < 0 && gl_state.stereo_enabled )
	{
		qglDrawBuffer( GL_BACK_LEFT );
	}
	else if ( camera_separation > 0 && gl_state.stereo_enabled )
	{
		qglDrawBuffer( GL_BACK_RIGHT );
	}
	else
	{
		qglDrawBuffer( GL_BACK );
	}
}

/*
** GLimp_EndFrame
** 
** Responsible for doing a swapbuffers and possibly for other stuff
** as yet to be determined.  Probably better not to make this a GLimp
** function and instead do a call to GLimp_SwapBuffers.
*/
void GLimp_EndFrame (void)
{
	int		err;

	err = qglGetError();
	assert( err == GL_NO_ERROR );

	if ( stricmp( gl_drawbuffer->string, "GL_BACK" ) == 0 )
	{
		if ( !SwapBuffers( glw_state.hDC ) )
			ri.Sys_Error( ERR_FATAL, "GLimp_EndFrame() - SwapBuffers() failed!\n" );
	}
}

/*
** GLimp_AppActivate
*/
void GLimp_AppActivate( qboolean active )
{
	if ( active )
	{
		SetForegroundWindow( glw_state.hWnd );
		ShowWindow( glw_state.hWnd, SW_RESTORE );
	}
	else
	{
		if ( vid_fullscreen->value )
			ShowWindow( glw_state.hWnd, SW_MINIMIZE );
	}
}

/*
** GLimp_WndProc
**
** GLimp side hook into the WndProc.
**
*/
LONG WINAPI GLimp_WndProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	if ( glw_state.wndproc )
		return glw_state.wndproc( hWnd, uMsg, wParam, lParam );
	else
		return DefWindowProc( hWnd, uMsg, wParam, lParam );
}
