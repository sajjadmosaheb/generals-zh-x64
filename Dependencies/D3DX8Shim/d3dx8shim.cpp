/*
** [local-build patch] Minimal D3DX8 implementation for 64-bit builds.
**
** The d3dx8.lib shipped with the min-dx8-sdk (and the legacy DirectX SDK) is
** 32-bit only, so a 64-bit link of the game has no D3DX8 to resolve against.
** This file implements the exact subset of D3DX8 that Generals' WW3D2 layer
** references, with behavior matching the original library closely enough for
** gameplay:
**
**   - D3DXMatrixMultiply / Inverse / Transpose / Scaling / Translation
**   - D3DXVec4Transform
**   - D3DXCreateTexture / CubeTexture / VolumeTexture (pass-through to D3D8)
**   - D3DXLoadSurfaceFromSurface (CopyRects fast path, software
**     convert/scale fallback for the common uncompressed formats)
**   - D3DXFilterTexture (box-filtered mipmap generation)
**   - D3DXCreateTextureFromFileExA (TGA / BMP / DDS loader with mipmaps)
**
** Rarely used code paths (compressed format conversion, volume filtering,
** exotic pixel formats) return D3DXERR_INVALIDCALL, mirroring D3DX, so
** callers fall back gracefully.
*/

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d8.h>
#include <d3dx8.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef D3DXERR_INVALIDCALL
#define D3DXERR_INVALIDCALL MAKE_D3DHRESULT(2903)
#endif

namespace
{

struct RGBA
{
	unsigned char r, g, b, a;
};

bool IsBlitFormat(D3DFORMAT fmt)
{
	switch (fmt)
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_X8R8G8B8:
		case D3DFMT_R8G8B8:
		case D3DFMT_R5G6B5:
		case D3DFMT_X1R5G5B5:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_A4R4G4B4:
		case D3DFMT_X4R4G4B4:
		case D3DFMT_A8:
		case D3DFMT_L8:
		case D3DFMT_A8L8:
		case D3DFMT_R3G3B2:
			return true;
		default:
			return false;
	}
}

bool HasAlphaChannel(D3DFORMAT fmt)
{
	switch (fmt)
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_A4R4G4B4:
		case D3DFMT_A8:
		case D3DFMT_A8L8:
			return true;
		default:
			return false;
	}
}

bool IsCompressedFormat(D3DFORMAT fmt)
{
	switch (fmt)
	{
		case D3DFMT_DXT1:
		case D3DFMT_DXT2:
		case D3DFMT_DXT3:
		case D3DFMT_DXT4:
		case D3DFMT_DXT5:
			return true;
		default:
			return false;
	}
}

unsigned MaskShift(unsigned mask)
{
	unsigned shift = 0;
	while (shift < 32 && ((mask >> shift) & 1u) == 0u)
	{
		++shift;
	}
	return (shift < 32) ? shift : 0;
}

unsigned MaskBits(unsigned mask)
{
	unsigned bits = 0;
	while (mask)
	{
		bits += (mask & 1u);
		mask >>= 1;
	}
	return bits ? bits : 1;
}

unsigned BytesPerPixel(D3DFORMAT fmt)
{
	switch (fmt)
	{
		case D3DFMT_R8G8B8:
			return 3;
		case D3DFMT_R5G6B5:
		case D3DFMT_X1R5G5B5:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_A4R4G4B4:
		case D3DFMT_X4R4G4B4:
		case D3DFMT_A8L8:
			return 2;
		case D3DFMT_A8:
		case D3DFMT_L8:
		case D3DFMT_R3G3B2:
			return 1;
		case D3DFMT_A8R8G8B8:
		case D3DFMT_X8R8G8B8:
		default:
			return 4;
	}
}

unsigned char Expand5(unsigned v)
{
	return (unsigned char)((v << 3) | (v >> 2));
}

unsigned char Expand6(unsigned v)
{
	return (unsigned char)((v << 2) | (v >> 4));
}

unsigned char Expand4(unsigned v)
{
	return (unsigned char)(v * 17);
}

RGBA DecodePixel(D3DFORMAT fmt, const unsigned char* p)
{
	RGBA out;
	out.r = 0;
	out.g = 0;
	out.b = 0;
	out.a = 255;

	switch (fmt)
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_X8R8G8B8:
			out.b = p[0];
			out.g = p[1];
			out.r = p[2];
			out.a = (fmt == D3DFMT_A8R8G8B8) ? p[3] : 255;
			break;
		case D3DFMT_R8G8B8:
			out.b = p[0];
			out.g = p[1];
			out.r = p[2];
			break;
		case D3DFMT_R5G6B5:
		{
			unsigned v = (unsigned)p[0] | ((unsigned)p[1] << 8);
			out.r = Expand5((v >> 11) & 31);
			out.g = Expand6((v >> 5) & 63);
			out.b = Expand5(v & 31);
			break;
		}
		case D3DFMT_X1R5G5B5:
		case D3DFMT_A1R5G5B5:
		{
			unsigned v = (unsigned)p[0] | ((unsigned)p[1] << 8);
			out.r = Expand5((v >> 10) & 31);
			out.g = Expand5((v >> 5) & 31);
			out.b = Expand5(v & 31);
			if (fmt == D3DFMT_A1R5G5B5)
			{
				out.a = ((v >> 15) & 1) ? 255 : 0;
			}
			break;
		}
		case D3DFMT_A4R4G4B4:
		case D3DFMT_X4R4G4B4:
		{
			unsigned v = (unsigned)p[0] | ((unsigned)p[1] << 8);
			out.a = (fmt == D3DFMT_A4R4G4B4) ? Expand4((v >> 12) & 15) : 255;
			out.r = Expand4((v >> 8) & 15);
			out.g = Expand4((v >> 4) & 15);
			out.b = Expand4(v & 15);
			break;
		}
		case D3DFMT_A8:
			out.a = p[0];
			out.r = out.g = out.b = 255;
			break;
		case D3DFMT_L8:
			out.r = out.g = out.b = p[0];
			break;
		case D3DFMT_A8L8:
			out.r = out.g = out.b = p[0];
			out.a = p[1];
			break;
		case D3DFMT_R3G3B2:
			out.r = (unsigned char)(((p[0] >> 5) & 7) * 36);
			out.g = (unsigned char)(((p[0] >> 2) & 7) * 36);
			out.b = (unsigned char)((p[0] & 3) * 85);
			break;
		default:
			break;
	}

	return out;
}

