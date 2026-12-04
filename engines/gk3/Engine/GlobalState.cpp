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

#include "gk3/Engine/GlobalState.h"

#include "gk3/saveload.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/Engine/Rendering/Graphics/GAPI.h"
#include "gk3/Engine/Rendering/Material.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/UI/CursorManager.h"
#include "gk3/Engine/UI/Tooltip.h"
#include "gk3/Engine/Util/Loader.h"
#include "gk3/Engine/Util/Timers.h"
#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/GK3/Actions/VerbManager.h"
#include "gk3/GK3/Actors/CharacterManager.h"
#include "gk3/GK3/Actors/DialogueManager.h"
#include "gk3/GK3/Actors/FootstepManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/GameTimers.h"
#include "gk3/GK3/HintManager.h"
#include "gk3/GK3/InventoryManager.h"
#include "gk3/GK3/Layers/LayerManager.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/GK3/Mechanisms/LaserHead.h"
#include "gk3/GK3/Scene/Scene.h"
#include "gk3/GK3/Scene/SceneFunctions.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/GK3/UI/GPSOverlay.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyUtil.h"

namespace GK3 {

void CreateGlobalState() {
	gReportManager = new ReportManager();
	gLocalizer = new Localizer();
	gAssetManager = new AssetManager();
	gSaveManager = new SaveManager();
	gRenderer = new Renderer();
	gAudioManager = new AudioManager();
	gInputManager = new InputManager();
	gSheepManager = new SheepManager();
	gCursorManager = new CursorManager();
	gVerbManager = new VerbManager();
	gLocationManager = new LocationManager();
	gInventoryManager = new InventoryManager();
	gHintManager = new HintManager();
	gGameProgress = new GameProgress();
	gFootstepManager = new FootstepManager();
	gCharacterManager = new CharacterManager();
	gDialogueManager = new DialogueManager();
	gActionManager = new ActionManager();
	gLayerManager = new LayerManager();
	gSceneManager = new SceneManager();
	gGK3UI = new GK3UI();
}

void DestroyGlobalState() {
	// State that lives outside of the global managers.
	SaveIO::resetThumbnail();
	Timers::Reset();
	GameTimers::Reset();
	Loader::Reset();
	Tooltip::ResetState();
	Scene::ResetState();
	SceneFunctions::ResetState();
	LaserHead::ResetState();
	SidneyUtil::ResetState();
	GPSOverlay::ResetState();
	Debug::ResetState();
	Material::ResetState();

	gGK3UI->Reset();
	delete gGK3UI;
	gGK3UI = nullptr;
	delete gSceneManager;
	gSceneManager = nullptr;
	delete gLayerManager;
	gLayerManager = nullptr;
	delete gActionManager;
	gActionManager = nullptr;
	delete gDialogueManager;
	gDialogueManager = nullptr;
	delete gCharacterManager;
	gCharacterManager = nullptr;
	delete gFootstepManager;
	gFootstepManager = nullptr;
	delete gGameProgress;
	gGameProgress = nullptr;
	delete gHintManager;
	gHintManager = nullptr;
	delete gInventoryManager;
	gInventoryManager = nullptr;
	delete gLocationManager;
	gLocationManager = nullptr;
	delete gVerbManager;
	gVerbManager = nullptr;
	delete gCursorManager;
	gCursorManager = nullptr;
	delete gSheepManager;
	gSheepManager = nullptr;
	delete gInputManager;
	gInputManager = nullptr;
	delete gAudioManager;
	gAudioManager = nullptr;
	delete gRenderer;
	gRenderer = nullptr;
	delete gSaveManager;
	gSaveManager = nullptr;
	delete gAssetManager;
	gAssetManager = nullptr;
	delete gLocalizer;
	gLocalizer = nullptr;
	delete gReportManager;
	gReportManager = nullptr;

	Texture::DestroyDefaultTextures();
	GAPI::Unset();
}

} // namespace GK3
