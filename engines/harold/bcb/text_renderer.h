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

#ifndef BCB_TEXT_RENDERER_H
#define BCB_TEXT_RENDERER_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/ustr.h"
#include "graphics/pixelformat.h"

#include "graphics/managed_surface.h"

namespace Graphics {
class Font;
}

namespace BCB {

class HighQualityTextRenderer {
public:
	explicit HighQualityTextRenderer(const Common::String &fontName);
	~HighQualityTextRenderer();
	bool isValid() const;
	bool drawLine(Graphics::Surface &surface, int size,
							 const Common::Array<Common::Point> &shadowOffsets, const Common::U32String &text,
							 int x, int y, uint32 textColor, uint32 shadowColor, int strokeWidth, bool baseline = false);

private:
	struct FontData;
	FontData *_font;
	HighQualityTextRenderer(const HighQualityTextRenderer &) = delete;
	HighQualityTextRenderer &operator=(const HighQualityTextRenderer &) = delete;
};
Graphics::Surface *downscaleRgbaLayerBicubic(const Graphics::Surface &source, int width, int height);
Graphics::Surface *downscaleRgbaLayerLanczos(const Graphics::Surface &source, int width, int height);
void alphaCompositeRgbaLayer(Graphics::Surface &target, const Graphics::Surface &layer);

struct ResampleAxis {
	Common::Array<int> bounds;
	Common::Array<int> coefficients;
	int kernelSize = 0;

	void init(int inputSize, int outputSize, bool lanczos);
};

class CaptionRenderer {
public:
	void draw(Graphics::Surface &target, const Common::U32String &text, const Graphics::Font &font, const Graphics::Font &large, bool shadow, bool cinematic);

private:
	Graphics::ManagedSurface _layer;
	Graphics::ManagedSurface _scaled;
	Graphics::ManagedSurface _temp;
	ResampleAxis _horizontal, _vertical;
};

} // End of namespace BCB

#endif
