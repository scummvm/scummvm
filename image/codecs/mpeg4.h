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

#ifndef IMAGE_CODECS_MPEG4_H
#define IMAGE_CODECS_MPEG4_H

#include "image/codecs/codec.h"

namespace Image {

/**
 * Decodes progressive MPEG-4 Part 2 I/P pictures with H.263 quantization.
 * Each VOP must contain a single video packet without data partitioning.
 */
class MPEG4Decoder : public Codec {
public:
	MPEG4Decoder(int width, int height, Common::SeekableReadStream *extraData = nullptr);
	~MPEG4Decoder() override;

	const Graphics::Surface *decodeFrame(Common::SeekableReadStream &stream) override;
	Graphics::PixelFormat getPixelFormat() const override { return _format; }
	bool setOutputPixelFormat(const Graphics::PixelFormat &format) override;

private:
	struct State;
	State *_state;
	Graphics::PixelFormat _format;
	Graphics::Surface _pixels, _view;
};

} // End of namespace Image

#endif
