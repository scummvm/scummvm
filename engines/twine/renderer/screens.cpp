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

#include "twine/renderer/screens.h"
#include "twine/renderer/renderer.h"
#include "common/file.h"
#include "common/ptr.h"
#include "common/str.h"
#include "common/system.h"
#include "common/util.h"
#include "graphics/managed_surface.h"
#include "graphics/palette.h"
#include "graphics/pixelformat.h"
#include "graphics/surface.h"
#include "image/bmp.h"
#include "image/image_decoder.h"
#include "image/png.h"
#include "twine/audio/music.h"
#include "twine/audio/sound.h"
#include "twine/input.h"
#include "twine/renderer/redraw.h"
#include "twine/resources/hqr.h"
#include "twine/resources/resources.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/scene.h"
#include "twine/shared.h"
#include "twine/text.h"
#include "twine/twine.h"

namespace TwinE {

bool Screens::loadLba2Palette(int32 palIndex, Graphics::Palette &palette) const {
	static const int32 retailPalettes[] {
		RESSHQR_MAINPAL,
		-1, // Current island palette
		RESSHQR_ECLAIRPAL,
		RESSHQR_BLACKPAL
	};
	if (palIndex < 0 || palIndex >= ARRAYSIZE(retailPalettes)) {
		return false;
	}
	if (_engine->isLBA2Demo1996()) {
		static const int32 demoPalettes[] {0, 9, RESSHQR_ECLAIRPAL, 27};
		const int32 entry = demoPalettes[palIndex];
		if (palIndex < 2) {
			// The normal and storm palettes precede their color lookup tables.
			Common::ScopedPtr<Common::SeekableReadStream> stream(HQR::makeReadStream(Resources::HQR_RESS_FILE, entry));
			byte colors[NUMOFCOLORS * 3];
			if (!stream || stream->read(colors, sizeof(colors)) != sizeof(colors)) {
				return false;
			}
			palette = Graphics::Palette(colors, NUMOFCOLORS);
			return true;
		}
		return HQR::getPaletteEntry(palette, Resources::HQR_RESS_FILE, entry);
	}
	if (palIndex == 1) {
		if (_scenePalette.size() != NUMOFCOLORS) {
			return false;
		}
		palette = _scenePalette;
		return true;
	}
	return HQR::getPaletteEntry(palette, Resources::HQR_RESS_FILE, retailPalettes[palIndex]);
}

// LBA2 XPL header structure
#define RESS_XPL0 27
#define RESS_XPL00 42

void Screens::choicePalette() {
	if (!_engine->isLBA2()) {
		return;
	}

	const bool earlyDemo = _engine->isLBA2Demo1996();
	const bool outside = _engine->_scene->isOutsideScene();
	int32 xplIndex;
	// Interior scenes or Citadel after storm (chapter >= 2) use the interior palette
	const bool tempeteFinie = _engine->_gameState->hasGameFlag(253) >= 2 && !_engine->_flagRain;
	if (earlyDemo) {
		xplIndex = outside && !_engine->_gameState->hasGameFlag(kLba2DemoStormClearedFlag) ? 9 : 0;
	} else if (!outside || (_engine->_scene->_island == 0 && tempeteFinie)) {
		xplIndex = RESS_XPL00;
	} else {
		xplIndex = RESS_XPL0 + _engine->_scene->_island;
	}

	uint8 *xplData = nullptr;
	const int32 xplSize = HQR::getAllocEntry(&xplData, Resources::HQR_RESS_FILE, xplIndex);
	const int32 paletteSize = NUMOFCOLORS * 3;
	if (xplSize < (earlyDemo ? paletteSize + (int32)sizeof(_exteriorFogClut) + 36 : 44) || xplData == nullptr) {
		warning("Failed to load XPL palette data for index %i", xplIndex);
		free(xplData);
		return;
	}

	// XPL header: offset 4 is OffsetPalette, offset 12 is OffsetFog (16 x 256 Gouraud/fog CLUT)
	const int32 offsetPalette = earlyDemo ? 0 : READ_LE_INT32(xplData + 4);
	const int32 offsetFog = earlyDemo ? paletteSize : READ_LE_INT32(xplData + 12);
	if (offsetPalette < 0 || offsetPalette > xplSize - paletteSize) {
		warning("XPL palette offset out of bounds");
		free(xplData);
		return;
	}

	// Load palette from XPL data
	const uint8 *palData = xplData + offsetPalette;
	_scenePalette = Graphics::Palette(palData, NUMOFCOLORS);
	_ptrPal = _scenePalette;
	_translucencyTable.clear();
	++_clutGeneration;
	const int32 offsetTranslucency = earlyDemo ? -1 : READ_LE_INT32(xplData + 16);
	const int32 translucencySize = NUMOFCOLORS * NUMOFCOLORS;
	if (offsetTranslucency >= 44 && offsetTranslucency <= xplSize - translucencySize) {
		_translucencyTable.resize(translucencySize);
		memcpy(_translucencyTable.data(), xplData + offsetTranslucency, translucencySize);
	}

	if (offsetFog >= 0 && offsetFog <= xplSize - (int32)sizeof(_clutGouraud)) {
		memcpy(_clutGouraud, xplData + offsetFog, sizeof(_clutGouraud));
		_hasClutGouraud = true;
	}
	if (outside && offsetFog >= 0 && offsetFog <= xplSize - (int32)sizeof(_exteriorFogClut)) {
		memcpy(_exteriorFogClut, xplData + offsetFog, sizeof(_exteriorFogClut));
		const uint8 *lighting = earlyDemo ? xplData + offsetFog + sizeof(_exteriorFogClut) : xplData;
		_exteriorPaletteLevel = CLIP<int32>(READ_LE_INT32(lighting + (earlyDemo ? 12 : 24)), 0, 15);
		_exteriorFogColor = READ_LE_INT32(lighting + (earlyDemo ? 4 : 32));
	}

	free(xplData);
}

bool Screens::adelineLogo() {
	if (_engine->isLBA2()) {
		_engine->_music->playMusic(24, true);
	} else {
		_engine->_music->playMidiFile(31);
	}

	return loadImageDelay(_engine->_resources->adelineLogo(), 7);
}

void Screens::loadMenuImage(bool fadeIn) {
	loadImage(_engine->_resources->menuBackground(), fadeIn);
	_engine->saveFrontBuffer();
}

void Screens::loadCustomPalette(const TwineResource &resource) {
	if (!HQR::getPaletteEntry(_palettePcx, resource)) {
		error("Failed to get palette entry for custom palette: %s:%d", resource.hqr, resource.index);
	}

	if (_palettePcx.size() != NUMOFCOLORS) {
		warning("Unexpected palette size %s:%i", resource.hqr, resource.index);
	}
}

void Screens::loadImage(TwineImage image, bool fadeIn) {
	Graphics::ManagedSurface& src = _engine->_imageBuffer;
	if (HQR::entrySize(image.image) <= 0 || HQR::getEntry((uint8 *)src.getPixels(), image.image) == 0) {
		warning("Failed to load image with index %i", image.image.index);
		_palettePcx = _ptrPal;
		return;
	}
	debugC(1, TwinE::kDebugResources, "Load image: %i", image.image.index);
	_engine->blitToFront(src.rawSurface(), src.getBounds(), _engine->_frontVideoBuffer.getBounds());
	const Graphics::Palette *pal = &_ptrPal;
	if (image.palette.index != -1 && HQR::getPaletteEntry(_palettePcx, image.palette) && _palettePcx.size() == NUMOFCOLORS) {
		pal = &_palettePcx;
	} else {
		if (image.palette.index != -1 && _palettePcx.size() != NUMOFCOLORS) {
			warning("Unexpected palette size %s:%i", image.palette.hqr, image.palette.index);
		}
		_palettePcx = _ptrPal;
	}
	if (fadeIn) {
		fadeToPal(*pal);
	} else {
		_engine->setPalette(*pal);
	}
}

bool Screens::loadImageDelay(TwineImage image, int32 seconds) {
	loadImage(image);
	if (_engine->delaySkip(1000 * seconds)) {
		fadePal(0, 0, 0, _palettePcx, 100);
		return true;
	}
	fadeToBlack(_palettePcx);
	return false;
}

void Screens::playPcx(uint8 index, uint8 effect, int32 actorIdx, TextId textId) {
	constexpr uint8 fade = 0;
	constexpr uint8 verticalShade = 1;
	if (effect != fade && effect != verticalShade) {
		warning("Unknown PCX effect %u", effect);
		return;
	}

	const TwineImage resource(Resources::HQR_SCREEN_FILE, index * 2, index * 2 + 1);
	Graphics::ManagedSurface &image = _engine->_imageBuffer;
	const int32 imageSize = image.w * image.h;
	Graphics::Palette palette{0};
	if (HQR::entrySize(resource.image) != imageSize ||
		!HQR::getPaletteEntry(palette, resource.palette) || palette.size() != NUMOFCOLORS ||
		HQR::getEntry((uint8 *)image.getPixels(), resource.image) != imageSize) {
		warning("Failed to load PCX image and palette %u", index);
		return;
	}

	_engine->saveTimer(false);
	_engine->testRestoreModeSVGA(true);
	if (!_flagFade) {
		fadeToBlack(_flagPalettePcx ? _palettePcx : _ptrPal);
	}
	_engine->_sound->stopSamples();
	clearScreen();

	const Graphics::ManagedSurface &target = _engine->_frontVideoBuffer;
	const Common::Point origin((target.w - image.w) / 2, (target.h - image.h) / 2);
	if (effect == fade) {
		_engine->blitToFront(image.rawSurface(), image.getBounds(), Common::Rect(origin.x, origin.y, origin.x + image.w, origin.y + image.h));
		fadeToPal(palette);
	} else {
		_engine->setPalette(palette);
		_flagBlackPal = false;
		for (int y = 0; y < image.h && !_engine->shouldQuit(); y += 6) {
			FrameMarker frame(_engine, 66);
			_engine->readKeys();
			const int next = MIN<int>(y + 5, image.h);
			_engine->blitToFront(image.rawSurface(), Common::Rect(0, y, image.w, next),
				Common::Rect(origin.x, origin.y + y, origin.x + image.w, origin.y + next));
			if (next < image.h) {
				_engine->blitToFront(image.rawSurface(), Common::Rect(0, next, image.w, next + 1),
					Common::Rect(origin.x, origin.y + next, origin.x + image.w, origin.y + image.h));
			}
		}
	}

	if (!_engine->shouldQuit() && actorIdx >= 0) {
		const int32 previousActor = _engine->_scene->_talkingActor;
		const bool displayText = _engine->_cfgfile.FlagDisplayText;
		_engine->_scene->_talkingActor = actorIdx;
		_engine->_cfgfile.FlagDisplayText = true;
		_engine->_text->setFontCrossColor(_engine->_scene->getActor(actorIdx)->_talkColor);
		_engine->_text->drawTextProgressive(textId);
		_engine->_cfgfile.FlagDisplayText = displayText;
		_engine->_scene->_talkingActor = previousActor;
	} else if (!_engine->shouldQuit()) {
		ScopedKeyMap scopedKeyMap(_engine, uiKeyMapId);
		do {
			FrameMarker frame(_engine, 66);
			_engine->readKeys();
		} while (_engine->_input->hasAnyAction() && !_engine->shouldQuit());
		while (!_engine->_input->hasAnyAction() && !_engine->shouldQuit()) {
			FrameMarker frame(_engine, 66);
			_engine->readKeys();
		}
		_engine->_input->resetActionStates();
	}

	if (!_engine->shouldQuit()) {
		fadeToBlack(palette);
	}
	_engine->restoreTimer();
	if (!_engine->shouldQuit()) {
		_flagFade = _flagPalettePcx;
		_engine->_redraw->drawScene(true);
	}
}

template<class ImageDecoder>
static bool loadImageDelayViaDecoder(TwinEEngine *engine, const Common::Path &fileName, int32 seconds) {
	ImageDecoder decoder;
	Common::File fileHandle;
	if (!fileHandle.open(fileName)) {
		warning("Failed to open %s", fileName.toString().c_str());
		return false;
	}
	if (!decoder.loadStream(fileHandle)) {
		warning("Failed to load %s", fileName.toString().c_str());
		return false;
	}
	const Graphics::Surface *src = decoder.getSurface();
	if (src == nullptr) {
		warning("Failed to decode %s", fileName.toString().c_str());
		return false;
	}
	const Graphics::ManagedSurface &target = engine->_frontVideoBuffer;
	Common::Rect rect(src->w, src->h);
	if (!decoder.hasPalette()) {
		uint8 pal[Graphics::PALETTE_SIZE];
		if (engine->_directPresentation)
			memcpy(pal, engine->_gamePalette, sizeof(pal));
		else
			engine->_frontVideoBuffer.getPalette(pal, 0, 256);
		Graphics::Surface *source = decoder.getSurface()->convertTo(target.format, nullptr, 0, pal, 256);
		engine->blitToFront(*source, rect, target.getBounds());
		source->free();
		delete source;
	} else {
		engine->setPalette(0, decoder.getPalette().size(), decoder.getPalette().data());
		engine->blitToFront(*src, rect, target.getBounds());
	}
	if (engine->delaySkip(1000 * seconds)) {
		return true;
	}
	return false;
}

bool Screens::loadBitmapDelay(const char *image, int32 seconds) {
	Common::Path path(image);
	Common::String filename = path.baseName();
	size_t extPos = filename.rfind(".");
	if (extPos == Common::String::npos) {
		warning("Failed to extract extension %s", image);
		return false;
	}

	struct ImageLoader {
		const char *extension;
		bool (*loadImageDelay)(TwinEEngine *engine, const Common::Path &fileName, int32 seconds);
	};

	static const ImageLoader s_imageLoaders[] = {
		{ "bmp", loadImageDelayViaDecoder<Image::BitmapDecoder> },
		{ "png", loadImageDelayViaDecoder<Image::PNGDecoder> },
		{ nullptr, nullptr }
	};
	const Common::String &ext = filename.substr(extPos + 1);
	for (const ImageLoader *loader = s_imageLoaders; loader->extension; ++loader) {
		if (!scumm_stricmp(loader->extension, ext.c_str())) {
			return loader->loadImageDelay(_engine, path, seconds);
		}
	}
	warning("Failed to find suitable image handler %s", image);
	return false;
}

void Screens::fadePal(uint8 r, uint8 g, uint8 b, const Graphics::Palette &rgbaPal, int32 intensity) {
	Graphics::Palette pal{NUMOFCOLORS};

	for (int32 i = 0; i < NUMOFCOLORS; i++) {
		byte rIn, gIn, bIn;
		rgbaPal.get(i, rIn, gIn, bIn);
		const byte newR = ruleThree32(r, rIn, 100, intensity);
		const byte newG = ruleThree32(g, gIn, 100, intensity);
		const byte newB = ruleThree32(b, bIn, 100, intensity);
		pal.set(i, newR, newG, newB);
	}

	_engine->setPalette(pal);
	_engine->_frontVideoBuffer.update();
}

void Screens::fadeToBlack(const Graphics::Palette &ptrpal) {
	if (_flagBlackPal) {
		return;
	}

	for (int32 n = 100; n >= 0; n -= 2) {
		FrameMarker frame(_engine, 66); // VSync()
		fadePal(0, 0, 0, ptrpal, n);
	}

	_flagBlackPal = true;
}

void Screens::whiteFade() {
	Graphics::Palette workpal{NUMOFCOLORS};

	for (int32 n = 0; n <= 255; n++) {
		FrameMarker frame(_engine, 66); // VSync()
		for (int i = 0; i < NUMOFCOLORS; i++) {
			workpal.set(i, n, n, n);
		}

		_engine->setPalette(workpal);
		_engine->_frontVideoBuffer.update();
	}
}

void Screens::fadeWhiteToPal(const Graphics::Palette &ptrpal) {
	for (int32 n = 0; n <= 100; ++n) {
		FrameMarker frame(_engine, 66); // VSync()
		fadePal(255, 255, 255, ptrpal, n);
	}
}

void Screens::fadeToPal(const Graphics::Palette &ptrpal) {
	for (int32 i = 0; i <= 100; i += 3) {
		FrameMarker frame(_engine, 66); // VSync()
		fadePal(0, 0, 0, ptrpal, i);
	}

	_engine->setPalette(ptrpal);

	_flagBlackPal = false;
}

void Screens::setBlackPal() {
	Graphics::Palette workPal(NUMOFCOLORS);

	_engine->setPalette(workPal);

	_flagBlackPal = true;
}

void Screens::fadePalToPal(const Graphics::Palette &ptrpal, const Graphics::Palette &ptrpal2) {
	Graphics::Palette workpal{NUMOFCOLORS};

	for (int m = 0; m < 100; ++m) {
		FrameMarker frame(_engine, 66); // VSync()
		for (int32 i = 0; i < NUMOFCOLORS; i++) {
			byte r1, g1, b1;
			ptrpal.get(i, r1, g1, b1);

			byte r2, g2, b2;
			ptrpal2.get(i, r2, g2, b2);

			byte newR = ruleThree32(r1, r2, 100, m);
			byte newG = ruleThree32(g1, g2, 100, m);
			byte newB = ruleThree32(b1, b2, 100, m);
			workpal.set(i, newR, newG, newB);
		}

		_engine->setPalette(workpal);
		_engine->_frontVideoBuffer.update();
	}
	_engine->setPalette(ptrpal2);
}

void Screens::fadeToRed(const Graphics::Palette &ptrpal) {
	for (int32 i = 100; i >= 0; i -= 2) {
		FrameMarker frame(_engine, 66); // VSync()
		fadePal(255, 0, 0, ptrpal, i);
	}
}

void Screens::fadeRedToPal(const Graphics::Palette &ptrpal) {
	for (int32 i = 0; i <= 100; i += 2) {
		FrameMarker frame(_engine, 66); // VSync()
		fadePal(255, 0, 0, ptrpal, i);
	}
}

void Screens::copyScreen(const Graphics::ManagedSurface &source, Graphics::ManagedSurface &destination) {
	destination.blitFrom(source);
}

void Screens::clearScreen() {
	if (_engine->_renderer && _engine->_renderer->rasterizer() && _engine->_renderer->rasterizer()->inScene())
		_engine->_renderer->rasterizer()->drawSpans({_engine->_frontVideoBuffer.getBounds()}, 0);
	else
		_engine->_frontVideoBuffer.clear(0);
}

} // namespace TwinE
