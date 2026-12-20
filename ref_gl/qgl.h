/*
** qgl.h -- modified by Sebastian Kaufel 2026
*/

#ifndef __QGL_H__
#define __QGL_H__

#ifdef _WIN32
#define WINVER       0x0A00 // Win10.
#define _WIN32_WINNT 0x0A00 // Win10.
#include <windows.h>
#endif

#include <GL/glcorearb.h>

#ifdef _WIN32
#include <GL/wglext.h>
#elif defined(__linux__)
//#include <GL/fxmesa.h>
#include <GL/glx.h>
#endif

qboolean QGL_Init( const char *dllname );
void     QGL_Shutdown( void );

#ifdef _WIN32
// OpenGL x.x Compatiblity (partially).
#define GL_POLYGON                        0x0009
#define GL_POINT_SMOOTH                   0x0B10
#define GL_MODELVIEW_MATRIX               0x0BA6
#define GL_ALPHA_TEST                     0x0BC0
#define GL_MODELVIEW                      0x1700
#define GL_PROJECTION                     0x1701
#define GL_COLOR_INDEX                    0x1900
#define GL_FLAT                           0x1D00
#define GL_SMOOTH                         0x1D01
#define GL_MODULATE                       0x2100
#define GL_TEXTURE_ENV_MODE               0x2200
#define GL_TEXTURE_ENV                    0x2300
#define GL_LUMINANCE8                     0x8040
#define GL_INTENSITY8                     0x804B
#define GL_COLOR_ARRAY                    0x8076
#define GL_POINT_SIZE_MIN                 0x8126
#define GL_POINT_SIZE_MAX                 0x8127
#define GL_POINT_DISTANCE_ATTENUATION			0x8129

typedef void (APIENTRYP PFNGLBEGINPROC) (GLenum mode);
typedef void (APIENTRYP PFNGLVERTEX2F) (GLfloat x, GLfloat y);
typedef void (APIENTRYP PFNGLVERTEX3F) (GLfloat x, GLfloat y, GLfloat z);
typedef void (APIENTRYP PFNGLVERTEX3FV) (const GLfloat *v);
typedef void (APIENTRYP PFNGLCOLOR3F) (GLfloat red, GLfloat green, GLfloat blue);
typedef void (APIENTRYP PFNGLCOLOR3FV) (const GLfloat *v);
typedef void (APIENTRYP PFNGLCOLOR4F) (GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef void (APIENTRYP PFNGLCOLOR4FV) (const GLfloat *v);
typedef void (APIENTRYP PFNGLCOLOR4UBV) (const GLubyte *v);
typedef void (APIENTRYP PFNGLTEXCOORD2F) (GLfloat s, GLfloat t);
typedef void (APIENTRYP PFNGLENDPROC) (void);

typedef void (APIENTRYP PFNGLFRUSTUM) (GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble zNear, GLdouble zFar);
typedef void (APIENTRYP PFNGLLOADIDENTITY) (void);
typedef void (APIENTRYP PFNGLLOADMATRIXF) (const GLfloat *m);
typedef void (APIENTRYP PFNGLMATRIXMODE) (GLenum mode);
typedef void (APIENTRYP PFNGLORTHO) (GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble zNear, GLdouble zFar);
typedef void (APIENTRYP PFNGLPOPMATRIX) (void);
typedef void (APIENTRYP PFNGLPUSHMATRIX) (void);
typedef void (APIENTRYP PFNGLROTATEF) (GLfloat angle, GLfloat x, GLfloat y, GLfloat z);
typedef void (APIENTRYP PFNGLSCALEF) (GLfloat x, GLfloat y, GLfloat z);
typedef void (APIENTRYP PFNGLTRANSLATEF) (GLfloat x, GLfloat y, GLfloat z);

typedef void (APIENTRYP PFNGLENABLECLIENTSTATE) (GLenum array);
typedef void (APIENTRYP PFNGLDISABLECLIENTSTATE) (GLenum array);
typedef void (APIENTRYP PFNGLARRAYELEMENTPROC) (GLint i);
typedef void (APIENTRYP PFNGLVERTEXPOINTER) (GLint size, GLenum type, GLsizei stride, const GLvoid *pointer);
typedef void (APIENTRYP PFNGLCOLORPOINTER) (GLint size, GLenum type, GLsizei stride, const GLvoid *pointer);

typedef void (APIENTRYP PFNGLALPHAFUNCPROC) (GLenum func, GLclampf ref);
typedef void (APIENTRYP PFNGLTEXENVF) (GLenum target, GLenum pname, GLfloat param);
typedef void (APIENTRYP PFNGLSHADEMODEL) (GLenum mode);

typedef void (APIENTRYP PFNGLCLIENTACTIVETEXTUREPROC) (GLenum texture);
typedef void (APIENTRYP PFNGLMULTITEXCOORD2FPROC) (GLenum target, GLfloat s, GLfloat t);
#endif

#define QGLFN(fn,pfn) extern pfn q##fn;
#include "qglfn.h"
#undef QGLFN

extern	void ( APIENTRY * qglColorTableEXT)( int, int, int, int, int, const void * );

#ifdef _WIN32
extern BOOL ( WINAPI * qwglSwapIntervalEXT)( int interval );
#endif

#ifdef __linux__

// local function in dll
extern void *qwglGetProcAddress(char *symbol);

extern void (*qgl3DfxSetPaletteEXT)(GLuint *);

/*
//FX Mesa Functions
extern fxMesaContext (*qfxMesaCreateContext)(GLuint win, GrScreenResolution_t, GrScreenRefresh_t, const GLint attribList[]);
extern fxMesaContext (*qfxMesaCreateBestContext)(GLuint win, GLint width, GLint height, const GLint attribList[]);
extern void (*qfxMesaDestroyContext)(fxMesaContext ctx);
extern void (*qfxMesaMakeCurrent)(fxMesaContext ctx);
extern fxMesaContext (*qfxMesaGetCurrentContext)(void);
extern void (*qfxMesaSwapBuffers)(void);
*/

//GLX Functions
extern XVisualInfo * (*qglXChooseVisual)( Display *dpy, int screen, int *attribList );
extern GLXContext (*qglXCreateContext)( Display *dpy, XVisualInfo *vis, GLXContext shareList, Bool direct );
extern void (*qglXDestroyContext)( Display *dpy, GLXContext ctx );
extern Bool (*qglXMakeCurrent)( Display *dpy, GLXDrawable drawable, GLXContext ctx);
extern void (*qglXCopyContext)( Display *dpy, GLXContext src, GLXContext dst, GLuint mask );
extern void (*qglXSwapBuffers)( Display *dpy, GLXDrawable drawable );

// 3dfxSetPaletteEXT shunt
void Fake_glColorTableEXT( GLenum target, GLenum internalformat,
                             GLsizei width, GLenum format, GLenum type,
                             const GLvoid *table );

#endif // linux

/*
** extension constants
*/

#ifdef __sgi
#define GL_SHARED_TEXTURE_PALETTE_EXT		GL_TEXTURE_COLOR_TABLE_SGI
#else
#define GL_SHARED_TEXTURE_PALETTE_EXT		0x81FB
#endif

#endif
