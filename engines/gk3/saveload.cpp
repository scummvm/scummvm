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

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/rect.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/scummsys.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/metaengine.h"
#include "graphics/pixelformat.h"
#include "graphics/surface.h"

#include "gk3/gk3.h"
#include "gk3/saveload.h"

#include "gk3/Engine/GEngine.h"
#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/GK3/Layers/LayerManager.h"
#include "gk3/GK3/Scene/SceneManager.h"

namespace GK3 {

namespace SaveIO {

// The thumbnail for the next save, set by G-Engine's save code right before writing the file.
// Function-local static avoids a global constructor.
static Graphics::Surface &thumbnailSurface() {
	static Graphics::Surface thumbnail;
	return thumbnail;
}

// The quick save slot is the last slot, just above the highest slot ScummVM can use for user saves
// (the metaengine's getMaximumSaveSlot() is getMaxSlot()), so user saves never overwrite it.
static const int kQuickSaveSlot = 99;

static Common::SaveFileManager *saveFileMan() {
	return g_system->getSavefileManager();
}

static Common::String prefsFileName() {
	return Common::String::format("%s-prefs.ini", ConfMan.getActiveDomainName().c_str());
}

int getMaxSlot() {
	return kQuickSaveSlot - 1;
}

int getAutosaveSlot() {
	return g_engine->getAutosaveSlot();
}

int getQuickSaveSlot() {
	return kQuickSaveSlot;
}

Common::String getFileName(int slot) {
	return g_engine->getSaveStateName(slot).c_str();
}

bool slotExists(int slot) {
	return saveFileMan()->exists(getFileName(slot).c_str());
}

Common::Array<int> listSlots() {
	Common::Array<int> slots;
	Common::String pattern = g_engine->getMetaEngine()->getSavegameFilePattern(ConfMan.getActiveDomainName().c_str());
	Common::StringArray files = saveFileMan()->listSavefiles(pattern);
	for (const Common::String &file : files) {
		// The last 2 or 3 digits of the file name are the slot, as in MetaEngine::listSaves.
		const char *slotStr = file.c_str() + file.size() - 2;
		if (file.size() > 2 && slotStr[-1] >= '0' && slotStr[-1] <= '9')
			slotStr--;
		int slot = atoi(slotStr);
		if (slot >= 0 && slot <= kQuickSaveSlot)
			slots.push_back(slot);
	}

	Common::sort(slots.data(), slots.data() + slots.size());
	return slots;
}

bool readSlot(int slot, Common::Array<uint8_t> &outData, bool restorePlayTime) {
	Common::ScopedPtr<Common::InSaveFile> in(saveFileMan()->openForLoading(getFileName(slot).c_str()));
	if (!in)
		return false;

	int64 size = in->size();
	if (size <= 0)
		return false;
	outData.resize((size_t)size);
	if (in->read(outData.data(), (uint32)size) != (uint32)size)
		return false;

	if (restorePlayTime) {
		in->seek(0, SEEK_SET);
		ExtendedSavegameHeader header;
		if (MetaEngine::readSavegameHeader(in.get(), &header))
			g_engine->setTotalPlayTime(header.playtime);
	}
	return true;
}

bool writeSlot(int slot, const uint8_t *data, uint32_t size, const Common::String &description, bool isAutosave) {
	Common::ScopedPtr<Common::OutSaveFile> out(saveFileMan()->openForSaving(getFileName(slot).c_str()));
	if (!out)
		return false;

	bool success = out->write(data, size) == size;

	// This also writes the thumbnail, which comes from copyThumbnail via the meta engine.
	g_engine->getMetaEngine()->appendExtendedSave(out.get(), g_engine->getTotalPlayTime(), description.c_str(), isAutosave);
	success = success && !out->err();

	thumbnailSurface().free();
	return success;
}

void resetThumbnail() {
	thumbnailSurface().free();
}

void setThumbnail(const uint8_t *pixels, int width, int height, int bytesPerPixel) {
	thumbnailSurface().free();
	if (pixels == nullptr || width <= 0 || height <= 0 || (bytesPerPixel != 3 && bytesPerPixel != 4))
		return;

	thumbnailSurface().create(width, height, Graphics::PixelFormat::createFormatRGBA32());
	for (int y = 0; y < height; ++y) {
		const uint8_t *src = pixels + (size_t)y * width * bytesPerPixel;
		uint8_t *dst = (uint8_t *)thumbnailSurface().getBasePtr(0, y);
		for (int x = 0; x < width; ++x) {
			// Screenshots may have an undefined alpha channel, so the thumbnail is always opaque.
			dst[0] = src[0];
			dst[1] = src[1];
			dst[2] = src[2];
			dst[3] = 0xFF;
			src += bytesPerPixel;
			dst += 4;
		}
	}
}

void copyThumbnail(Graphics::Surface &thumb) {
	if (thumbnailSurface().getPixels() != nullptr) {
		thumb.copyFrom(thumbnailSurface());
		return;
	}

	// The extended header always needs a thumbnail, otherwise the save would not be listed.
	thumb.create(160, 120, Graphics::PixelFormat::createFormatRGBA32());
	thumb.fillRect(Common::Rect(thumb.w, thumb.h), thumb.format.ARGBToColor(0xFF, 0, 0, 0));
}

bool readPrefs(Common::String &outText) {
	Common::ScopedPtr<Common::InSaveFile> in(saveFileMan()->openForLoading(prefsFileName()));
	if (!in)
		return false;

	int64 size = in->size();
	if (size <= 0)
		return false;
	Common::Array<char> buffer((size_t)size);
	if (in->read(buffer.data(), (uint32)size) != (uint32)size)
		return false;
	outText = Common::String(buffer.data(), (uint32)size);
	return true;
}

bool writePrefs(const Common::String &text) {
	Common::ScopedPtr<Common::OutSaveFile> out(saveFileMan()->openForSaving(prefsFileName(), false));
	if (!out)
		return false;

	out->write(text.c_str(), (uint32)text.size());
	out->finalize();
	return !out->err();
}

} // End of namespace SaveIO

bool GK3Engine::canLoadGameStateCurrently(Common::U32String *msg) {
	if (GEngine::Instance() == nullptr || gSceneManager->IsSceneLoading()) {
		if (msg)
			*msg = _("The game cannot be loaded while a scene is loading.");
		return false;
	}
	return true;
}

bool GK3Engine::canSaveGameStateCurrently(Common::U32String *msg) {
	if (GEngine::Instance() == nullptr || gSceneManager->IsSceneLoading() || gSceneManager->GetScene() == nullptr) {
		if (msg)
			*msg = _("The game cannot be saved while a scene is loading.");
		return false;
	}

	// As with G-Engine's quick save, only allow saving when the 3D scene is what the player is interacting with.
	if (!gLayerManager->IsTopLayer("SceneLayer") || gActionManager->IsActionPlaying() || gActionManager->IsActionBarShowing()) {
		if (msg)
			*msg = _("The game can only be saved while exploring a scene.");
		return false;
	}
	return true;
}

Common::Error GK3Engine::loadGameState(int slot) {
	// The save is read and checked right away, so ScummVM gets the real result (and shows its own error if it failed).
	// The scene change itself spans several frames, so it happens at a safe point in the main loop.
	return gSaveManager->LoadFromSlot(slot, false);
}

Common::Error GK3Engine::saveGameState(int slot, const Common::String &desc, bool isAutosave) {
	if (slot < 0 || slot > SaveIO::getMaxSlot())
		return Common::kWritingFailed;

	// Saving is done right here (not deferred), so the result is the real one.
	return gSaveManager->SaveToSlotNow(desc, slot, isAutosave) ? Common::kNoError : Common::kWritingFailed;
}

Common::String GK3Engine::getSaveStateName(int slot) const {
	return Common::String::format("%s.%03d", _targetName.c_str(), slot);
}

} // End of namespace GK3
