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

#ifndef GK3_SAVELOAD_H
#define GK3_SAVELOAD_H

#include "common/str.h"
#include "common/array.h"

namespace Graphics {
struct Surface;
}

namespace GK3 {

/**
 * Access to the ScummVM save file manager for G-Engine's SaveManager.
 *
 * Slot N is the file "<target>.NNN". A save file is G-Engine's save payload followed by ScummVM's
 * standard extended header (description, date, play time, thumbnail), so the launcher and the global
 * main menu see the same saves as G-Engine's own save and load screens.
 */
namespace SaveIO {

int getMaxSlot();

/** The slot ScummVM autosaves to. It is write protected in ScummVM's save dialogs. */
int getAutosaveSlot();

/** The slot G-Engine's quick save (F5) uses. */
int getQuickSaveSlot();

bool slotExists(int slot);

/** Returns the slots that have a save file, in ascending order. */
Common::Array<int> listSlots();

Common::String getFileName(int slot);

/**
 * Reads a save file into memory. The payload starts at offset zero; the extended header is trailing data.
 * If restorePlayTime is set, the engine's play time is restored from the extended header (for actual loads).
 */
bool readSlot(int slot, Common::Array<uint8_t> &outData, bool restorePlayTime);

/** Writes a save file: the payload followed by the extended header. Uses the thumbnail set by setThumbnail. */
bool writeSlot(int slot, const uint8_t *data, uint32_t size, const Common::String &description, bool isAutosave);

/**
 * Sets the thumbnail used by the next call to writeSlot, from RGBA (4 bytes) or RGB (3 bytes) pixels.
 * Without a thumbnail, the save gets a black one (the extended header always needs a thumbnail).
 */
void setThumbnail(const uint8_t *pixels, int width, int height, int bytesPerPixel);

/** Frees the pending thumbnail, if any. */
void resetThumbnail();

/** Fills a new surface with the thumbnail for the extended header (used by the meta engine). The caller frees it. */
void copyThumbnail(Graphics::Surface &thumb);

/** Reads the per-target preferences file. Returns false if it is missing or empty. */
bool readPrefs(Common::String &outText);

bool writePrefs(const Common::String &text);

} // End of namespace SaveIO

} // End of namespace GK3

#endif