void EncodePixel(D3DFORMAT fmt, unsigned char* p, const RGBA& c)
{
	switch (fmt)
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_X8R8G8B8:
			p[0] = c.b;
			p[1] = c.g;
			p[2] = c.r;
			p[3] = (fmt == D3DFMT_A8R8G8B8) ? c.a : 255;
			break;
		case D3DFMT_R8G8B8:
			p[0] = c.b;
			p[1] = c.g;
			p[2] = c.r;
			break;
		case D3DFMT_R5G6B5:
		{
			unsigned v = ((c.r >> 3) << 11) | ((c.g >> 2) << 5) | (c.b >> 3);
			p[0] = (unsigned char)(v & 255);
			p[1] = (unsigned char)(v >> 8);
			break;
		}
		case D3DFMT_X1R5G5B5:
		case D3DFMT_A1R5G5B5:
		{
			unsigned a = (fmt == D3DFMT_A1R5G5B5) ? ((c.a >= 128) ? 1u : 0u) : 0u;
			unsigned v = (a << 15) | ((c.r >> 3) << 10) | ((c.g >> 3) << 5) | (c.b >> 3);
			p[0] = (unsigned char)(v & 255);
			p[1] = (unsigned char)(v >> 8);
			break;
		}
		case D3DFMT_A4R4G4B4:
		case D3DFMT_X4R4G4B4:
		{
			unsigned a = (fmt == D3DFMT_A4R4G4B4) ? (c.a >> 4) : 15u;
			unsigned v = (a << 12) | ((c.r >> 4) << 8) | ((c.g >> 4) << 4) | (c.b >> 4);
			p[0] = (unsigned char)(v & 255);
			p[1] = (unsigned char)(v >> 8);
			break;
		}
		case D3DFMT_A8:
			p[0] = c.a;
			break;
		case D3DFMT_L8:
			p[0] = (unsigned char)((c.r * 54 + c.g * 183 + c.b * 18) >> 8);
			break;
		case D3DFMT_A8L8:
			p[0] = (unsigned char)((c.r * 54 + c.g * 183 + c.b * 18) >> 8);
			p[1] = c.a;
			break;
		case D3DFMT_R3G3B2:
			p[0] = (unsigned char)(((c.r >> 5) << 5) | ((c.g >> 5) << 2) | (c.b >> 6));
			break;
		default:
			// Unreachable when IsBlitFormat() gates the caller.
			p[0] = c.r;
			p[1] = c.g;
			p[2] = c.b;
			p[3] = 255;
			break;
	}
}

// Average the src rectangle [x0,x1) x [y0,y1) (pixel units, clamped) into one RGBA.
RGBA AverageRect(
	D3DFORMAT fmt,
	const unsigned char* bits,
	LONG pitch,
	LONG left,
	LONG top,
	LONG right,
	LONG bottom)
{
	unsigned r = 0, g = 0, b = 0, a = 0, count = 0;
	if (left >= right)
	{
		left = right - 1;
	}
	if (top >= bottom)
	{
		top = bottom - 1;
	}
	for (LONG y = top; y < bottom; ++y)
	{
		const unsigned char* row = bits + (size_t)y * (size_t)pitch;
		for (LONG x = left; x < right; ++x)
		{
			RGBA c = DecodePixel(fmt, row + x * BytesPerPixel(fmt));
			r += c.r;
			g += c.g;
			b += c.b;
			a += c.a;
			++count;
		}
	}
	RGBA out;
	out.r = (unsigned char)(r / count);
	out.g = (unsigned char)(g / count);
	out.b = (unsigned char)(b / count);
	out.a = (unsigned char)(a / count);
	return out;
}

HRESULT BoxFilterSurfacePair(IDirect3DSurface8* dst, IDirect3DSurface8* src)
{
	D3DSURFACE_DESC sd;
	D3DSURFACE_DESC dd;
	src->GetDesc(&sd);
	dst->GetDesc(&dd);

	if (sd.Format != dd.Format || !IsBlitFormat(sd.Format))
	{
		return D3DXERR_INVALIDCALL;
	}

	D3DLOCKED_RECT sl;
	D3DLOCKED_RECT dl;
	if (FAILED(src->LockRect(&sl, nullptr, D3DLOCK_READONLY)))
	{
		return D3DXERR_INVALIDCALL;
	}
	if (FAILED(dst->LockRect(&dl, nullptr, 0)))
	{
		src->UnlockRect();
		return D3DXERR_INVALIDCALL;
	}

	const unsigned bpp = BytesPerPixel(sd.Format);
	for (unsigned y = 0; y < dd.Height; ++y)
	{
		unsigned char* drow = (unsigned char*)dl.pBits + (size_t)y * (size_t)dl.Pitch;
		LONG sy0 = (LONG)(y * 2);
		LONG sy1 = (LONG)((y * 2) + 2);
		if (sy1 > (LONG)sd.Height)
		{
			sy1 = (LONG)sd.Height;
		}
		for (unsigned x = 0; x < dd.Width; ++x)
		{
			LONG sx0 = (LONG)(x * 2);
			LONG sx1 = (LONG)((x * 2) + 2);
			if (sx1 > (LONG)sd.Width)
			{
				sx1 = (LONG)sd.Width;
			}
			RGBA c = AverageRect(sd.Format, (const unsigned char*)sl.pBits, sl.Pitch, sx0, sy0, sx1, sy1);
			EncodePixel(dd.Format, drow + x * bpp, c);
		}
	}

	dst->UnlockRect();
	src->UnlockRect();
	return S_OK;
}

// ------------------------------------------------------------------
// File decoding helpers (TGA / BMP / DDS -> RGBA or raw DXT blocks)
// ------------------------------------------------------------------

struct ImageData
{
	RGBA* pixels;			// level 0, width*height (or nullptr for raw DXT)
	unsigned width;
	unsigned height;
	unsigned mipCount;		// mips available in the file (>= 1)
	bool isDXT;				// raw compressed data in dxtData
	D3DFORMAT dxtFormat;	// DXT1/3/5 when isDXT
	unsigned char* dxtData;	// whole file mip chain, contiguous rows per level
	size_t dxtSize;
};

void FreeImage(ImageData& img)
{
	free(img.pixels);
	img.pixels = nullptr;
	free(img.dxtData);
	img.dxtData = nullptr;
}

