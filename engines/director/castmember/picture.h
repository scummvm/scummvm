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

#ifndef DIRECTOR_CASTMEMBER_PICTURE_H
#define DIRECTOR_CASTMEMBER_PICTURE_H

#include "director/castmember/bitmap.h"

namespace Image {
class PICTDecoder;
}

namespace Director {

// A picture of QuickDraw, which is drawn anew for the size of the sprite. The ink, the blend
// and the colors of the sprite do not count. What it does not draw shows the sprites behind.
class PictureCastMember : public BitmapCastMember {
public:
	PictureCastMember(Cast *cast, uint16 castId);
	PictureCastMember(Cast *cast, uint16 castId, PictureCastMember &source) : BitmapCastMember(cast, castId, source) {}

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new PictureCastMember(cast, castId, *this)); }

	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;
	bool isModified() override;
	void load() override;
	// The size is only in the picture itself. Call it when the resources of the member are known
	void readFrame();
	void setField(int field, const Datum &value) override;
	// It has none of the names of bitmaps
	bool hasProp(const Common::String &propName) override { return CastMember::hasProp(propName); }
	Datum getProp(const Common::String &propName) override { return CastMember::getProp(propName); }
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override { CastMember::setProp(propName, value, force); }

	bool canWriteCastData() override { return true; }
	void writeCastData(Common::SeekableWriteStream *writeStream) override {}	// Everything is in the picture
	void writeMedia(Common::Array<SavedChunk> &media) override;

	Common::Point getRegistrationOffset() override { return Common::Point(); }
	Common::Point getRegistrationOffset(int16 width, int16 height) override { return Common::Point(); }
	CollisionTest isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) override { return bbox.contains(pos) ? kCollisionYes : kCollisionNo; }

private:
	Common::SeekableReadStream *openPict();
	bool draw(Image::PICTDecoder &decoder);
	static void createPict(Picture &picture);
};

} // End of namespace Director

#endif
