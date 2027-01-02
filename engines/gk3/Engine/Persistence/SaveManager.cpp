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

#include "gk3/Engine/Persistence/SaveManager.h"

#include "common/algorithm.h"

#include "common/translation.h"
#include "common/ustr.h"
#include "gui/error.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/GameTimers.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/GK3/InventoryManager.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/GK3/UI/ProgressBar.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/GK3/UI/Sidney/Sidney.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Platform/SystemUtil.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/saveload.h"

namespace GK3 {

namespace {
// The range of save format versions that can be loaded.
const int32_t kMinSaveVersion = 1;
const int32_t kMaxSaveVersion = 4;

void AbortLoad(PersistState *&state, const Common::String &loadPath) {
	LOG_ERROR("Failed to load; %s is corrupt.", loadPath.c_str());
	GUI::displayErrorDialog(_("Failed to load: the save file is corrupt."));
	delete state;
	state = nullptr;
}

struct SortSaves {
	bool operator()(const SaveSummary &a, const SaveSummary &b) {
		// Saves are sorted with older (earlier) saves at the top. Recent saves are at the bottom.
		// If year isn't equal, the one with the earlier year goes first.
		if (a.saveHeader.year != b.saveHeader.year) {
			return a.saveHeader.year < b.saveHeader.year;
		}

		// If year is equal, the one with the earlier month goes first.
		if (a.saveHeader.month != b.saveHeader.month) {
			return a.saveHeader.month < b.saveHeader.month;
		}

		// If month is equal, the one with the earlier day goes first.
		if (a.saveHeader.day != b.saveHeader.day) {
			return a.saveHeader.day < b.saveHeader.day;
		}

		// If day is equal...keep going, comparing hour/minute/second/millisecond.
		if (a.saveHeader.hour != b.saveHeader.hour) {
			return a.saveHeader.hour < b.saveHeader.hour;
		}
		if (a.saveHeader.minute != b.saveHeader.minute) {
			return a.saveHeader.minute < b.saveHeader.minute;
		}
		if (a.saveHeader.second != b.saveHeader.second) {
			return a.saveHeader.second < b.saveHeader.second;
		}
		if (a.saveHeader.milliseconds != b.saveHeader.milliseconds) {
			return a.saveHeader.milliseconds < b.saveHeader.milliseconds;
		}

		// These saves have identical timestamps...sort by slot.
		return a.slot < b.slot;
	}
};
} // namespace

SaveManager *gSaveManager = nullptr;

SaveManager::SaveManager() {
	// Nothing to do here: ScummVM services are used lazily. See Initialize.
}

SaveManager::~SaveManager() {
	// Not saving prefs here: this runs after ScummVM has shut down. Call SavePrefs while the engine is shutting down.
	delete mPrefs;
	delete mLoadPersistState;
}

void SaveManager::Initialize() {
	if (mInitialized) {
		return;
	}
	mInitialized = true;

	// Load preferences from the per-target prefs file.
	mPrefs = new UserPrefs();
	Common::String prefsText;
	if (SaveIO::readPrefs(prefsText)) {
		mPrefs->Load(prefsText);
	}

	// Increment run count.
	int runCount = mPrefs->GetInt("App", "Run Count", 0);
	++runCount;
	mPrefs->Set("App", "Run Count", runCount);

	// Save changes.
	SavePrefs();
}

UserPrefs *SaveManager::GetPrefs() {
	Initialize();
	return mPrefs;
}

void SaveManager::SavePrefs() {
	Initialize();
	if (!SaveIO::writePrefs(mPrefs->Serialize())) {
		LOG_ERROR("Failed to save preferences!");
	}
}

int SaveManager::GetRunCount() {
	Initialize();
	return mPrefs->GetInt("App", "Run Count", 0);
}

const Common::Array<SaveSummary> &SaveManager::GetSaves() {
	if (!mSavesScanned) {
		RescanSaves();
	}
	return mSaves;
}

void SaveManager::Save(const Common::String &saveDescription, int saveIndex, bool quickSave) {
	// Figure out which slot to save to: the quick save slot, the slot of an existing save, or a new slot.
	int slot = -1;
	if (quickSave) {
		slot = SaveIO::getQuickSaveSlot();
	} else {
		const Common::Array<SaveSummary> &saves = GetSaves();
		if (saveIndex >= 0 && saveIndex < static_cast<int>(saves.size()) && !saves[saveIndex].isAutosave) {
			// If you overwrite the quick save slot manually, it is still considered to be "the quick save."
			slot = saves[saveIndex].slot;
		}
	}
	SaveToSlot(saveDescription, slot, false);
}

void SaveManager::SaveToSlot(const Common::String &saveDescription, int slot, bool isAutosave) {
	mSavePending = true;
	mPendingSaveDescription = saveDescription;
	mPendingSaveSlot = slot;
	mPendingSaveIsAutosave = isAutosave;
}

bool SaveManager::SaveToSlotNow(const Common::String &saveDescription, int slot, bool isAutosave) {
	// Any save already queued for the end of the frame is superseded by this one.
	mSavePending = false;
	return SaveInternal(saveDescription, slot, isAutosave);
}

void SaveManager::Load(const Common::String &loadPathOrDescription) {
	// Allow specifying a save via user description.
	for (const SaveSummary &save : GetSaves()) {
		if (save.persistHeader.userDescription.equalsIgnoreCase(loadPathOrDescription)) {
			LoadFromSlot(save.slot);
			return;
		}
	}

	// Otherwise, assume the passed in string is the name of a save file.
	for (const SaveSummary &save : GetSaves()) {
		if (save.filePath.equalsIgnoreCase(loadPathOrDescription)) {
			LoadFromSlot(save.slot);
			return;
		}
	}
	LOG_ERROR("Can't load \"%s\": no such save.", loadPathOrDescription.c_str());
}

Common::Error SaveManager::LoadFromSlot(int slot, bool showErrors) {
	Common::String loadPath = SaveIO::getFileName(slot);

	Common::Array<uint8_t> data;
	if (!SaveIO::readSlot(slot, data, true)) {
		LOG_ERROR("Failed to load; could not read save file %s!", loadPath.c_str());
		if (showErrors) {
			GUI::displayErrorDialog(_("Failed to load: could not read the save file."));
		}
		return Common::kReadingFailed;
	}
	if (data.size() < 8 || memcmp(data.data(), "GK3!SAVE", 8) != 0) {
		LOG_ERROR("Failed to load; %s is not a valid save file!", loadPath.c_str());
		if (showErrors) {
			GUI::displayErrorDialog(_("Failed to load: not a valid save file."));
		}
		return Common::kReadingFailed;
	}

	// Read and check the headers before touching any game state.
	PersistState *loadState = new PersistState(Common::move(data));

	SaveHeader saveHeader;
	saveHeader.OnPersist(*loadState);
	bool valid = !loadState->HasFailed() && saveHeader.saveVersion >= kMinSaveVersion && saveHeader.saveVersion <= kMaxSaveVersion;

	// Store the save version number in the PersistState.
	// This allows load code to detect which version of the save file this is to try to stay compatible.
	PersistHeader persistHeader;
	if (valid) {
		loadState->setVersion(saveHeader.saveVersion);
		persistHeader.OnPersist(*loadState);
		valid = !loadState->HasFailed();
	}
	if (!valid) {
		delete loadState;
		LOG_ERROR("Failed to load; %s is corrupt or from an unsupported version!", loadPath.c_str());
		if (showErrors) {
			GUI::displayErrorDialog(_("Failed to load: the save file is corrupt or unsupported."));
		}
		return Common::kReadingFailed;
	}

	delete mLoadPersistState;
	mLoadPersistState = loadState;

	// The load itself happens at a safe point in the main loop.
	mPendingLoadSlot = slot;
	return Common::kNoError;
}

void SaveManager::HandleQuickSaveQuickLoad() {
	// As in the original game, not allowed to quick save or quick load during cutscenes.
	// Or when the action bar is showing!
	if (gActionManager->IsActionPlaying() || gActionManager->IsActionBarShowing()) {
		return;
	}

	// F5 does a quick save, F6 does a quick load.
	// It shouldn't be possible to do both on one frame - quick save wins out if there's a tie.
	if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_F5)) {
		// To keep things sane, the game blocks quick saving in some circumstances.
		// The original game is a bit more lenient than this, but this is a good start for reasonable behavior - can only quick save when in the 3D scene.
		if (gLayerManager->IsTopLayer("SceneLayer")) {
			// Save to quick save slot (overwriting any previous quick save).
			SaveToSlot(gLocalizer->GetText("QuickSaveName"), SaveIO::getQuickSaveSlot(), false);
		}
	} else if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_F6)) {
		// If we have a quick save, then load it!
		if (SaveIO::slotExists(SaveIO::getQuickSaveSlot())) {
			LoadFromSlot(SaveIO::getQuickSaveSlot());
		}
	}
}

