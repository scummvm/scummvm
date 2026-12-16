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

// CMovement (vtable 51097C, 172 bytes): the movement and one CDxTexture per phase
class CMovement : public Movement {
public:
	// +152: CObArray of CDxTexture (+156 data, +160 count)
	Common::Array<CDxTexture *> _textures;

	CMovement();                            // CMovement_ctorDefault (4757D0)
	~CMovement() override;                  // CMovement_dtor (475D20)

	// CMovement_ctorCopy (475830): a copy of a wrapped movement shares the textures of the source
	static CMovement *copyOf(CMovement *src, AniObject *ani);
	// CMovement_ctorFromMovement (475AB0): the copy of a plain movement with own pixels and textures
	static CMovement *fromMovement(Movement *src, AniObject *ani);

	void draw(bool flipFlag, int angle, double scale, int mode) override; // CMovement_vf12 (475DA0)
	void freeTextures();                    // CMovement_freeTextures (475E00)
	void makeTextures();                    // CMovement_makeTextures (475E60)

private:
	CMovement(Movement *src, AniObject *ani);
};

// CStatics (vtable 5109C4, 176 bytes): the statics and its CDxTexture
class CStatics : public Statics {
public:
	CDxTexture *_dxTexture;                 // +168

	CStatics();                             // CStatics_ctorDefault (476100)
	~CStatics() override;

	// CStatics_ctorCopy (476140)
	static CStatics *copyOf(Statics *src);
	// CStatics_ctorCopyMakeTexture (4761C0): the copy of a plain statics with own pixels and texture
	static CStatics *fromStatics(Statics *src);

	void render(int x, int y, int style, int angle) override; // CStatics_vf7 (476290)
	void freeTexture();                     // CStatics_freeTexture (4762D0)
	void makeTexture();                     // CStatics_makeTexture (4762F0)

private:
	explicit CStatics(Statics *src);
};

// Direct3D helpers of the exe (render.cpp); the texture is the one of the software Direct3D
// (gfx_createTextureFromRepoFile 4A11F0): the file of the repository as a texture
bool gfxCreateTextureFromRepoFile(const Common::String &name, Lostpilots::DxTexturePtr &texture);
// gfx_copyTextureLevelToSurface (4A1330): the copy of a level in system memory
bool gfxCopyTextureLevelToSurface(const Lostpilots::DxTexture &texture, int level, Lostpilots::DxTexturePtr &surface);
// gfx_scaleSurfaceAlpha (4A1410): the alpha of the copy times alpha into the level of the texture
bool gfxScaleSurfaceAlpha(const Lostpilots::DxTexture *surface, float alpha, int level, Lostpilots::DxTexture *texture);

// AniObject_wrapMovements (4A16B0): the statics and movements of a repository animation become
// CStatics and CMovement
void wrapMovements(AniObject *ani);
// AniObject_copyWrappedMovements (4A1830): the copy of a wrapped animation gets copies of them
void copyWrappedMovements(AniObject *src, AniObject *dest);
// AniObject_releaseWrappedMovements (4A1990): the textures go (make = 0) or come back
void releaseWrappedMovements(AniObject *ani, int make);

// Repository_createAniObject (4A1DD0): noWrap is the third argument
AniObject *repositoryCreateAniObject(Lostpilots::CRepository *repo, int id, int noWrap);
// Repository_unloadAniObject (4A1EA0)
int repositoryUnloadAniObject(Lostpilots::CRepository *repo, int id, int noWrap);
// Repository_releaseWrappedMovements (4A2280)
void repositoryReleaseWrappedMovements(Lostpilots::CRepository *repo, int make);

} // End of namespace Vladimir

} // End of namespace NGI

#endif