// Box resample of an RGBA buffer to a new size.
RGBA* ResizeRGBA(const RGBA* src, unsigned sw, unsigned sh, unsigned dw, unsigned dh)
{
	RGBA* out = (RGBA*)malloc(sizeof(RGBA) * dw * dh);
	if (out == nullptr)
	{
		return nullptr;
	}
	for (unsigned y = 0; y < dh; ++y)
	{
		float fy0 = y * (float)sh / (float)dh;
		float fy1 = (y + 1) * (float)sh / (float)dh;
		LONG ty0 = (LONG)fy0;
		LONG ty1 = (LONG)ceilf(fy1);
		if (ty1 <= ty0)
		{
			ty1 = ty0 + 1;
		}
		if (ty0 < 0)
		{
			ty0 = 0;
		}
		if (ty1 > (LONG)sh)
		{
			ty1 = (LONG)sh;
		}
		for (unsigned x = 0; x < dw; ++x)
		{
			float fx0 = x * (float)sw / (float)dw;
			float fx1 = (x + 1) * (float)sw / (float)dw;
			LONG tx0 = (LONG)fx0;
			LONG tx1 = (LONG)ceilf(fx1);
			if (tx1 <= tx0)
			{
				tx1 = tx0 + 1;
			}
			if (tx0 < 0)
			{
				tx0 = 0;
			}
			if (tx1 > (LONG)sw)
			{
				tx1 = (LONG)sw;
			}
			unsigned r = 0, g = 0, b = 0, a = 0, count = 0;
			for (LONG yy = ty0; yy < ty1; ++yy)
			{
				const RGBA* row = src + (size_t)yy * sw;
				for (LONG xx = tx0; xx < tx1; ++xx)
				{
					r += row[xx].r;
					g += row[xx].g;
					b += row[xx].b;
					a += row[xx].a;
					++count;
				}
			}
			RGBA& o = out[(size_t)y * dw + x];
			o.r = (unsigned char)(r / count);
			o.g = (unsigned char)(g / count);
			o.b = (unsigned char)(b / count);
			o.a = (unsigned char)(a / count);
		}
	}
	return out;
}

bool LoadTGA(const unsigned char* d, size_t n, ImageData& img)
{
	if (n < 18)
	{
		return false;
	}
	unsigned idLen = d[0];
	unsigned cmapType = d[1];
	unsigned imgType = d[2];
	unsigned cmapFirst = d[3] | (d[4] << 8);
	unsigned cmapLen = d[5] | (d[6] << 8);
	unsigned cmapBits = d[7];
	unsigned w = d[12] | (d[13] << 8);
	unsigned h = d[14] | (d[15] << 8);
	unsigned bpp = d[16];
	unsigned desc = d[17];
	bool rle = false;
	bool cmap = false;

	switch (imgType)
	{
		case 1:
			cmap = true;
			break;
		case 2:
		case 3:
			break;
		case 9:
			cmap = true;
			rle = true;
			break;
		case 10:
			rle = true;
			break;
		case 11:
			rle = true;
			break;
		default:
			return false;
	}

	if (w == 0 || h == 0 || (bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32))
	{
		return false;
	}
	if (cmap && cmapType != 1)
	{
		return false;
	}

	size_t pos = 18 + idLen;

	// Palette
	unsigned char palette[256][4];
	if (cmap)
	{
		unsigned entryBytes = (cmapBits + 7) / 8;
		if (n < pos + (size_t)cmapLen * entryBytes || cmapLen > 256)
		{
			return false;
		}
		for (unsigned i = 0; i < cmapLen; ++i)
		{
			const unsigned char* e = d + pos + (size_t)i * entryBytes;
			unsigned char r, g, b, a = 255;
			if (cmapBits == 24)
			{
				b = e[0];
				g = e[1];
				r = e[2];
			}
			else if (cmapBits == 32)
			{
				b = e[0];
				g = e[1];
				r = e[2];
				a = e[3];
			}
			else if (cmapBits == 16 || cmapBits == 15)
			{
				unsigned v = e[0] | (e[1] << 8);
				r = Expand5((v >> 10) & 31);
				g = Expand5((v >> 5) & 31);
				b = Expand5(v & 31);
			}
			else
			{
				r = g = b = 0;
			}
			palette[i][0] = r;
			palette[i][1] = g;
			palette[i][2] = b;
			palette[i][3] = a;
		}
		pos += (size_t)cmapLen * entryBytes;
	}

	unsigned pxBytes = bpp / 8;
	size_t needed = pos + (size_t)w * h * pxBytes * 2;	// RLE can inflate ~2x worst case
	if (n < pos + (size_t)w * h * pxBytes)
	{
		return false;
	}

	RGBA* out = (RGBA*)malloc(sizeof(RGBA) * w * h);
	if (out == nullptr)
	{
		return false;
	}
	memset(out, 0, sizeof(RGBA) * w * h);

	unsigned x = 0, y = 0;
	bool topOrigin = (desc & 0x20) != 0;

	while (y < h && pos < n)
	{
		unsigned count = 1;
		const unsigned char* src = d + pos;
		if (rle)
		{
			if (pos + 1 + pxBytes > n)
			{
				break;
			}
			unsigned char packet = d[pos];
			++pos;
			count = (packet & 0x7F) + 1;
			if (packet & 0x80)
			{
				// Replicate packet
				RGBA c;
				if (cmap)
				{
					unsigned idx = d[pos];
					c.r = palette[idx][0];
					c.g = palette[idx][1];
					c.b = palette[idx][2];
					c.a = palette[idx][3];
				}
				else
				{
					c = DecodePixel(
						(bpp == 32) ? D3DFMT_A8R8G8B8 : (bpp == 24 ? D3DFMT_R8G8B8 : (bpp == 16 ? D3DFMT_X1R5G5B5 : D3DFMT_L8)),
						d + pos);
				}
				pos += pxBytes;
				for (unsigned i = 0; i < count && y < h; ++i)
				{
					unsigned dstY = topOrigin ? y : (h - 1 - y);
					out[(size_t)dstY * w + x] = c;
					if (++x >= w)
					{
						x = 0;
						++y;
					}
				}
				continue;
			}
			// Raw packet: fall through with count, reading pixels one by one below.
		}

		for (unsigned i = 0; i < count && y < h; ++i)
		{
			if (pos + pxBytes > n)
			{
				free(out);
				return false;
			}
			RGBA c;
			if (cmap)
			{
				unsigned idx = d[pos];
				c.r = palette[idx][0];
				c.g = palette[idx][1];
				c.b = palette[idx][2];
				c.a = palette[idx][3];
			}
			else
			{
				c = DecodePixel(
					(bpp == 32) ? D3DFMT_A8R8G8B8 : (bpp == 24 ? D3DFMT_R8G8B8 : (bpp == 16 ? D3DFMT_X1R5G5B5 : D3DFMT_L8)),
					d + pos);
			}
			pos += pxBytes;
			unsigned dstY = topOrigin ? y : (h - 1 - y);
			out[(size_t)dstY * w + x] = c;
			if (++x >= w)
			{
				x = 0;
				++y;
			}
		}
	}

	if (y < h)
	{
		free(out);
		return false;
	}

	// (needed is only a sanity hint; unused beyond overflow safety)
	(void)needed;

	img.pixels = out;
	img.width = w;
	img.height = h;
	img.mipCount = 1;
	img.isDXT = false;
	img.dxtFormat = D3DFMT_UNKNOWN;
	img.dxtData = nullptr;
	img.dxtSize = 0;
	return true;
}