void SaveManager::HandlePendingSavesAndLoads() {
	if (mSavePending) {
		mSavePending = false;

		// The thumbnail is rendered while saving, so the progress bar must only show up afterwards.
		SaveInternal(mPendingSaveDescription, mPendingSaveSlot, mPendingSaveIsAutosave);
		mPendingSaveDescription.clear();

		// Autosaves happen silently.
		if (!mPendingSaveIsAutosave) {
			ProgressBar *progressBar = gGK3UI->ShowSaveProgressBar();
			progressBar->ShowFakeProgress(0.25f);
		}
	}
	if (mPendingLoadSlot >= 0) {
		int slot = mPendingLoadSlot;
		mPendingLoadSlot = -1;

		// A loaded save state doesn't store what screens should/shouldn't be visible.
		// To simplify things, before loading a save state, hide all screens that appear above the game scene.
		gGK3UI->HideAllScreens();

		// Show loading progress bar.
		ProgressBar *progressBar = gGK3UI->ShowLoadProgressBar();
		progressBar->ShowFakeProgress(0.25f);

		// Actually do the load!
		StartLoad(slot);
	}
}

void SaveManager::RescanSaves() {
	// Clear any old saves, about to repopulate.
	mSaves.clear();
	mSavesScanned = true;

	// Look at all save files that ScummVM sees for this target.
	for (int slot : SaveIO::listSlots()) {
		Common::Array<uint8_t> data;
		if (!SaveIO::readSlot(slot, data, false)) {
			continue;
		}

		// Skip anything that isn't a G-Engine save (ScummVM saves not made by this engine, corrupt files, etc).
		if (data.size() < 8 || memcmp(data.data(), "GK3!SAVE", 8) != 0) {
			continue;
		}

		// Load in the relevant data.
		PersistState ps(Common::move(data));

		// Read in save header.
		SaveHeader saveHeader;
		saveHeader.OnPersist(ps);

		// Create save summary entry, also loading in the persist header data (which contains save description, location, and score).
		mSaves.emplace_back();
		mSaves.back().slot = slot;
		mSaves.back().filePath = SaveIO::getFileName(slot);
		mSaves.back().saveHeader = saveHeader;
		mSaves.back().persistHeader.OnPersist(ps);
		mSaves.back().isQuickSave = slot == SaveIO::getQuickSaveSlot();
		mSaves.back().isAutosave = slot == SaveIO::getAutosaveSlot();
	}

	// Sort saves based on save date/time, putting earlier saves at the top of the list.
	Common::sort(mSaves.begin(), mSaves.end(), SortSaves());
}

