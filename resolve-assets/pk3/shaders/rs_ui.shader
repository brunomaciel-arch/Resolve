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

gfx/rs/ghost
{
	nopicmip
	noTC
	cull	twosided
	{
		map $whiteimage
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen lightingDiffuse
		alphaGen const 0.28
	}
}

gfx/rs/rope
{
	nopicmip
	noTC
	cull	twosided
	{
		map $whiteimage
		rgbGen vertex
	}
}

gfx/rs/hook_tip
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

gfx/rs/no_icon
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/no_icon.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/01_dot
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/01_dot.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/02_cross
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/02_cross.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/03_gap
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/03_gap.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/04_gap_dot
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/04_gap_dot.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/05_tee
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/05_tee.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/06_tee_dot
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/06_tee_dot.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/07_circle
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/07_circle.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/08_circle_dot
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/08_circle_dot.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/09_arcs
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/09_arcs.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/10_scope
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/10_scope.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/11_x
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/11_x.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/12_chevron
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/12_chevron.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/13_chevron_dot
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/13_chevron_dot.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/14_diamond
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/14_diamond.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/15_brackets
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/15_brackets.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair/16_guard
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair/16_guard.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair_none
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair_none.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/crosshair_flash
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/crosshair_flash.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/reticle_pistol
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/reticle_pistol.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/reticle_rifle
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/reticle_rifle.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/reticle_precise
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/reticle_precise.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/reticle_bow
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/reticle_bow.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/reticle_auto
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/reticle_auto.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/reticle_ion
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/reticle_ion.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/reticle_wide
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/reticle_wide.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

gfx/rs/reticle_heavy
{
	nopicmip
	noTC
	{
		clampmap gfx/rs/reticle_heavy.png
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