bool LoadBMP(const unsigned char* d, size_t n, ImageData& img)
{
	if (n < 54 || d[0] != 'B' || d[1] != 'M')
	{
		return false;
	}
	unsigned dataOffset = d[10] | (d[11] << 8) | (d[12] << 16) | ((unsigned)d[13] << 24);
	unsigned headerSize = d[14] | (d[15] << 8) | (d[16] << 16) | ((unsigned)d[17] << 24);
	if (headerSize < 40)
	{
		return false;
	}
	LONG w = (LONG)(d[18] | (d[19] << 8) | (d[20] << 16) | ((unsigned)d[21] << 24));
	LONG hRaw = (LONG)(d[22] | (d[23] << 8) | (d[24] << 16) | ((unsigned)d[25] << 24));
	unsigned bpp = d[28] | (d[29] << 8);
	unsigned compression = d[30] | (d[31] << 8) | (d[32] << 16) | ((unsigned)d[33] << 24);
	if (w <= 0 || compression != 0 || (bpp != 8 && bpp != 24 && bpp != 32))
	{
		return false;
	}
	bool topDown = hRaw < 0;
	unsigned h = (unsigned)(topDown ? -hRaw : hRaw);

	// Palette for 8bpp
	unsigned char palette[256][4];
	if (bpp == 8)
	{
		unsigned palEntries = (dataOffset - 14 - headerSize) / 4;
		if (palEntries > 256)
		{
			palEntries = 256;
		}
		size_t palPos = 14 + headerSize;
		if (n < palPos + (size_t)palEntries * 4)
		{
			return false;
		}
		for (unsigned i = 0; i < palEntries; ++i)
		{
			palette[i][0] = d[palPos + (size_t)i * 4 + 2];	// R
			palette[i][1] = d[palPos + (size_t)i * 4 + 1];	// G
			palette[i][2] = d[palPos + (size_t)i * 4 + 0];	// B
			palette[i][3] = 255;
		}
	}

	unsigned rowBytes = ((unsigned)w * bpp / 8 + 3) & ~3u;
	if (n < (size_t)dataOffset + (size_t)rowBytes * h)
	{
		return false;
	}

	RGBA* out = (RGBA*)malloc(sizeof(RGBA) * w * h);
	if (out == nullptr)
	{
		return false;
	}

	for (unsigned y = 0; y < h; ++y)
	{
		unsigned srcY = topDown ? y : (h - 1 - y);
		const unsigned char* row = d + dataOffset + (size_t)srcY * rowBytes;
		RGBA* dst = out + (size_t)y * w;
		if (bpp == 24)
		{
			for (LONG x = 0; x < w; ++x)
			{
				dst[x].b = row[x * 3 + 0];
				dst[x].g = row[x * 3 + 1];
				dst[x].r = row[x * 3 + 2];
				dst[x].a = 255;
			}
		}
		else if (bpp == 32)
		{
			for (LONG x = 0; x < w; ++x)
			{
				dst[x].b = row[x * 4 + 0];
				dst[x].g = row[x * 4 + 1];
				dst[x].r = row[x * 4 + 2];
				dst[x].a = 255;
			}
		}
		else
		{
			for (LONG x = 0; x < w; ++x)
			{
				const unsigned char* e = palette[row[x]];
				dst[x].r = e[0];
				dst[x].g = e[1];
				dst[x].b = e[2];
				dst[x].a = e[3];
			}
		}
	}

	img.pixels = out;
	img.width = (unsigned)w;
	img.height = h;
	img.mipCount = 1;
	img.isDXT = false;
	img.dxtFormat = D3DFMT_UNKNOWN;
	img.dxtData = nullptr;
	img.dxtSize = 0;
	return true;
}

#pragma pack(push, 1)
struct DDS_PIXELFORMAT_SHIM
{
	unsigned dwSize;
	unsigned dwFlags;
	unsigned dwFourCC;
	unsigned dwRGBBitCount;
	unsigned dwRBitMask;
	unsigned dwGBitMask;
	unsigned dwBBitMask;
	unsigned dwABitMask;
};

struct DDS_HEADER_SHIM
{
	unsigned dwSize;
	unsigned dwFlags;
	unsigned dwHeight;
	unsigned dwWidth;
	unsigned dwPitchOrLinearSize;
	unsigned dwDepth;
	unsigned dwMipMapCount;
	unsigned dwReserved1[11];
	DDS_PIXELFORMAT_SHIM ddspf;
	unsigned dwCaps;
	unsigned dwCaps2;
	unsigned dwCaps3;
	unsigned dwCaps4;
	unsigned dwReserved2;
};
#pragma pack(pop)

