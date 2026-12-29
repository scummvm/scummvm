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
#ifndef DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DXTRA_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/rect.h"

#include "director/w3d/w3d.h"
#include "director/w3d/w3drenderer.h"
#include "director/castmember/castmember.h"

namespace Director {

class XtraCastMember;

namespace Shockwave3DXtra {

// The values of the "state" property
enum State {
	kStateError = -1,
	kStateUnloaded = 0,
	kStateLoaded = 4
};

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);

} // End of namespace Shockwave3DXtra

// "Shockwave 3D" Asset Xtra cast member (D8.5+)
class Shockwave3DXtraCastMember : public CastMember {
public:
	Shockwave3DXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	Shockwave3DXtraCastMember(Cast *cast, uint16 castId, Shockwave3DXtraCastMember &source);
	~Shockwave3DXtraCastMember();

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new Shockwave3DXtraCastMember(cast, castId, *this)); }

	// A text member has one in its 3D mode, returns nullptr if there is none
	static Shockwave3DXtraCastMember *from(CastMember *member);

	void load() override;
	// Undoes all changes except the ones of the properties of the member,
	// objects of the old world stay valid
	void resetWorld();
	// Adds a W3D file to the world, or replaces the world
	void loadFile(const Common::String &fileName, bool isReplaced, bool hasUniqueNames);
	// Sets the properties to what the world had when it was saved
	void revertToWorldDefaults();

	// shortcut: worlds are drawn again on every update of the stage, although
	// they may be the same. Track the changes if a movie gets too slow.
	bool isModified() override { return true; }
	bool isDirectToStage() override { return _props["directToStage"].asInt() != 0; }
	Common::Point getRegistrationOffset() override { return _regPoint; }
	Common::Point getRegistrationOffset(int16 width, int16 height) override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	// What the first camera of the world shows, in the size of the member
	Graphics::Surface *getRGBImage() override;
	// Draws what the camera sees
	void renderToTexture(const W3DView &view, W3DTexture &texture);

	// The ones which are saved with the member
	static bool isWorldProp(const Common::String &propName);
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	Datum getField(int field) override;
	Symbol getMethod(const Common::String &methodName) override;
	bool hasSpriteProp(const Common::String &propName) override;
	Datum getSpriteProp(int spriteId, const Common::String &propName) override;
	void setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) override;
	Symbol getSpriteMethod(const Common::String &methodName) override;
	void runEvents() override;
	void startSprite(Channel *channel) override;

	// The cameras which a sprite shows
	typedef Common::Array<W3DView> CameraList;
	CameraList getCameras(const Channel &channel) const;
	CameraList getDefaultCameras() const;
	// It and the ones drawn over it
	static CameraList getCameras(W3DView view);
	// An empty view for none
	static void setFirstCamera(Channel &channel, const W3DView &view);
	static Datum makeCamera(const W3DView &view);
	// Also cameras of other members. Reports an error, and returns an empty view, if it is no camera
	static W3DView toCamera(const Datum &value);

	Common::String formatInfo() override;

	// Shared with the Lingo objects which refer to its contents
	Common::SharedPtr<W3DWorld> _world;
	Shockwave3DXtra::State _state = Shockwave3DXtra::kStateUnloaded;

private:
	Graphics::Surface *render(const CameraList &cameras, int width, int height, bool isScaled, bool isAntiAliased = false);
	Graphics::Surface *renderTransparent(const CameraList &cameras, Graphics::ManagedSurface &mask, bool isAntiAliased);
	bool prepareRenderer(const CameraList &cameras);
	bool loadWorld(const Common::Array<byte> &data);
	void setDefaultProps();
	bool readProps(const Common::Array<byte> &data);
	void readWorldProps();
	void applyProps();
	void applyProp(const Common::String &name);
	void applyShaderProp(const Common::String &name);
	void applyDirectionalPreset();
	static void setCameraBackColor(W3DNode &camera, const Datum &color);
	W3DNode *getOwnLight(const char *name, const char *type);
	void setLightColor(const W3DNode &node, const Datum &color);

	typedef Common::HashMap<Common::String, Datum> PropMap;
	PropMap _props;
	PropMap _worldProps;			// See revertToWorldDefaults()
	Common::String _worldTexture;
	uint32 _streamSize = 0;
	Common::HashMap<Common::String, Datum, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _spriteProps;

	Common::Point _regPoint;
	Common::ScopedPtr<W3DRenderer> _renderer;	// Once it is used
};

} // End of namespace Director

#endif
