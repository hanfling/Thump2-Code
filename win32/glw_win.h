// glw_win.h -- modified by Sebastian Kaufel 2026

#ifndef _WIN32
#  error You should not be including this file on this platform
#endif

#ifndef __GLW_WIN_H__
#define __GLW_WIN_H__

#define	GLW_WINDOW_CLASS_NAME "Quake 2 - GLW"

#define GLW_WINDOW_STYLE_FULLSCREEN (WS_POPUP|WS_VISIBLE)
#define GLW_WINDOW_STYLE_WINDOWED   (WS_OVERLAPPED|WS_BORDER|WS_CAPTION|WS_VISIBLE)

typedef struct
{
	HINSTANCE	hInstance;
	WNDPROC	wndproc;

	HDC     hDC;			// handle to device context
	HWND    hWnd;			// handle to window
	HGLRC   hGLRC;			// handle to GL rendering context

	HINSTANCE hinstOpenGL;	// HINSTANCE for the OpenGL library

	FILE *log_fp;
} glwstate_t;

extern glwstate_t glw_state;

#endif
