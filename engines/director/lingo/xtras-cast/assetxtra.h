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

namespace AssetXtra {

struct AssetInfo;
struct PropInfo;

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);

} // End of namespace AssetXtra

// Cast members of the Asset Xtras for Flash, vector shapes, animated GIF,
// Shockwave Audio, RealMedia, Windows Media and DVD: their properties, but no content yet.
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

	DatumHash _props;

protected:
	void updateXtraData() override;

private:
	Symbol findMethod(const Common::String &methodName, bool isSprite);
	bool checkValue(const Common::String &propName, const Datum &value, Datum &result) const;
	bool isSaved(const AssetXtra::PropInfo *prop) const;
	bool hasImage() const;
	bool hasKnownData() const;
	void readProps();
	void changed(const Common::String &propName);
	void fitToVertexes();

	const AssetXtra::AssetInfo *_asset;
	Common::HashMap<int, DatumHash> _spriteProps;
	int _propsVersion = 22;		// Of the data
	bool _isXtraDataOld = false;
	bool _isMissingReported = false;
};

} // End of namespace Director

#endif