bool LoadDDS(const unsigned char* d, size_t n, ImageData& img)
{
	if (n < 4 + sizeof(DDS_HEADER_SHIM))
	{
		return false;
	}
	if (d[0] != 'D' || d[1] != 'D' || d[2] != 'S' || d[3] != ' ')
	{
		return false;
	}
	const DDS_HEADER_SHIM* h = (const DDS_HEADER_SHIM*)(d + 4);
	if (h->dwSize < 124 || h->dwWidth == 0 || h->dwHeight == 0)
	{
		return false;
	}

	unsigned mipCount = (h->dwFlags & 0x20000) ? h->dwMipMapCount : 1;
	if (mipCount == 0)
	{
		mipCount = 1;
	}

	unsigned fourCC = h->ddspf.dwFourCC;
	unsigned flags = h->ddspf.dwFlags;

	// DXT compressed: keep raw blocks.
	if (flags & 0x4)
	{
		D3DFORMAT fmt = D3DFMT_UNKNOWN;
		if (fourCC == '1TXD')	// 'DXT1'
		{
			fmt = D3DFMT_DXT1;
		}
		else if (fourCC == '3TXD')
		{
			fmt = D3DFMT_DXT3;
		}
		else if (fourCC == '5TXD')
		{
			fmt = D3DFMT_DXT5;
		}
		if (fmt == D3DFMT_UNKNOWN)
		{
			return false;
		}

		unsigned blockSize = (fmt == D3DFMT_DXT1) ? 8 : 16;
		size_t total = 0;
		unsigned w = h->dwWidth, hh = h->dwHeight;
		for (unsigned m = 0; m < mipCount && w > 0 && hh > 0; ++m)
		{
			total += (size_t)((w + 3) / 4) * ((hh + 3) / 4) * blockSize;
			w = (w > 1) ? w / 2 : 1;
			hh = (hh > 1) ? hh / 2 : 1;
		}
		if (n < 4 + 124 + total)
		{
			return false;
		}

		unsigned char* data = (unsigned char*)malloc(total);
		if (data == nullptr)
		{
			return false;
		}
		memcpy(data, d + 4 + 124, total);

		img.pixels = nullptr;
		img.width = h->dwWidth;
		img.height = h->dwHeight;
		img.mipCount = mipCount;
		img.isDXT = true;
		img.dxtFormat = fmt;
		img.dxtData = data;
		img.dxtSize = total;
		return true;
	}

	// Uncompressed: decode level 0 to RGBA.
	unsigned bitCount = h->ddspf.dwRGBBitCount;
	if (!(flags & 0x40))
	{
		// luminance formats
		if (bitCount != 8 && bitCount != 16)
		{
			return false;
		}
	}

	size_t rowBytes = (size_t)h->dwWidth * (bitCount / 8);
	if (n < 4 + 124 + rowBytes * h->dwHeight)
	{
		return false;
	}
	const unsigned char* src = d + 4 + 124;

	RGBA* out = (RGBA*)malloc(sizeof(RGBA) * h->dwWidth * h->dwHeight);
	if (out == nullptr)
	{
		return false;
	}

	for (unsigned y = 0; y < h->dwHeight; ++y)
	{
		const unsigned char* row = src + y * rowBytes;
		RGBA* dst = out + (size_t)y * h->dwWidth;
		for (unsigned x = 0; x < h->dwWidth; ++x)
		{
			if (bitCount == 32)
			{
				unsigned v = *(const unsigned*)(row + x * 4);
				unsigned rm = h->ddspf.dwRBitMask, gm = h->ddspf.dwGBitMask, bm = h->ddspf.dwBBitMask, am = h->ddspf.dwABitMask;
				unsigned rshift = MaskShift(rm), gshift = MaskShift(gm), bshift = MaskShift(bm), ashift = MaskShift(am);
				unsigned rbits = MaskBits(rm), gbits = MaskBits(gm), bbits = MaskBits(bm), abits = MaskBits(am);
				unsigned rv = rbits ? ((v & rm) >> rshift) : 0;
				unsigned gv = gbits ? ((v & gm) >> gshift) : 0;
				unsigned bv = bbits ? ((v & bm) >> bshift) : 0;
				unsigned av = abits ? ((v & am) >> ashift) : 255u;
				dst[x].r = (unsigned char)((rv * 255 + (rbits / 2)) / rbits);
				dst[x].g = (unsigned char)((gv * 255 + (gbits / 2)) / gbits);
				dst[x].b = (unsigned char)((bv * 255 + (bbits / 2)) / bbits);
				dst[x].a = abits ? (unsigned char)((av * 255 + (abits / 2)) / abits) : 255;
			}
			else if (bitCount == 24)
			{
				dst[x].b = row[x * 3 + 0];
				dst[x].g = row[x * 3 + 1];
				dst[x].r = row[x * 3 + 2];
				dst[x].a = 255;
			}
			else if (bitCount == 16)
			{
				unsigned v = row[x * 2] | (row[x * 2 + 1] << 8);
				dst[x].r = Expand5((v >> 10) & 31);
				dst[x].g = Expand5((v >> 5) & 31);
				dst[x].b = Expand5(v & 31);
				dst[x].a = 255;
			}
			else
			{
				dst[x].r = dst[x].g = dst[x].b = row[x];
				dst[x].a = 255;
			}
		}
	}

	img.pixels = out;
	img.width = h->dwWidth;
	img.height = h->dwHeight;
	img.mipCount = mipCount;
	img.isDXT = false;
	img.dxtFormat = D3DFMT_UNKNOWN;
	img.dxtData = nullptr;
	img.dxtSize = 0;
	return true;
}

unsigned MipChainCount(unsigned w, unsigned h)
{
	unsigned count = 1;
	unsigned m = (w > h) ? w : h;
	while (m > 1)
	{
		m >>= 1;
		++count;
	}
	return count;
}

}	// namespace

// ------------------------------------------------------------------
// Matrix helpers
// ------------------------------------------------------------------

D3DXMATRIX* WINAPI D3DXMatrixMultiply(D3DXMATRIX* pOut, CONST D3DXMATRIX* pM1, CONST D3DXMATRIX* pM2)
{
	if (pOut == nullptr || pM1 == nullptr || pM2 == nullptr)
	{
		return nullptr;
	}
	D3DXMATRIX t;
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			float s = 0.0f;
			for (int k = 0; k < 4; ++k)
			{
				s += pM1->m[i][k] * pM2->m[k][j];
			}
			t.m[i][j] = s;
		}
	}
	*pOut = t;
	return pOut;
}

D3DXMATRIX* WINAPI D3DXMatrixTranspose(D3DXMATRIX* pOut, CONST D3DXMATRIX* pM)
{
	if (pOut == nullptr || pM == nullptr)
	{
		return nullptr;
	}
	D3DXMATRIX t;
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			t.m[i][j] = pM->m[j][i];
		}
	}
	*pOut = t;
	return pOut;
}

D3DXMATRIX* WINAPI D3DXMatrixInverse(D3DXMATRIX* pOut, FLOAT* pDeterminant, CONST D3DXMATRIX* pM)
{
	if (pOut == nullptr || pM == nullptr)
	{
		return nullptr;
	}

	// Gauss-Jordan elimination with partial pivoting on [M | I].
	float a[4][8];
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			a[i][j] = pM->m[i][j];
			a[i][4 + j] = (i == j) ? 1.0f : 0.0f;
		}
	}

	float det = 1.0f;
	for (int col = 0; col < 4; ++col)
	{
		int piv = col;
		for (int r = col + 1; r < 4; ++r)
		{
			if (fabs(a[r][col]) > fabs(a[piv][col]))
			{
				piv = r;
			}
		}
		if (fabs(a[piv][col]) < 1e-12f)
		{
			if (pDeterminant != nullptr)
			{
				*pDeterminant = 0.0f;
			}
			// Singular: D3DX leaves the result unspecified; identity keeps callers sane.
			for (int i = 0; i < 4; ++i)
			{
				for (int j = 0; j < 4; ++j)
				{
					pOut->m[i][j] = (i == j) ? 1.0f : 0.0f;
				}
			}
			return pOut;
		}
		if (piv != col)
		{
			for (int j = 0; j < 8; ++j)
			{
				float t = a[col][j];
				a[col][j] = a[piv][j];
				a[piv][j] = t;
			}
			det = -det;
		}
		float d = a[col][col];
		det *= d;
		for (int j = 0; j < 8; ++j)
		{
			a[col][j] /= d;
		}
		for (int r = 0; r < 4; ++r)
		{
			if (r == col)
			{
				continue;
			}
			float f = a[r][col];
			if (f != 0.0f)
			{
				for (int j = 0; j < 8; ++j)
				{
					a[r][j] -= f * a[col][j];
				}
			}
		}
	}

	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			pOut->m[i][j] = a[i][4 + j];
		}
	}
	if (pDeterminant != nullptr)
	{
		*pDeterminant = det;
	}
	return pOut;
}

D3DXMATRIX* WINAPI D3DXMatrixScaling(D3DXMATRIX* pOut, FLOAT sx, FLOAT sy, FLOAT sz)
{
	if (pOut == nullptr)
	{
		return nullptr;
	}
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			pOut->m[i][j] = (i == j) ? 1.0f : 0.0f;
		}
	}
	pOut->m[0][0] = sx;
	pOut->m[1][1] = sy;
	pOut->m[2][2] = sz;
	return pOut;
}