bool SaveManager::SaveInternal(const Common::String &saveDescription, int slot, bool isAutosave) {
	// Save prefs any time the game is saved.
	SavePrefs();

	// Figure out which slot to save to.
	// New saves use the first free slot. The autosave and quick save slots are reserved for those saves.
	if (slot < 0) {
		for (int i = 1; i < SaveIO::getQuickSaveSlot(); ++i) {
			if (i != SaveIO::getAutosaveSlot() && !SaveIO::slotExists(i)) {
				slot = i;
				break;
			}
		}
		if (slot < 0) {
			LOG_ERROR("Failed to save; no free save slots!");
			GUI::displayErrorDialog(_("Failed to save: no free save slots."));
			return false;
		}
	}

	// Persist to memory first, then write the save file in one go.
	PersistState ps;

	// Create the save header. Everything but the save date/time keeps its default value.
	SaveHeader saveHeader;
	SystemUtil::GetTime(saveHeader.year, saveHeader.month, saveHeader.dayOfWeek, saveHeader.day,
						saveHeader.hour, saveHeader.minute, saveHeader.second, saveHeader.milliseconds);

	// Write out the save header.
	saveHeader.OnPersist(ps);

	// Create the persist header.
	PersistHeader persistHeader;
	persistHeader.userDescription = saveDescription;
	persistHeader.location = gLocationManager->GetLocation();
	persistHeader.timeblock = gGameProgress->GetTimeblock().ToString();
	persistHeader.score = gGameProgress->GetScore();
	persistHeader.maxScore = gGameProgress->GetMaxScore();

	// Generate a thumbnail for the save game.
	{
		Texture *screenshot = gRenderer->TakeScreenshotToTexture();

		// We want the screenshot to be 160x120. For 4:3 resolutions, this is no problem.
		// But other aspect ratios would stretch the image, so first crop to roughly 4:3.
		// The window can be any size under ScummVM, so crop whichever dimension is too large.
		uint32_t cropWidth = MIN(screenshot->GetWidth(), (screenshot->GetHeight() / 3) * 4);
		uint32_t cropHeight = MIN(screenshot->GetHeight(), (cropWidth / 4) * 3);
		if (cropWidth > 0 && cropHeight > 0) {
			screenshot->Crop(cropWidth, cropHeight, true);

			// After cropping, resize to thumbnail size.
			screenshot->Resize(160, 120);
		} else {
			// No usable screen contents (e.g. a tiny window): use a black thumbnail.
			delete screenshot;
			screenshot = new Texture(160, 120, Color32::Black);
		}
		persistHeader.thumbnailTexture = Common::ScopedPtr<Texture>(screenshot);
	}

	// The ScummVM thumbnail (used by the launcher and main menu) is the same image.
	SaveIO::setThumbnail(persistHeader.thumbnailTexture->GetPixelData(), persistHeader.thumbnailTexture->GetWidth(),
						 persistHeader.thumbnailTexture->GetHeight(), persistHeader.thumbnailTexture->GetBytesPerPixel());

	// Write out the persist header.
	persistHeader.OnPersist(ps);

	// Set the save format version number to save with.
	ps.setVersion(saveHeader.saveVersion);

	// Persist the ENTIRE game...
	OnPersist(ps);

	// And also persist scene data.
	Scene *scene = gSceneManager->GetScene();
	if (scene != nullptr) {
		scene->OnPersist(ps);

		// Save running sheep scripts.
		gSheepManager->OnPersist(ps);
	}

	// Write the save to the ScummVM save file for this slot.
	if (!SaveIO::writeSlot(slot, ps.GetData(), ps.GetSize(), saveDescription, isAutosave)) {
		LOG_ERROR("Failed to write save file %s!", SaveIO::getFileName(slot).c_str());
		GUI::displayErrorDialog(_("Failed to write the save file."));
		return false;
	}
	LOG_GENERIC("Saved to file %s.", SaveIO::getFileName(slot).c_str());

	// The save list has changed - it will be reread the next time it is needed.
	mSavesScanned = false;
	return true;
}

