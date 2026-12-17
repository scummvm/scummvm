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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/fullpipe/mobile/languageflags.h"

namespace NGI {

namespace {

// the row below ACHIEVEMENTS in the scene (800 x 600): the middle of the flags is the middle of the menu column
const int kCenterX = 416;
const int kTop = 412;
const int kGap = 18;
// the frame of the map selection (CMapWindow::OnRender) is 5 pixels
const int kFrame = 5;

} // End of anonymous namespace

LanguageFlags::LanguageFlags() {
}

const char *LanguageFlags::locale(int index) {
	static const char *const locales[kCount] = { "en", "de", "ru" };
	return index >= 0 && index < kCount ? locales[index] : "";
}

// the language is in the data (data/res_<locale>)
bool LanguageFlags::available(int index) const {
	return g_ngi->hasResourceLocale(locale(index));
}

Common::Rect LanguageFlags::bounds(int index) const {
	const int total = kCount * kWidth + (kCount - 1) * kGap;
	const int left = kCenterX - total / 2 + index * (kWidth + kGap);
	return Common::Rect(left, kTop, left + kWidth, kTop + kHeight);
}

int LanguageFlags::current() const {
	const Common::String language = g_ngi->getResourceLocale();
	for (int i = 0; i < kCount; i++) {
		if (language == locale(i))
			return i;
	}
	return -1;
}

// the embedded runs, drawn once
const Graphics::ManagedSurface &LanguageFlags::surface(int index) const {
	if (_surfaces.empty()) {
		for (int i = 0; i < kCount; i++) {
			Common::SharedPtr<Graphics::ManagedSurface> flag(new Graphics::ManagedSurface(kWidth, kHeight, Graphics::PixelFormat::createFormatRGBA32()));
			uint count = 0;
			const FlagRun *runs = flagRuns(i, count);
			uint32 *pixels = static_cast<uint32 *>(flag->getPixels());
			const Graphics::PixelFormat &format = flag->format;
			uint position = 0;
			for (uint run = 0; run < count && position < static_cast<uint>(kWidth * kHeight); run++) {
				const uint32 argb = runs[run].argb;
				const uint32 color = format.ARGBToColor(argb >> 24, (argb >> 16) & 0xff, (argb >> 8) & 0xff, argb & 0xff);
				for (uint n = 0; n < runs[run].count && position < static_cast<uint>(kWidth * kHeight); n++)
					pixels[position++] = color;
			}
			_surfaces.push_back(flag);
		}
	}
	return *_surfaces[index];
}

void LanguageFlags::render(Graphics::ManagedSurface &target, Common::Point scroll) const {
	const int selected = current();
	for (int i = 0; i < kCount; i++) {
		if (!available(i))
			continue;
		Common::Rect rect = bounds(i);
		rect.translate(g_ngi->_wideOfs - scroll.x, -scroll.y);
		if (i == selected) {
			// the white frame of the map selection, outside the flag
			const uint32 white = target.format.RGBToColor(255, 255, 255);
			const Common::Rect outer(rect.left - kFrame, rect.top - kFrame, rect.right + kFrame, rect.bottom + kFrame);
			target.fillRect(Common::Rect(outer.left, outer.top, outer.right, rect.top), white);
			target.fillRect(Common::Rect(outer.left, rect.bottom, outer.right, outer.bottom), white);
			target.fillRect(Common::Rect(outer.left, rect.top, rect.left, rect.bottom), white);
			target.fillRect(Common::Rect(rect.right, rect.top, outer.right, rect.bottom), white);
		}
		target.blitFrom(surface(i), Common::Point(rect.left, rect.top));
	}
}

int LanguageFlags::hit(float x, float y) const {
	const Common::Point point(static_cast<int>(x), static_cast<int>(y));
	for (int i = 0; i < kCount; i++) {
		if (!available(i))
			continue;
		Common::Rect rect = bounds(i);
		rect.grow(kFrame);
		if (rect.contains(point))
			return i;
	}
	return -1;
}

} // End of namespace NGI
