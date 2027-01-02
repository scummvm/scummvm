/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Handles saving and loading save data and preferences.
//
// Saves are ScummVM save files (see saveload.h): each save slot is one ScummVM save slot, so the saves listed
// here are exactly those the ScummVM launcher and global main menu see. Preferences are stored in a per-target file
// in the ScummVM save file manager.
//
// The manager is initialized lazily on first use, since ScummVM services aren't available when globals are constructed.
#ifndef GK3_ENGINE_PERSISTENCE_SAVEMANAGER_H
#define GK3_ENGINE_PERSISTENCE_SAVEMANAGER_H

#include "common/error.h"
#include "common/str.h"
#include "common/array.h"

#include "gk3/GK3/UserPrefs.h" // Including SaveManager.h usually means you also need UserPrefs.h
#include "gk3/Engine/Persistence/PersistHeader.h"

namespace GK3 {

class PersistState;

// Engine Preferences
#define PREFS_ENGINE "Engine"
#define PREF_SCREEN_WIDTH "Screen Width"
#define PREF_SCREEN_HEIGHT "Screen Height"

#define PREF_CAMERA_GLIDE "Camera Glide"
#define PREF_CINEMATICS "Cinematics"

// Hardware Renderer Preferences
#define PREFS_HARDWARE_RENDERER "Engine\\Hardware"
#define PREFS_MIPMAPS "Mip Mapping"
#define PREFS_TRILINEAR_FILTERING "Trilinear Filtering"

#define PREFS_UI "UI"
#define PREFS_USE_ORIGINAL_UI_SCALING_LOGIC "Use Original UI Scaling Logic"
#define PREFS_SCALE_UI_AT_HIGH_RESOLUTIONS "Scale UIs at High Resolutions"
#define PREFS_SCALE_UI_MINIMUM_HEIGHT "Scale UIs Minimum Resolution Height"
#define PREFS_PIXEL_PERFECT_UI_SCALING "Pixel Perfect UI Scaling"
#define PREFS_UI_SCALING_BIAS "UI Scaling Bias"

struct SaveSummary {
	// The ScummVM save slot this save is stored in.
	int slot = -1;

	bool isQuickSave = false;
	bool isAutosave = false;

	// The name of the ScummVM save file.
	Common::String filePath;
	SaveHeader saveHeader;
	PersistHeader persistHeader;
};

class SaveManager {
public:
	SaveManager();
	~SaveManager();

	// Prefs
	UserPrefs *GetPrefs();
	void SavePrefs();

	int GetRunCount();

	// Saves
	// The list is sorted with the oldest save first. It is refreshed when changed from G-Engine, or on RescanSaves.
	const Common::Array<SaveSummary> &GetSaves();

	// Reads the saves from the ScummVM save file manager again, as the launcher or main menu may have changed them.
	void RescanSaves();

	// Save to an existing save by its index in the save list, or to a new slot if the index is invalid.
	void Save(const Common::String &saveDescription, int saveIndex = -1, bool quickSave = false);

	// Save to a specific ScummVM slot, or to a new slot if slot is negative.
	void SaveToSlot(const Common::String &saveDescription, int slot, bool isAutosave = false);

	// Saves immediately (not at the end of the frame) and returns whether the save file was written.
	// Only call this when the game state is consistent (e.g. from ScummVM's save entry point, not in the middle of an update).
	bool SaveToSlotNow(const Common::String &saveDescription, int slot, bool isAutosave);

	// Load a save by its description or save file name (from the save list).
	void Load(const Common::String &loadPathOrDescription);

	// Load a save from a specific ScummVM slot.
	// The save file is read and checked right away, and the result says whether it can be loaded (kNoError) or not.
	// The scene change that makes up the actual load happens when it is safe to do so (see HandlePendingSavesAndLoads).
	// If showErrors is true, the player is told why a save can't be loaded.
	Common::Error LoadFromSlot(int slot, bool showErrors = true);

	void HandleQuickSaveQuickLoad();

	// Performs any save or load requested earlier. Call this at a point in the frame where it is safe to do so.
	void HandlePendingSavesAndLoads();

private:
	// The player's game preferences.
	// Things like audio settings, graphics settings, etc go here.
	// Basically anything that is not a per-save-game value.
	UserPrefs *mPrefs = nullptr;

	// True once prefs have been loaded.
	bool mInitialized = false;

	// A save we should make when it is safe to do so.
	bool mSavePending = false;
	Common::String mPendingSaveDescription;

	// The slot to save to. If negative, a new slot is used.
	int mPendingSaveSlot = -1;
	bool mPendingSaveIsAutosave = false;

	// Similarly, a pending load game slot (negative if none).
	// The save file was read already, and is in mLoadPersistState.
	int mPendingLoadSlot = -1;

	// A list of saves found in the save file manager, for displaying in save/load screens.
	Common::Array<SaveSummary> mSaves;
	bool mSavesScanned = false;

	// Loading a save game takes place over several frames (the scene is unloaded and then loaded).
	// So we need to store the persist state until the scene loads and scene state can be restored.
	PersistState *mLoadPersistState = nullptr;

	void Initialize();

	bool SaveInternal(const Common::String &saveDescription, int slot, bool isAutosave);
	void StartLoad(int slot);

	void OnPersist(PersistState &ps);
};

extern SaveManager *gSaveManager;

} // namespace GK3

#endif