void SaveManager::StartLoad(int slot) {
	Common::String loadPath = SaveIO::getFileName(slot);

	// Ok, looks like we will actually load this save!
	// Let's unload the current scene to start with a clean slate.
	gSceneManager->UnloadScene([this, loadPath]() {
		// Load everything!
		OnPersist(*mLoadPersistState);
		if (mLoadPersistState->HasFailed()) {
			AbortLoad(mLoadPersistState, loadPath);
			return;
		}

		// If this save was made while changing timeblocks, we need to show the timeblock screen instead of going directly to the gameplay scene.
		if (gGameProgress->IsChangingTimeblock()) {
			gGameProgress->StartTimeblock(gGameProgress->GetTimeblock(), true, nullptr);
			LOG_GENERIC("Loaded save file %s.", loadPath.c_str());
			delete mLoadPersistState;
			mLoadPersistState = nullptr;
		} else {
			// Load the new scene directly in this case.
			gSceneManager->LoadScene(
				gLocationManager->GetLocation(), [this, loadPath]() {
					// Restore the scene state using the save data.
					gSceneManager->GetScene()->OnPersist(*mLoadPersistState);

					// Load running sheep scripts.
					// Do this after scene load, since many running sheeps depend on a scene being loaded.
					if (!mLoadPersistState->HasFailed()) {
						gSheepManager->OnPersist(*mLoadPersistState);
					}
					if (mLoadPersistState->HasFailed()) {
						AbortLoad(mLoadPersistState, loadPath);
						return;
					}

					// Save versions 1-3 did not store any scene state, so actor positions weren't stored in save data.
					// These older save versions rely on Enter being called to ensure actors are positioned correctly.
					if (mLoadPersistState->getVersion() < 4) {
						gSceneManager->GetScene()->Enter();
					}

					// Done with persist state - delete it.
					delete mLoadPersistState;
					mLoadPersistState = nullptr;
					LOG_GENERIC("Loaded save file %s.", loadPath.c_str());
				},
				false);
		}
	});
}

void SaveManager::OnPersist(PersistState &ps) {
	// OK, so the original GK3 had quite an impressive generalized save system. Via RTTI, it would save/load almost every class in the game!
	// This is very cool for a variety of reasons (being able to quick save/load at virtually any moment and get the correct load result).
	//
	// HOWEVER, for simplicities sake, I'm going to go with a less complex approach for now:
	// Just save important progress data and use that to reload the scene.
	GEngine::Instance()->OnPersist(ps);
	gLocationManager->OnPersist(ps);
	gInventoryManager->OnPersist(ps);
	gGameProgress->OnPersist(ps);
	gActionManager->OnPersist(ps);

	// Game timers were added in save version 3 and higher.
	if (ps.getVersion() >= 3) {
		GameTimers::OnPersist(ps);
	}

	// The Sidney UI is somewhat unique in that it actually stores some important state data in there.
	// Maybe its a sign that a "SidneyManager" would make sense? Shrug.
	gGK3UI->GetSidney()->OnPersist(ps);
}

} // namespace GK3