D3DXMATRIX* WINAPI D3DXMatrixTranslation(D3DXMATRIX* pOut, FLOAT x, FLOAT y, FLOAT z)
{
	if (pOut == nullptr)
	{
		return nullptr;
	}
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			pOut->m[i][j] = (i == j) ? 1.0f : 0.0f;
		}
	}
	pOut->m[3][0] = x;
	pOut->m[3][1] = y;
	pOut->m[3][2] = z;
	return pOut;
}

D3DXVECTOR4* WINAPI D3DXVec4Transform(D3DXVECTOR4* pOut, CONST D3DXVECTOR4* pV, CONST D3DXMATRIX* pM)
{
	if (pOut == nullptr || pV == nullptr || pM == nullptr)
	{
		return nullptr;
	}
	float x = pV->x * pM->m[0][0] + pV->y * pM->m[1][0] + pV->z * pM->m[2][0] + pV->w * pM->m[3][0];
	float y = pV->x * pM->m[0][1] + pV->y * pM->m[1][1] + pV->z * pM->m[2][1] + pV->w * pM->m[3][1];
	float z = pV->x * pM->m[0][2] + pV->y * pM->m[1][2] + pV->z * pM->m[2][2] + pV->w * pM->m[3][2];
	float w = pV->x * pM->m[0][3] + pV->y * pM->m[1][3] + pV->z * pM->m[2][3] + pV->w * pM->m[3][3];
	pOut->x = x;
	pOut->y = y;
	pOut->z = z;
	pOut->w = w;
	return pOut;
}

// ------------------------------------------------------------------
// Texture creation
// ------------------------------------------------------------------

HRESULT WINAPI D3DXCreateTexture(
	LPDIRECT3DDEVICE8 pDevice,
	UINT Width,
	UINT Height,
	UINT MipLevels,
	DWORD Usage,
	D3DFORMAT Format,
	D3DPOOL Pool,
	LPDIRECT3DTEXTURE8* ppTexture)
{
	if (pDevice == nullptr || ppTexture == nullptr)
	{
		return D3DERR_INVALIDCALL;
	}
	*ppTexture = nullptr;

	if (MipLevels == (UINT)D3DX_DEFAULT)
	{
		MipLevels = 0;	// full chain
	}
	if (Width == (UINT)D3DX_DEFAULT || Height == (UINT)D3DX_DEFAULT)
	{
		D3DCAPS8 caps;
		if (FAILED(pDevice->GetDeviceCaps(&caps)))
		{
			return D3DERR_INVALIDCALL;
		}
		if (Width == (UINT)D3DX_DEFAULT)
		{
			Width = caps.MaxTextureWidth;
		}
		if (Height == (UINT)D3DX_DEFAULT)
		{
			Height = caps.MaxTextureHeight;
		}
	}

	return pDevice->CreateTexture(Width, Height, MipLevels, Usage, Format, Pool, ppTexture);
}

HRESULT WINAPI D3DXCreateCubeTexture(
	LPDIRECT3DDEVICE8 pDevice,
	UINT Size,
	UINT MipLevels,
	DWORD Usage,
	D3DFORMAT Format,
	D3DPOOL Pool,
	LPDIRECT3DCUBETEXTURE8* ppCubeTexture)
{
	if (pDevice == nullptr || ppCubeTexture == nullptr)
	{
		return D3DERR_INVALIDCALL;
	}
	*ppCubeTexture = nullptr;

	if (MipLevels == (UINT)D3DX_DEFAULT)
	{
		MipLevels = 0;
	}
	if (Size == (UINT)D3DX_DEFAULT)
	{
		D3DCAPS8 caps;
		if (FAILED(pDevice->GetDeviceCaps(&caps)))
		{
			return D3DERR_INVALIDCALL;
		}
		Size = caps.MaxTextureWidth;
	}

	return pDevice->CreateCubeTexture(Size, MipLevels, Usage, Format, Pool, ppCubeTexture);
}

HRESULT WINAPI D3DXCreateVolumeTexture(
	LPDIRECT3DDEVICE8 pDevice,
	UINT Width,
	UINT Height,
	UINT Depth,
	UINT MipLevels,
	DWORD Usage,
	D3DFORMAT Format,
	D3DPOOL Pool,
	LPDIRECT3DVOLUMETEXTURE8* ppVolumeTexture)
{
	if (pDevice == nullptr || ppVolumeTexture == nullptr)
	{
		return D3DERR_INVALIDCALL;
	}
	*ppVolumeTexture = nullptr;

	if (MipLevels == (UINT)D3DX_DEFAULT)
	{
		MipLevels = 0;
	}

	return pDevice->CreateVolumeTexture(Width, Height, Depth, MipLevels, Usage, Format, Pool, ppVolumeTexture);
}

// ------------------------------------------------------------------
// Surface blitting
// ------------------------------------------------------------------

