// RESOLVE: gerado por resolve-assets/gen_ui_art.py

gfx/rs/diamond
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/diamond.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/diamond_line
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/diamond_line.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/tri_br
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/tri_br.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/tri_tl
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/tri_tl.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/arrow_r
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/arrow_r.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/arrow_d
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/arrow_d.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/grad_h
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/grad_h.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/grad_v
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/grad_v.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/vignette
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/vignette.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/photo_vignette
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/photo_vignette.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/photo_mul
{
	nopicmip
	nomipmaps
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen vertex
	}
}

gfx/rs/photo_add
{
	nopicmip
	nomipmaps
	{
		map $whiteimage
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
	}
}

gfx/rs/photo_dbl
{
	nopicmip
	nomipmaps
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_SRC_COLOR
		rgbGen vertex
	}
}

gfx/rs/photo_grain
{
	nopicmip
	nomipmaps
	noTC
	{
		map gfx/rs/photo_grain.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/saber_glow
{
	nopicmip
	noTC
	cull	twosided
	{
		clampmap gfx/rs/saber_glow.png
		blendFunc GL_ONE GL_ONE
		glow
		rgbGen vertex
	}
}

gfx/rs/saber_core
{
	nopicmip
	noTC
	cull	twosided
	{
		clampmap gfx/rs/saber_core.png
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
	}
}

gfx/rs/saber_fan
{
	nopicmip
	noTC
	cull	twosided
	{
		map $whiteimage
		blendFunc GL_ONE GL_ONE
		rgbGen vertex
	}
}

gfx/rs/saber_edge
{
	nopicmip
	noTC
	cull	twosided
	{
		clampmap gfx/rs/saber_edge.png
		blendFunc GL_ONE GL_ONE
		glow
		rgbGen vertex
	}
	{
		clampmap gfx/rs/saber_edgecore.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen identityLighting
		alphaGen vertex
	}
}

gfx/rs/kyber
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/kyber.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/kyber_rgb
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/kyber_rgb.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/kyber_light
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/kyber_light.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/cursor
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/cursor.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/ink
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/ink.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/empty
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/empty.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/hl_row
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/hl_row.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/hl_red
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/hl_red.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/panel
{
	nopicmip
	noTC
	nomipmaps
	{
		clampmap gfx/rs/panel.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/bg_classic
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/bg_classic.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/wordmark
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/wordmark.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/console
{
	nopicmip
	noTC
	nomipmaps
	{
		map gfx/rs/console.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}
