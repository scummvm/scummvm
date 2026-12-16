/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef NGI_VLADIMIR_REPOSITORY_H
#define NGI_VLADIMIR_REPOSITORY_H

#include "common/array.h"
#include "common/str.h"
#include "graphics/pixelformat.h"

#include "ngi/statics.h"
#include "ngi/aw/lostpilots/render.h"

// The repository wrappers of vladimir.exe: the animations of a repository draw through
// Direct3D textures (CDxTexture), made by CMovement and CStatics

namespace NGI {

namespace Lostpilots {

class CRepository;

}

namespace Vladimir {

// CDxTexture (vtable 5101D4, 48 bytes): a Direct3D texture of the size of a power of two with the
// part that holds the picture; the copies share the texture of the device (AddRef)
class CDxTexture {
public:
	float _offsetX;                         // +4
	float _offsetY;                         // +8
	float _width;                           // +12
	float _height;                          // +16
	float _u0;                              // +20
	float _v0;                              // +24
	float _u1;                              // +28
	float _v1;                              // +32
	Lostpilots::DxTexturePtr _texture;      // +36
	int _textureWidth;                      // +40
	int _textureHeight;                     // +44

	CDxTexture(const CDxTexture &src);      // CDxTexture_copyCtor (466210)
	explicit CDxTexture(Texture *texture);  // CDxTexture_ctorFromTexture (466230)
	~CDxTexture();                          // CDxTexture_dtor (466250)

	void reset();                           // CDxTexture_reset (466470)
	bool create(Texture *texture);          // CDxTexture_create (466500)
	// CDxTexture draw (466260): the quad at the point, half a pixel larger on every side
	void draw(int x, int y) const;

private:
	void assign(const CDxTexture &src);     // CDxTexture_assign (4664A0)
	CDxTexture &operator=(const CDxTexture &) = delete;
};

// Direct3D helpers of the exe (render.cpp); the texture is the one of the software Direct3D
// (gfx_createTextureFromRepoFile 4A11F0): the file of the repository as a texture
bool gfxCreateTextureFromRepoFile(const Common::String &name, Lostpilots::DxTexturePtr &texture);
// gfx_copyTextureLevelToSurface (4A1330): the copy of a level in system memory
bool gfxCopyTextureLevelToSurface(const Lostpilots::DxTexture &texture, int level, Lostpilots::DxTexturePtr &surface);
// gfx_scaleSurfaceAlpha (4A1410): the alpha of the copy times alpha into the level of the texture
bool gfxScaleSurfaceAlpha(const Lostpilots::DxTexture *surface, float alpha, int level, Lostpilots::DxTexture *texture);

} // End of namespace Vladimir

} // End of namespace NGI

#endif
