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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_ANIMGIFXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_ANIMGIFXTRA_H

#include "graphics/palette.h"
#include "graphics/surface.h"

#include "image/image_decoder.h"

#include "director/lingo/xtras-cast/assetxtra.h"

namespace Director {

namespace AssetXtra {

AssetXtraCastMember *createAnimGif(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset);

void m_animGifPause(int nargs);
void m_animGifResume(int nargs);
void m_animGifRewind(int nargs);

struct GifFrame {
	Common::Rect rect;
	Common::Array<byte> pixels;
	Common::Array<byte> palette;	// Empty without one of its own
	int delay = 10;		// Milliseconds
	int transparentIndex = -1;
	bool restoresBackground = true;
	bool waitsForClick = false;	// A click ends the delay
};

struct GifPicture {
	int width = 0;
	int height = 0;
	byte backgroundIndex = 0;
	Common::Array<byte> palette;
	Common::Array<GifFrame> frames;
};

// Where the animation of a sprite is
struct AnimGifState : public AssetSpriteState {
	uint frame = 0;
	uint32 nextTime = 0;
	uint step = 0;
	bool isStarted = false;
	bool isPaused = false;
	Common::Array<byte> canvas;	// Each frame is drawn over the ones before
};

// The first picture of a file, for bitmap members
class GifDecoder : public Image::ImageDecoder {
public:
	~GifDecoder() override { destroy(); }

	bool loadStream(Common::SeekableReadStream &stream) override;
	void destroy() override { _surface.free(); }
	const Graphics::Surface *getSurface() const override { return _surface.getPixels() ? &_surface : nullptr; }
	const Graphics::Palette &getPalette() const override { return _palette; }

private:
	Graphics::Surface _surface;
	Graphics::Palette _palette;
};

} // End of namespace AssetXtra

class AnimGifCastMember : public AssetXtraCastMember {
public:
	AnimGifCastMember(Cast *cast, uint16 castId, XtraCastMember &source, const AssetXtra::AssetInfo *asset) : AssetXtraCastMember(cast, castId, source, asset) {}
	AnimGifCastMember(Cast *cast, uint16 castId, AnimGifCastMember &source) : AssetXtraCastMember(cast, castId, source), _gif(source._gif) { _loaded = source._loaded; }

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new AnimGifCastMember(cast, castId, *this)); }

	void load() override;
	bool isModified() override;
	bool isDirectToStage() override { return _props["directToStage"].asInt() != 0; }
	bool isPlayingInIdle() override { return isDirectToStage() && _gif.frames.size() > 1; }
	bool canBeTurned() override { return !isDirectToStage(); }
	void runEvents() override { _step++; }

	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	void setField(int field, const Datum &value) override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	static AssetXtra::AnimGifState *getState(Channel *channel);
	void processMouseDown(Channel *channel) override;

private:
	bool isLockStep();
	void advance(AssetXtra::AnimGifState &state);
	void setNextTime(AssetXtra::AnimGifState &state);
	void drawFrame(AssetXtra::AnimGifState &state);

	AssetXtra::GifPicture _gif;
	bool _isLinkWanted = false;	// Set from Lingo, for a file which comes later
	uint _step = 0;		// Counts the steps of the playhead
};

} // End of namespace Director

#endif
