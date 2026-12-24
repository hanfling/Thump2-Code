// gl_draw.c -- modified by Sebastian Kaufel 2026

#include "gl_local.h"

image_t		*draw_chars;

extern	qboolean	scrap_dirty;
void Scrap_Upload (void);


/*
===============
Draw_InitLocal
===============
*/
void Draw_InitLocal (void)
{
	// Load console characters.
	draw_chars = GL_FindImage( "pics/conchars.pcx", it_pic );

	// Don't bilerp characters. This is already implicitly done for all pic.
	qglTextureParameteri( draw_chars->texnum, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	qglTextureParameteri( draw_chars->texnum, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
}



/*
================
Draw_Char

Draws one 8*8 graphics character with 0 being transparent.
It can be clipped to the top of the screen to allow the console to be
smoothly scrolled off.
================
*/
void Draw_Char (int x, int y, int num)
{
	int				row, col;
	float			frow, fcol, size;

	num &= 255;
	
	if ( (num&127) == 32 )
		return;		// space

	if (y <= -8)
		return;			// totally off screen

	row = num>>4;
	col = num&15;

	frow = row*0.0625;
	fcol = col*0.0625;
	size = 0.0625;

	GL_Bind (draw_chars->texnum);

	qglBegin (GL_QUADS);
	qglTexCoord2f (fcol, frow);
	qglVertex2f (x, y);
	qglTexCoord2f (fcol + size, frow);
	qglVertex2f (x+8, y);
	qglTexCoord2f (fcol + size, frow + size);
	qglVertex2f (x+8, y+8);
	qglTexCoord2f (fcol, frow + size);
	qglVertex2f (x, y+8);
	qglEnd ();
}

/*
=============
R_RegisterPic
=============
*/
image_t	*R_RegisterPic (char *name)
{
	image_t *gl;
	char	fullname[MAX_QPATH];

	if (name[0] != '/' && name[0] != '\\')
	{
		Com_sprintf (fullname, sizeof(fullname), "pics/%s.pcx", name);
		gl = GL_FindImage (fullname, it_pic);
	}
	else
		gl = GL_FindImage (name+1, it_pic);

	return gl;
}

/*
=============
Draw_GetPicSize
=============
*/
void Draw_GetPicSize (int *w, int *h, char *pic)
{
	image_t *gl;

	gl = R_RegisterPic (pic);
	if (!gl)
	{
		*w = *h = -1;
		return;
	}
	*w = gl->width;
	*h = gl->height;
}

/*
=============
Draw_StretchPic

This is solely used for drawing the "conback" console background.
=============
*/
void Draw_StretchPic (int x, int y, int w, int h, char *pic)
{
	image_t *gl;
	qboolean is_conback;

	gl = R_RegisterPic (pic);
	if (!gl)
	{
		ri.Con_Printf (PRINT_ALL, "Can't find pic: %s\n", pic);
		return;
	}

	if (scrap_dirty)
		Scrap_Upload ();

	is_conback = !strcmp(pic,"conback");

	GL_Bind (gl->texnum);

	// !! HACK HACK !! Should be sampler instead... !! Also do I want to filter the console background or not?
	if ( gl_nearestkink->value==0.0f )
	{
		qglTextureParameteri( gl->texnum, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		qglTextureParameteri( gl->texnum, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	}

	if ( is_conback ) // !! Or always?
	{
		qglTextureParameteri( gl->texnum, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		qglTextureParameteri( gl->texnum, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
	}

	qglBegin (GL_QUADS);
	qglTexCoord2f (gl->sl, gl->tl);
	qglVertex2f (x, y);
	qglTexCoord2f (gl->sh, gl->tl);
	qglVertex2f (x+w, y);
	qglTexCoord2f (gl->sh, gl->th);
	qglVertex2f (x+w, y+h);
	qglTexCoord2f (gl->sl, gl->th);
	qglVertex2f (x, y+h);
	qglEnd ();

	if ( is_conback )
	{
		qglTextureParameteri( gl->texnum, GL_TEXTURE_WRAP_S, GL_REPEAT );
		qglTextureParameteri( gl->texnum, GL_TEXTURE_WRAP_T, GL_REPEAT );
	}

	// !! HACK HACK !! Should be sampler instead...
	if ( gl_nearestkink->value==0.0f )
	{
		qglTextureParameteri( gl->texnum, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		qglTextureParameteri( gl->texnum, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	}
}


/*
=============
Draw_Pic
=============
*/
void Draw_Pic (int x, int y, char *pic)
{
	image_t *gl;

	gl = R_RegisterPic (pic);
	if (!gl)
	{
		ri.Con_Printf (PRINT_ALL, "Can't find pic: %s\n", pic);
		return;
	}
	if (scrap_dirty)
		Scrap_Upload ();

	GL_Bind (gl->texnum);
	qglBegin (GL_QUADS);
	qglTexCoord2f (gl->sl, gl->tl);
	qglVertex2f (x, y);
	qglTexCoord2f (gl->sh, gl->tl);
	qglVertex2f (x+gl->width, y);
	qglTexCoord2f (gl->sh, gl->th);
	qglVertex2f (x+gl->width, y+gl->height);
	qglTexCoord2f (gl->sl, gl->th);
	qglVertex2f (x, y+gl->height);
	qglEnd ();
}

/*
=============
Draw_TileClear

This repeats a 64*64 tile graphic to fill the screen around a sized down
refresh window.
=============
*/
void Draw_TileClear (int x, int y, int w, int h, char *pic)
{
	image_t	*image;

	image = R_RegisterPic (pic);
	if (!image)
	{
		ri.Con_Printf (PRINT_ALL, "Can't find pic: %s\n", pic);
		return;
	}

	GL_Bind (image->texnum);
	qglBegin (GL_QUADS);
	qglTexCoord2f (x/64.0, y/64.0);
	qglVertex2f (x, y);
	qglTexCoord2f ( (x+w)/64.0, y/64.0);
	qglVertex2f (x+w, y);
	qglTexCoord2f ( (x+w)/64.0, (y+h)/64.0);
	qglVertex2f (x+w, y+h);
	qglTexCoord2f ( x/64.0, (y+h)/64.0 );
	qglVertex2f (x, y+h);
	qglEnd ();
}


/*
=============
Draw_Fill

Fills a box of pixels with a single color
=============
*/
void Draw_Fill (int x, int y, int w, int h, int c)
{
	union
	{
		unsigned	c;
		byte		v[4];
	} color;

	if ( (unsigned)c > 255)
		ri.Sys_Error (ERR_FATAL, "Draw_Fill: bad color");

	qglDisable (GL_TEXTURE_2D);

	color.c = d_8to24table[c];
	qglColor3f (color.v[0]/255.0,
		color.v[1]/255.0,
		color.v[2]/255.0);

	qglBegin (GL_QUADS);

	qglVertex2f (x,y);
	qglVertex2f (x+w, y);
	qglVertex2f (x+w, y+h);
	qglVertex2f (x, y+h);

	qglEnd ();
	qglColor3f (1,1,1);
	qglEnable (GL_TEXTURE_2D);
}

//=============================================================================

/*
================
Draw_FadeScreen

================
*/
void Draw_FadeScreen (void)
{
	qglEnable (GL_BLEND);
	qglDisable (GL_TEXTURE_2D);
	qglColor4f (0, 0, 0, 0.8);
	qglBegin (GL_QUADS);

	qglVertex2f (0,0);
	qglVertex2f (vid.width, 0);
	qglVertex2f (vid.width, vid.height);
	qglVertex2f (0, vid.height);

	qglEnd ();
	qglColor4f (1,1,1,1);
	qglEnable (GL_TEXTURE_2D);
	qglDisable (GL_BLEND);
}


//====================================================================

/*
=============
Draw_StretchRaw

{x,y,w,h}   specifies the on screen drawing region.
{cols,rows} specifies the amount of indexed pixels inside data.
=============
*/
// !! This should be part of glw_state or some qgl_state...
unsigned r_rawpalette[256];

GLuint r_rawtexture_texnum = 0;

int r_rawtexturecols = 0;
int r_rawtexturerows = 0;

unsigned* r_rawimage32 = NULL;
int r_rawimage32pixels = 0;

void Draw_StretchRaw (int x, int y, int w, int h, int cols, int rows, byte *data)
{
	int i;

	if ( gl_debug->value ) // !! Something more compact inside a macro would probably be a good idea...
	{
		qglPushDebugGroup( GL_DEBUG_SOURCE_APPLICATION, 67, -1, "R_DrawStretchRaw" );
	}

	//
	// The expected use case is that DrawStretchRaw is solely used for drawing cinematic frames,
	// so the cols and rows will rarely to never change and hence we rarely to never will
	// destroy and recreate the texture. Otherwise this would be somewhat of a sensible
	// usecase for the glTextImage2D.
	// 
	if ( r_rawtexture_texnum==0 || cols!=r_rawtexturecols || rows!=r_rawtexturerows )
	{
		r_rawtexturecols = cols;
		r_rawtexturerows = rows;

		if ( r_rawtexture_texnum )
		{
			qglDeleteTextures( 1, &r_rawtexture_texnum );
		}

		qglCreateTextures( GL_TEXTURE_2D, 1, &r_rawtexture_texnum );
		qglObjectLabel( GL_TEXTURE, r_rawtexture_texnum, -1, "***r_rawtexture***" );

		qglTextureStorage2D( r_rawtexture_texnum, 1, GL_RGBA8, r_rawtexturecols, r_rawtexturerows );

		qglTextureParameteri( r_rawtexture_texnum, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		qglTextureParameteri( r_rawtexture_texnum, GL_TEXTURE_MAG_FILTER, GL_LINEAR );

		// !! GL_CLAMP_TO_BORDER with a black border might be neat for the transition to black bars (when we get some cinematic scaling options).
		qglTextureParameteri( r_rawtexture_texnum, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		qglTextureParameteri( r_rawtexture_texnum, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
	}

	// Ensure buffer for depalettization is large enough.
	if ( r_rawimage32pixels<(cols*rows) ) 
	{
		r_rawimage32pixels = max(256,cols)*max(256,rows);
		r_rawimage32 = (unsigned*)realloc( r_rawimage32, r_rawimage32pixels*sizeof(unsigned) );
	}

	// Depalettize.
	for ( i=0; i<(cols*rows); i++ )
	{
		r_rawimage32[i] = r_rawpalette[data[i]];
	}

	qglTextureSubImage2D( r_rawtexture_texnum, 0, 0, 0, r_rawtexturecols, r_rawtexturerows, GL_RGBA, GL_UNSIGNED_BYTE, r_rawimage32 );

	// !! TODO !! USE SAMPLER !!
	if ( gl_nearestkink->value!=0.0f )
	{
		qglTextureParameteri( r_rawtexture_texnum, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	}
	else
	{
		qglTextureParameteri( r_rawtexture_texnum, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	}

	GL_Bind( r_rawtexture_texnum );

	// ?! BLEND, ETC. STATE !?

	qglBegin( GL_TRIANGLE_FAN );
	qglTexCoord2f( 0.0f, 0.0f ); qglVertex2f( x,   y   );
	qglTexCoord2f( 1.0f, 0.0f ); qglVertex2f( x+w, y   );
	qglTexCoord2f( 1.0f, 1.0f ); qglVertex2f( x+w, y+h );
	qglTexCoord2f( 0.0f, 1.0f ); qglVertex2f( x,   y+h );
	qglEnd();

	// Originally this used texture 0 for the actual rawtexture, so mayhaps restore it as further texture 0 shenanigans are to be expected. --han
	GL_Bind( 0 );

	if ( gl_debug->value )
	{
		qglPopDebugGroup(); // DrawStretchRaw.
	}
}

/*
=============
R_SetPalette -- aka CinematicSetPalette -- which actually sets palette for DrawStretchRaw/Draw_StretchRaw and clears to black.
=============
*/
void R_SetPalette ( const unsigned char *palette)
{
	int		i;

	byte *rp = ( byte * ) r_rawpalette;

	if ( palette )
	{
		for ( i = 0; i < 256; i++ )
		{
			rp[i*4+0] = palette[i*3+0];
			rp[i*4+1] = palette[i*3+1];
			rp[i*4+2] = palette[i*3+2];
			rp[i*4+3] = 0xff;
		}
	}
	else
	{
		for ( i = 0; i < 256; i++ )
		{
			rp[i*4+0] = d_8to24table[i] & 0xff;
			rp[i*4+1] = ( d_8to24table[i] >> 8 ) & 0xff;
			rp[i*4+2] = ( d_8to24table[i] >> 16 ) & 0xff;
			rp[i*4+3] = 0xff;
		}
	}

	if ( 0 ) // Let's see what happens, when this clear disappears. Nobody would dare to abuse SetCinemeaticPalette to clear the screen, right? --han
	{
		qglClearColor (0,0,0,0);
		qglClear (GL_COLOR_BUFFER_BIT);
		qglClearColor (1,0, 0.5 , 0.5);
	}
}

