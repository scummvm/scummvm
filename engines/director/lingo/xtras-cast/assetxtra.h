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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_ASSETXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_ASSETXTRA_H

#include "director/castmember/xtra.h"

namespace Director {

class AssetXtraCastMember;

namespace AssetXtra {

struct ShapeView;

enum PropType {
	kPropEnd,
	kPropInt,
	kPropBool,
	kPropFloat,
	kPropSymbol,	// Limits and value are indexes of the choices
	kPropString,
	kPropPoint,
	kPropRect,
	kPropColor,		// The value is 0xRRGGBB
	kPropList,
	kPropPropList,
	kPropAny,
	kPropAnySymbol,
	kPropAnyString,	// Saved with its type
	kPropVoid
};

// shortcut: larger pictures stay empty, raise it when a movie has one
const uint kMaxPixels = 64 * 1024 * 1024;

enum PropFlags {
	kReadOnly = 1 << 0,
	kNotSaved = 1 << 1,
	kHidden = 1 << 2,		// Only in the file
	kNoClip = 1 << 3,		// Values out of range are errors
	kOfSprite = 1 << 4,		// Each sprite has a value of its own
	kSince9 = 1 << 5,
	kSince9Later = 1 << 6,	// The first files of Director 9 do not have it
	kOfComponent = 1 << 7,	// Only of #flashComponent
	kNeedsPlayer = 1 << 8	// An error without it
};

// The properties which a sprite has got of its own
struct AssetSpriteState : public XtraSpriteState {
	DatumHash props;
};

struct PropInfo {
	const char *name;
	PropType type;
	int flags;
	int value;
	int minimum;
	int maximum;
	const char *const *choices;
};

typedef void (*MethodFunc)(int nargs);

struct MethodInfo {
	const char *name;
	MethodFunc func;
	int minArgs;
	int maxArgs;
	bool isOfSprite;
};

struct AssetInfo {
	const char *symbol;
	const PropInfo *props;		// In the order of the file
	const MethodInfo *methods;
	int width;
	int height;
	const char *missing;
	AssetXtraCastMember *(*create)(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset);
};

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);

Datum *findVertexPart(Datum &vertex, const char *part);	// Or null
bool isNewCurve(Datum &vertex);
bool isPair(const Datum &value);

} // End of namespace AssetXtra

// Cast members of the Asset Xtras for Flash, vector shapes, animated GIF,
// Shockwave Audio, RealMedia, Windows Media and DVD: their properties. The content is in classes of their own.
class AssetXtraCastMember : public XtraCastMember {
public:
	AssetXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source, const AssetXtra::AssetInfo *asset);
	AssetXtraCastMember(Cast *cast, uint16 castId, AssetXtraCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new AssetXtraCastMember(cast, castId, *this)); }

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool hasSpriteProp(const Common::String &propName) override;
	Datum getSpriteProp(int spriteId, const Common::String &propName) override;
	void setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) override;
	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;
	Symbol getMethod(const Common::String &methodName) override;
	Symbol getSpriteMethod(const Common::String &methodName) override;

	Common::Point getRegistrationOffset() override;
	Common::Point getRegistrationOffset(int16 currentWidth, int16 currentHeight) override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	bool canWriteCastData() override;

	Common::String formatInfo() override;

	// Vertexes are counted from 1
	void addVertex(int index, const Datum &location, const Datum &handle1, const Datum &handle2);
	void moveVertex(int index, const char *part, double x, double y);
	void deleteVertex(int index);
	void addNewCurve(int index);
	Datum getVertex(bool isCurve, int index);
	void setVertex(bool isCurve, int index, const Datum &value);
	void setCurve(int index, const Datum &value);

	DatumHash _props;

protected:
	void updateXtraData() override;
	virtual void changed(const Common::String &propName);
	void resizeSprites(const Common::Rect &oldRect);
	virtual void fitToContent() { _initialRect = Common::Rect(); }	// The size with defaultRectMode #flash
	virtual Graphics::Surface *getImage() { return nullptr; }		// As RGBA
	virtual AssetXtra::AssetSpriteState *createState() { return new AssetXtra::AssetSpriteState(); }
	AssetXtra::AssetSpriteState *getState(Channel *channel);
	Datum getChannelProp(Channel *channel, const Common::String &propName);
	// Of vector shapes and Flash movies
	bool canDraw(const Common::Rect &bbox, Channel *channel);
	AssetXtra::ShapeView getView(Channel *channel, int width, int height);
	bool readMedia(Common::Array<byte> &data);	// In the movie or in a linked file

	const AssetXtra::AssetInfo *_asset;

private:
	Symbol findMethod(const Common::String &methodName, bool isSprite);
	bool checkValue(const Common::String &propName, const Datum &value, Datum &result) const;
	bool isSaved(const AssetXtra::PropInfo *prop) const;
	bool hasImage() const;
	bool hasKnownData() const;
	void readProps();

	int _propsVersion = 22;		// Of the data
	bool _isXtraDataOld = false;
	bool _isMissingReported = false;
};

} // End of namespace Director

#endif