HRESULT WINAPI D3DXLoadSurfaceFromSurface(
	LPDIRECT3DSURFACE8 pDestSurface,
	CONST PALETTEENTRY* pDestPalette,
	CONST RECT* pDestRect,
	LPDIRECT3DSURFACE8 pSrcSurface,
	CONST PALETTEENTRY* pSrcPalette,
	CONST RECT* pSrcRect,
	DWORD Filter,
	D3DCOLOR ColorKey)
{
	(void)pDestPalette;
	(void)pSrcPalette;
	(void)Filter;

	if (pDestSurface == nullptr || pSrcSurface == nullptr)
	{
		return D3DERR_INVALIDCALL;
	}

	D3DSURFACE_DESC dd;
	D3DSURFACE_DESC sd;
	pDestSurface->GetDesc(&dd);
	pSrcSurface->GetDesc(&sd);

	RECT dr;
	dr.left = 0;
	dr.top = 0;
	dr.right = (LONG)dd.Width;
	dr.bottom = (LONG)dd.Height;
	if (pDestRect != nullptr)
	{
		dr = *pDestRect;
	}
	RECT sr;
	sr.left = 0;
	sr.top = 0;
	sr.right = (LONG)sd.Width;
	sr.bottom = (LONG)sd.Height;
	if (pSrcRect != nullptr)
	{
		sr = *pSrcRect;
	}

	LONG sw = sr.right - sr.left;
	LONG sh = sr.bottom - sr.top;
	LONG dw = dr.right - dr.left;
	LONG dh = dr.bottom - dr.top;
	if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
	{
		return D3DERR_INVALIDCALL;
	}

	// Fast path: same format, same size -> driver CopyRects.
	if (dd.Format == sd.Format && dw == sw && dh == sh)
	{
		IDirect3DDevice8* dev = nullptr;
		if (FAILED(pSrcSurface->GetDevice(&dev)))
		{
			return D3DXERR_INVALIDCALL;
		}
		POINT dstPoint;
		dstPoint.x = dr.left;
		dstPoint.y = dr.top;
		RECT clipped = sr;
		HRESULT hr = dev->CopyRects(pSrcSurface, &clipped, 1, pDestSurface, &dstPoint);
		dev->Release();
		return hr;
	}

	if (!IsBlitFormat(sd.Format) || !IsBlitFormat(dd.Format))
	{
		return D3DXERR_INVALIDCALL;
	}

	// Software convert/scale.
	D3DLOCKED_RECT sl;
	D3DLOCKED_RECT dl;
	if (FAILED(pSrcSurface->LockRect(&sl, nullptr, D3DLOCK_READONLY)))
	{
		return D3DXERR_INVALIDCALL;
	}
	if (FAILED(pDestSurface->LockRect(&dl, nullptr, 0)))
	{
		pSrcSurface->UnlockRect();
		return D3DXERR_INVALIDCALL;
	}

	const unsigned srcBpp = BytesPerPixel(sd.Format);
	const unsigned dstBpp = BytesPerPixel(dd.Format);
	const bool keying = (ColorKey != 0) && HasAlphaChannel(dd.Format);
	const unsigned char keyR = (unsigned char)((ColorKey >> 16) & 255);
	const unsigned char keyG = (unsigned char)((ColorKey >> 8) & 255);
	const unsigned char keyB = (unsigned char)(ColorKey & 255);

	for (LONG y = 0; y < dh; ++y)
	{
		float fy0 = sr.top + y * (float)sh / (float)dh;
		float fy1 = sr.top + (y + 1) * (float)sh / (float)dh;
		LONG ty0 = (LONG)fy0;
		LONG ty1 = (LONG)ceilf(fy1);
		if (ty1 <= ty0)
		{
			ty1 = ty0 + 1;
		}
		if (ty0 < sr.top)
		{
			ty0 = sr.top;
		}
		if (ty1 > sr.bottom)
		{
			ty1 = sr.bottom;
		}

		unsigned char* drow = (unsigned char*)dl.pBits + (size_t)y * (size_t)dl.Pitch;
		for (LONG x = 0; x < dw; ++x)
		{
			float fx0 = sr.left + x * (float)sw / (float)dw;
			float fx1 = sr.left + (x + 1) * (float)sw / (float)dw;
			LONG tx0 = (LONG)fx0;
			LONG tx1 = (LONG)ceilf(fx1);
			if (tx1 <= tx0)
			{
				tx1 = tx0 + 1;
			}
			if (tx0 < sr.left)
			{
				tx0 = sr.left;
			}
			if (tx1 > sr.right)
			{
				tx1 = sr.right;
			}

			RGBA c = AverageRect(sd.Format, (const unsigned char*)sl.pBits, sl.Pitch, tx0, ty0, tx1, ty1);
			if (keying && c.r == keyR && c.g == keyG && c.b == keyB)
			{
				c.a = 0;
			}
			EncodePixel(dd.Format, drow + x * dstBpp, c);
		}
	}

	pDestSurface->UnlockRect();
	pSrcSurface->UnlockRect();
	return S_OK;
}

// ------------------------------------------------------------------
// Mipmap filtering
// ------------------------------------------------------------------

HRESULT WINAPI D3DXFilterTexture(
	LPDIRECT3DBASETEXTURE8 pBaseTexture,
	CONST PALETTEENTRY* pPalette,
	UINT SrcLevel,
	DWORD MipFilter)
{
	(void)pPalette;
	if (pBaseTexture == nullptr || pBaseTexture->GetLevelCount() == 0 || SrcLevel >= pBaseTexture->GetLevelCount())
	{
		return D3DERR_INVALIDCALL;
	}
	if (MipFilter == (DWORD)D3DX_DEFAULT)
	{
		MipFilter = D3DX_FILTER_BOX;
	}

	D3DRESOURCETYPE type = pBaseTexture->GetType();

	if (type == D3DRTYPE_TEXTURE)
	{
		IDirect3DTexture8* tex = static_cast<IDirect3DTexture8*>(pBaseTexture);
		for (UINT lv = SrcLevel + 1; lv < tex->GetLevelCount(); ++lv)
		{
			IDirect3DSurface8* src = nullptr;
			IDirect3DSurface8* dst = nullptr;
			if (FAILED(tex->GetSurfaceLevel(lv - 1, &src)) || FAILED(tex->GetSurfaceLevel(lv, &dst)))
			{
				if (src != nullptr)
				{
					src->Release();
				}
				return D3DXERR_INVALIDCALL;
			}
			HRESULT hr = BoxFilterSurfacePair(dst, src);
			src->Release();
			dst->Release();
			if (FAILED(hr))
			{
				return hr;
			}
		}
		return S_OK;
	}

	if (type == D3DRTYPE_CUBETEXTURE)
	{
		IDirect3DCubeTexture8* tex = static_cast<IDirect3DCubeTexture8*>(pBaseTexture);
		for (UINT face = 0; face < 6; ++face)
		{
			for (UINT lv = SrcLevel + 1; lv < tex->GetLevelCount(); ++lv)
			{
				IDirect3DSurface8* src = nullptr;
				IDirect3DSurface8* dst = nullptr;
				if (FAILED(tex->GetCubeMapSurface((D3DCUBEMAP_FACES)face, lv - 1, &src)) ||
					FAILED(tex->GetCubeMapSurface((D3DCUBEMAP_FACES)face, lv, &dst)))
				{
					if (src != nullptr)
					{
						src->Release();
					}
					return D3DXERR_INVALIDCALL;
				}
				HRESULT hr = BoxFilterSurfacePair(dst, src);
				src->Release();
				dst->Release();
				if (FAILED(hr))
				{
					return hr;
				}
			}
		}
		return S_OK;
	}

	// Volume textures: not needed by the game.
	return D3DXERR_INVALIDCALL;
}

// ------------------------------------------------------------------
// Texture from file
// ------------------------------------------------------------------

HRESULT WINAPI D3DXCreateTextureFromFileExA(
	LPDIRECT3DDEVICE8 pDevice,
	LPCSTR pSrcFile,
	UINT Width,
	UINT Height,
	UINT MipLevels,
	DWORD Usage,
	D3DFORMAT Format,
	D3DPOOL Pool,
	DWORD Filter,
	DWORD MipFilter,
	D3DCOLOR ColorKey,
	D3DXIMAGE_INFO* pSrcInfo,
	PALETTEENTRY* pPalette,
	LPDIRECT3DTEXTURE8* ppTexture)
{
	(void)Usage;
	(void)Filter;
	(void)MipFilter;
	(void)pPalette;

	if (pDevice == nullptr || pSrcFile == nullptr || ppTexture == nullptr)
	{
		return D3DERR_INVALIDCALL;
	}
	*ppTexture = nullptr;

	FILE* f = fopen(pSrcFile, "rb");
	if (f == nullptr)
	{
		return D3DXERR_INVALIDCALL;
	}
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (size <= 0)
	{
		fclose(f);
		return D3DXERR_INVALIDCALL;
	}
	unsigned char* data = (unsigned char*)malloc((size_t)size);
	if (data == nullptr)
	{
		fclose(f);
		return D3DXERR_INVALIDCALL;
	}
	if (fread(data, 1, (size_t)size, f) != (size_t)size)
	{
		free(data);
		fclose(f);
		return D3DXERR_INVALIDCALL;
	}
	fclose(f);

	ImageData img;
	memset(&img, 0, sizeof(img));

	D3DXIMAGE_FILEFORMAT fileFormat;
	if (size > 4 && data[0] == 'D' && data[1] == 'D' && data[2] == 'S' && data[3] == ' ')
	{
		fileFormat = D3DXIFF_DDS;
		if (!LoadDDS(data, (size_t)size, img))
		{
			free(data);
			FreeImage(img);
			return D3DXERR_INVALIDCALL;
		}
	}
	else if (size > 14 && data[0] == 'B' && data[1] == 'M')
	{
		fileFormat = D3DXIFF_BMP;
		if (!LoadBMP(data, (size_t)size, img))
		{
			free(data);
			FreeImage(img);
			return D3DXERR_INVALIDCALL;
		}
	}
	else
	{
		fileFormat = D3DXIFF_TGA;
		if (!LoadTGA(data, (size_t)size, img))
		{
			free(data);
			FreeImage(img);
			return D3DXERR_INVALIDCALL;
		}
	}
	free(data);
	data = nullptr;

	unsigned fileW = img.width;
	unsigned fileH = img.height;

	// Honor requested size (D3DX scales the source image when required).
	if ((Width != (UINT)D3DX_DEFAULT && Width != img.width) || (Height != (UINT)D3DX_DEFAULT && Height != img.height))
	{
		UINT tw = (Width != (UINT)D3DX_DEFAULT) ? Width : img.width;
		UINT th = (Height != (UINT)D3DX_DEFAULT) ? Height : img.height;
		if (img.isDXT)
		{
			// Can't resample compressed data; refuse the resize.
			FreeImage(img);
			return D3DXERR_INVALIDCALL;
		}
		RGBA* resized = ResizeRGBA(img.pixels, img.width, img.height, tw, th);
		if (resized == nullptr)
		{
			FreeImage(img);
			return D3DXERR_INVALIDCALL;
		}
		free(img.pixels);
		img.pixels = resized;
		img.width = tw;
		img.height = th;
	}

	// Apply color key.
	if (ColorKey != 0 && img.pixels != nullptr)
	{
		unsigned char kr = (unsigned char)((ColorKey >> 16) & 255);
		unsigned char kg = (unsigned char)((ColorKey >> 8) & 255);
		unsigned char kb = (unsigned char)(ColorKey & 255);
		size_t count = (size_t)img.width * img.height;
		for (size_t i = 0; i < count; ++i)
		{
			if (img.pixels[i].r == kr && img.pixels[i].g == kg && img.pixels[i].b == kb)
			{
				img.pixels[i].a = 0;
			}
		}
	}

	// Choose the texture format.
	D3DFORMAT texFmt = Format;
	if (texFmt == D3DFMT_UNKNOWN)
	{
		if (img.isDXT)
		{
			texFmt = img.dxtFormat;
		}
		else
		{
			texFmt = D3DFMT_A8R8G8B8;
		}
	}

	// Mip level count.
	UINT mips;
	if (MipLevels == (UINT)D3DX_DEFAULT || MipLevels == 0)
	{
		mips = MipChainCount(img.width, img.height);
	}
	else
	{
		mips = MipLevels;
	}
	if (img.isDXT && mips > img.mipCount)
	{
		mips = img.mipCount;	// can't filter compressed data
	}

	HRESULT hr = pDevice->CreateTexture(img.width, img.height, mips, 0, texFmt, Pool, ppTexture);
	if (FAILED(hr) || *ppTexture == nullptr)
	{
		FreeImage(img);
		return (FAILED(hr)) ? hr : D3DXERR_INVALIDCALL;
	}

	if (img.isDXT)
	{
		// Upload the raw block data level by level.
		unsigned blockSize = (texFmt == D3DFMT_DXT1) ? 8 : 16;
		unsigned w = img.width;
		unsigned h = img.height;
		size_t offset = 0;
		for (UINT lv = 0; lv < mips && w > 0 && h > 0; ++lv)
		{
			size_t rowBytes = (size_t)((w + 3) / 4) * blockSize;
			size_t levelBytes = rowBytes * ((h + 3) / 4);
			if (offset + levelBytes > img.dxtSize)
			{
				break;
			}
			D3DLOCKED_RECT lr;
			if (SUCCEEDED((*ppTexture)->LockRect(lv, &lr, nullptr, 0)))
			{
				const unsigned char* srcRow = img.dxtData + offset;
				for (unsigned y = 0; y < (h + 3) / 4; ++y)
				{
					memcpy((unsigned char*)lr.pBits + (size_t)y * (size_t)lr.Pitch, srcRow + y * rowBytes, rowBytes);
				}
				(*ppTexture)->UnlockRect(lv);
			}
			offset += levelBytes;
			w = (w > 1) ? w / 2 : 1;
			h = (h > 1) ? h / 2 : 1;
		}
	}
	else
	{
		// Upload level 0 and filter the rest of the chain.
		D3DLOCKED_RECT lr;
		if (SUCCEEDED((*ppTexture)->LockRect(0, &lr, nullptr, 0)))
		{
			unsigned texBpp = BytesPerPixel(texFmt);
			for (unsigned y = 0; y < img.height; ++y)
			{
				unsigned char* drow = (unsigned char*)lr.pBits + (size_t)y * (size_t)lr.Pitch;
				const RGBA* srow = img.pixels + (size_t)y * img.width;
				for (unsigned x = 0; x < img.width; ++x)
				{
					EncodePixel(texFmt, drow + x * texBpp, srow[x]);
				}
			}
			(*ppTexture)->UnlockRect(0);
		}

		if (mips > 1)
		{
			D3DXFilterTexture(*ppTexture, nullptr, 0, D3DX_FILTER_BOX);
		}
	}

	if (pSrcInfo != nullptr)
	{
		pSrcInfo->Width = fileW;
		pSrcInfo->Height = fileH;
		pSrcInfo->Depth = 1;
		pSrcInfo->MipLevels = mips;
		pSrcInfo->Format = texFmt;
		pSrcInfo->ResourceType = D3DRTYPE_TEXTURE;
		pSrcInfo->ImageFileFormat = fileFormat;
	}

	FreeImage(img);
	return S_OK;
}
