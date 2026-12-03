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

#include "gk3/Engine/GEngine.h"

#include "common/archive.h"
#include "common/compression/unzip.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/keyboard.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "engines/engine.h"

#include "gk3/gk3.h"
#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Actors/CharacterManager.h"
#include "gk3/Engine/Platform/Clipboard.h"
#include "gk3/Engine/UI/CursorManager.h"
#include "gk3/GK3/DataHelper.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Platform/FileSystem.h"
#include "gk3/GK3/Actors/FootstepManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/GK3/InventoryManager.h"
#include "gk3/Engine/Util/Loader.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/Engine/Platform/OSDialog.h"
#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Util/TextEncoding/TextEncode.h"
#include "gk3/Engine/Input/TextInput.h"
#include "gk3/Engine/Tools/Tools.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/GK3/Actions/VerbManager.h"
#include "gk3/GK3/VideoHelper.h"
#include "gk3/Engine/Rendering/Window.h"

// Includes for all asset types
#include "gk3/GK3/Animation/Animation.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/Rendering/BSP.h"
#include "gk3/Engine/Rendering/BSPLightmap.h"
#include "gk3/GK3/Config.h"
#include "gk3/Engine/UI/Cursor.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/GK3/Animation/GAS.h"
#include "gk3/Engine/Rendering/Model.h"
#include "gk3/GK3/Actions/NVC.h"
#include "gk3/GK3/Scene/SceneAsset.h"
#include "gk3/GK3/Scene/SceneInitFile.h"
#include "gk3/GK3/Animation/Sequence.h"
#include "gk3/Engine/Sheep/SheepScript.h"
#include "gk3/GK3/Audio/Soundtrack.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/GK3/Animation/VertexAnimation.h"

namespace GK3 {

GEngine *GEngine::sInstance = nullptr;

GEngine::GEngine() : mFrameLimiter(g_system, 60) {
	assert(sInstance == nullptr);
	sInstance = this;
}

GEngine::~GEngine() {
	// NOTE: under ScummVM, the engine can be created again after returning to the launcher.
	sInstance = nullptr;
}

Common::Error GEngine::Initialize() {
	// Init report streams, for system logging.
	InitReportStreams();

	// Init Sheep system.
	gSheepManager->Init();

	// Without OpenGL there's no point in loading gigabytes of assets, so find that out first.
	Common::Error error = Window::CheckSupport();
	if (error.getCode() != Common::kNoError) {
		return error;
	}

	// Init asset manager.
	mAssetsInitialized = true;
	error = InitAssetManager();
	if (error.getCode() != Common::kNoError) {
		return error;
	}

	// Initialize renderer. Depends on AssetManager being initialized.
	// After this function executes, the game window will be visible.
	error = gRenderer->Initialize();
	if (error.getCode() != Common::kNoError) {
		return error;
	}
	mRendererInitialized = true;

	// Init tools.
	// Must happen after renderer: setting up 3D graphics switches ScummVM's graphics manager, and imgui callbacks are per graphics manager.
	Tools::Init();

	// Initialize audio.
	if (!gAudioManager->Initialize()) {
		return Common::Error(Common::kAudioDeviceInitFailed);
	}
	mAudioInitialized = true;

	// Init input system.
	gInputManager->Init();

	// Load cursors and use the default one to start.
	// Must happen after barn assets are loaded.
	gCursorManager->Init();
	gCursorManager->UseLoadCursor();

	// Create localizer.
	gLocalizer->Load("STRINGS.TXT");

	// Init verb manager.
	gVerbManager->Init();

	// Load character configs.
	gCharacterManager->Init();

	// Load floor configs.
	gFootstepManager->Init();

	// Init game progress.
	gGameProgress->Init();

	// Init inventory manager.
	gInventoryManager->Init();

	// Init location manager.
	gLocationManager->Init();

	// Create action manager.
	gActionManager->Init();

	// Init debug system.
	Debug::Init();
	mInitialized = true;

	// INIT DONE! Move on to starting the game flow: company logos, intro movie, title screen.
	// If a save was picked in the ScummVM launcher (or with --save-slot), load it instead.
	int saveSlot = ConfMan.getInt("save_slot");
	if (saveSlot != -1) {
		error = g_engine->loadGameState(saveSlot);
		if (error.getCode() != Common::kNoError) {
			return error;
		}
	}
	// In demo mode, show the title screen. Normal game shows opening movies.
	else if (mDemoMode) {
		ShowTitleScreen();
	} else // not demo
	{
		ShowOpeningMovies();
	}

	/*
	TODO: This code allows writing out a vertex animation's frames as individual OBJ files.
	TODO: Maybe move this to some exporter class or something?
	Model* gabMod = mAssetManager.LoadModel("GAB.MOD");
	gabMod->WriteToObjFile("GAB.OBJ");

	GKActor* actor = new GKActor("GAB");
	actor->GetMeshRenderer()->SetModel(gabMod);

	VertexAnimation* anim = mAssetManager.LoadVertexAnimation("GAB_GABWALK.ACT");
	for(int i = 0; i < anim->GetFrameCount(); ++i)
	{
		actor->SampleAnimation(anim, i);
		actor->GetMeshRenderer()->GetModel()->WriteToObjFile(Common::String::format("GAB_%d.OBJ", i));
	}
	*/
	return Common::kNoError;
}

void GEngine::Shutdown() {
	// This can run after a failed Initialize, so only tear down what was set up.
	// Save prefs while ScummVM services are still available.
	if (mInitialized) {
		gSaveManager->SavePrefs();
	}

	// Shutdown scene manager (unloads scene and deletes all actors).
	// Actors only exist once the renderer is up.
	if (mRendererInitialized) {
		gSceneManager->Shutdown();
	}

	// Scenes and videos may have left the mouse locked (and hidden); give it back to ScummVM.
	gInputManager->Shutdown();

	// Even though asset manager is initialized first...
	// We want to shut it down earlier b/c its assets may need to destroy data in the rendering/audio systems.
	if (mAssetsInitialized) {
		gAssetManager->Shutdown();
	}

	if (mRendererInitialized) {
		gRenderer->Shutdown();
	}

	// Shutdown tools (does nothing if they were never initialized).
	Tools::Shutdown();

	if (mAudioInitialized) {
		gAudioManager->Shutdown();
	}

	mAssetsInitialized = false;
	mRendererInitialized = false;
	mAudioInitialized = false;
	mInitialized = false;
}

void GEngine::Run() {
	// Must be after graphics are initialized.
	mFrameLimiter.initialize();

	// Loop until ScummVM asks us to quit or return to the launcher.
	while (!::Engine::shouldQuit()) {
		// Our main loop: inputs, updates, outputs.
		// First, poll inputs and pump OS events.
		ProcessInput();

		// Update application state (including game state).
		Update();

		// Render outputs to reflect updated game state.
		GenerateOutputs();

		// Check whether we need a scene change.
		gSceneManager->UpdateLoading();

		// Frame is done, do any save or loads actions now.
		// First, see if a quick save or quick load are desired.
		gSaveManager->HandleQuickSaveQuickLoad();

		// Then, process any save/load that was registered this frame (including the very recent quick save/load).
		gSaveManager->HandlePendingSavesAndLoads();

		// OK, this frame is done!
		++mFrameNumber;
	}
}

void GEngine::Quit() {
	::Engine::quitGame();
}

void GEngine::StartGame() const {
	if (mDemoMode) {
		// Demo mode - load to Day 2, 12P at CSE.
		Timeblock timeblock("212P");
		gGameProgress->SetTimeblock(timeblock);

		gGK3UI->ShowTimeblockScreen(timeblock, 5.0f, false, []() {
			gSceneManager->LoadScene("CSE");
		});
	} else {
		// Not demo mode - load to Day 1, 10AM in R25.
		Timeblock timeblock("110A");
		gGameProgress->SetTimeblock(timeblock);

		gGK3UI->ShowTimeblockScreen(timeblock, 5.0f, false, []() {
			gSceneManager->LoadScene("R25");
		});
	}
}

void GEngine::OnPersist(PersistState &ps) {
	ps.Xfer(mFrameNumber);
	ps.Xfer(mTimeMultiplier);
	ps.Xfer(mDemoMode);
}

void GEngine::InitReportStreams() {
	// Seems to be for tracking resource usage, but I haven't ever seen anything written to it.
	ReportStream &resTrack = gReportManager->GetReportStream("ResTrack");
	resTrack.AddOutput(ReportOutput::File);
	resTrack.AddContent(ReportContent::AllButDateMachineUser);
	resTrack.SetFilePath("ResTrack.log");
	resTrack.SetFileTruncate(true);

	// Despite the name, I only ever see asset load/unload messages written to this stream.
	ReportStream &gengine = gReportManager->GetReportStream("GEngine");
	gengine.AddOutput(ReportOutput::Debugger | ReportOutput::SharedMemory | ReportOutput::Console);
	gengine.AddContent(ReportContent::Content);

	// A stream for ???.
	ReportStream &pathFileMgr = gReportManager->GetReportStream("PathFileMgr");
	pathFileMgr.AddOutput(ReportOutput::Debugger | ReportOutput::SharedMemory);
	pathFileMgr.AddContent(ReportContent::Content);

	// A stream for logging barn file loading/unloading.
	ReportStream &barnFileMgr = gReportManager->GetReportStream("BarnFileMgr");
	barnFileMgr.AddOutput(ReportOutput::Debugger | ReportOutput::SharedMemory);
	barnFileMgr.AddContent(ReportContent::Content);

	// A stream that ostensibly logs game logic messages. But I've never seen anything written to it!
	ReportStream &gameLogic = gReportManager->GetReportStream("GameLogic");
	gameLogic.AddOutput(ReportOutput::Debugger | ReportOutput::SharedMemory | ReportOutput::Console);
	gameLogic.AddContent(ReportContent::AllButDateMachineUser);

	// GK3 internally creates this "Status" stream, but I've never seen anything get written to it.
	// No idea what it's used for, if anything.
	ReportStream &status = gReportManager->GetReportStream("Status");
	status.AddOutput(ReportOutput::Debugger | ReportOutput::SharedMemory | ReportOutput::Console);
	status.AddContent(ReportContent::Content);
}

Common::Error GEngine::InitAssetManager() {
	// The data directory is not probed for: ScummVM already put the game directory (and its Data folder) in SearchMan.
	// The locale to use is determined by the language of the detected game.
	DataDirectory dataDirectory;
	DataHelper::GetDataDirectoryToUse(dataDirectory);
	Localizer::SetLocale(dataDirectory.localeName, dataDirectory.localePrefix);

	// Engine data (shaders, data tables) is shipped in "gk3.dat", a zip that is flattened so its "Assets/..." entries are found by their plain names.
	// It is mounted above the game directory, so stray files with the same names there can't replace it.
	Common::Archive *engineData = Common::makeZipArchive("gk3.dat", true);
	if (engineData == nullptr) {
		warning("Could not find or open gk3.dat");
		return Common::Error(Common::kNoGameDataFoundError, Common::convertFromU32String(_("gk3.dat is missing. Place it in the ScummVM extra path or the game directory.")));
	}
	SearchMan.add("gk3.dat", engineData, 5);

	// A high-resolution texture pack can be placed in a "HiResTextures" folder in the game directory.
	// Loose files take precedence over barn assets, so mounting it at a higher priority than the game directory lets it override them.
	Common::FSNode hiResDirectory = Common::FSNode(ConfMan.getPath("path")).getChild("HiResTextures");
	if (hiResDirectory.exists() && hiResDirectory.isDirectory()) {
		SearchMan.addDirectory("gk3-hires", hiResDirectory, 10, 1);
	}

	// Register expected extensions for various asset types.
	AssetNameResolver assetNameResolver;
	assetNameResolver.AddTypeExtension<Audio>(".WAV");
	assetNameResolver.AddTypeExtension<Soundtrack>(".STK");
	assetNameResolver.AddTypeExtension<Animation>(".YAK", "yak");
	assetNameResolver.AddTypeExtension<Model>(".MOD");
	assetNameResolver.AddTypeExtension<Texture>(".BMP");
	assetNameResolver.AddTypeExtension<GAS>(".GAS");
	assetNameResolver.AddTypeExtension<Animation>(".ANM");
	assetNameResolver.AddTypeExtension<Animation>(".MOM", "mom");
	assetNameResolver.AddTypeExtension<VertexAnimation>(".ACT");
	assetNameResolver.AddTypeExtension<Sequence>(".SEQ");
	assetNameResolver.AddTypeExtension<SceneInitFile>(".SIF");
	assetNameResolver.AddTypeExtension<SceneAsset>(".SCN");
	assetNameResolver.AddTypeExtension<NVC>(".NVC");
	assetNameResolver.AddTypeExtension<BSP>(".BSP");
	assetNameResolver.AddTypeExtension<BSPLightmap>(".MUL");
	assetNameResolver.AddTypeExtension<SheepScript>(".SHP");
	assetNameResolver.AddTypeExtension<Cursor>(".CUR");
	assetNameResolver.AddTypeExtension<Font>(".FON");
	assetNameResolver.AddTypeExtension<TextAsset>(".TXT");
	assetNameResolver.AddTypeExtension<Config>(".CFG");

	// In GK3, a valid asset extension must be exactly 3 characters - .BMP and .ACT are valid, .JSON would not be.
	// This is important because, unfortunately, some GK3 asset names include periods (e.g PREP.HEDGE) and we don't want those to be mistaken for the asset extension.
	assetNameResolver.SetHasValidExtensionCallback([](const Common::String &assetName) -> bool {
		int lastIndex = assetName.size() - 1;
		return lastIndex > 3 && assetName[lastIndex - 3] == '.';
	});

	// Tell asset manager to use this asset name resolver.
	gAssetManager->SetAssetNameResolver(assetNameResolver);

	// See if the demo barn is present. If so, we'll load the game in demo mode.
	mDemoMode = gAssetManager->LoadAssetArchive("Gk3demo.brn");

	// For simplicity right now, let's just load all barns at once.
	if (!mDemoMode) {
		Common::Array<Common::String> requiredBarns = {
			"ambient.brn",
			"common.brn",
			"core.brn",
			"day1.brn",
			"day2.brn",
			"day3.brn",
			"day23.brn",
			"day123.brn"};
		for (auto &barn : requiredBarns) {
			if (!gAssetManager->LoadAssetArchive(barn)) {
				warning("Could not load barn %s", barn.c_str());
				return Common::Error(Common::kNoGameDataFoundError, barn.c_str());
			}
		}

		// Official localized versions of the game also came with a Barn called "override.brn". This barn contains assets that override ordinary assets.
		// Try to load this, but since it's optional, it shouldn't show an error message.
		gAssetManager->LoadAssetArchive("override.brn", AssetManager::kOverrideBarnPriority);

		// If Polish locale, load "pl.brn" which contains all the Polish overrides for the entire game.
		// Similar to "overrides.brn" for other languages.
		if (dataDirectory.localeName == "pl") {
			gAssetManager->LoadAssetArchive("pl.brn", AssetManager::kOverrideBarnPriority);
		}
	}

	// Register asset processors.
	if (dataDirectory.localeName.equalsIgnoreCase("RU")) {
		// The Russian version of the game has its text assets encoded using the Windows-1251 code page.
		// In order to use them, we need to convert them to UTF-8 as they are being loaded.
		auto convertRussianToUtf8Function = [](AssetData &assetData) {
			uint8_t *newText = TextEncode::Cp1251ToUtf8(assetData.bytes.get(), assetData.length, assetData.length);
			assetData.bytes.reset(newText);
		};
		gAssetManager->SetAssetOnLoadProcessor("TXT", convertRussianToUtf8Function);
		gAssetManager->SetAssetOnLoadProcessor("FON", convertRussianToUtf8Function);
		gAssetManager->SetAssetOnLoadProcessor("YAK", convertRussianToUtf8Function);
		gAssetManager->SetAssetOnLoadProcessor("HTML", convertRussianToUtf8Function);
		gAssetManager->SetAssetOnLoadProcessor("HTM", convertRussianToUtf8Function);
	} else {
		// Even though EFIGS Extended ASCII with Windows-1252 code page is pretty similar to UTF-8, it isn't exactly the same.
		// To avoid some issues with logic that expects UTF-8 internally, we need to convert to UTF-8 here.
		auto convertEFIGSToUtf8Function = [](AssetData &assetData) {
			uint8_t *newText = TextEncode::Cp1252ToUtf8(assetData.bytes.get(), assetData.length, assetData.length);
			assetData.bytes.reset(newText);
		};
		gAssetManager->SetAssetOnLoadProcessor("TXT", convertEFIGSToUtf8Function);
		gAssetManager->SetAssetOnLoadProcessor("FON", convertEFIGSToUtf8Function);
		gAssetManager->SetAssetOnLoadProcessor("YAK", convertEFIGSToUtf8Function);
		gAssetManager->SetAssetOnLoadProcessor("HTML", convertEFIGSToUtf8Function);
		gAssetManager->SetAssetOnLoadProcessor("HTM", convertEFIGSToUtf8Function);
	}

	// Register asset extractors.
	gAssetManager->SetAssetExtractor("BMP", [](AssetExtractData &assetExtractData) -> bool {
		Texture tex(assetExtractData.assetName, AssetScope::Manual);
		tex.Load(assetExtractData.assetData);
		tex.WriteToFile(assetExtractData.outputPath);
		return true;
	});
	gAssetManager->SetAssetExtractor("SHP", [](AssetExtractData &assetExtractData) -> bool {
		if (SheepScript::IsSheepDataCompiled(assetExtractData.assetData.bytes.get(), assetExtractData.assetData.length)) {
			// If sheep asset is compiled, we need to decompile it to get any useful data.
			SheepScript script(assetExtractData.assetName, AssetScope::Manual);
			script.Load(assetExtractData.assetData);
			script.Decompile(assetExtractData.outputPath);
			return true;
		}
		return false;
	});

	return Common::kNoError;
}

void GEngine::ShowOpeningMovies() {
	// Play opening movie.
	gGK3UI->GetVideoPlayer()->Play("Sierra", true, true, [this]() {
		// On first launch of game, show the intro movie before the title screen.
		// Otherwise, go straight to the title screen.
		if (gSaveManager->GetRunCount() <= 1) {
			// Some localizations (e.g. Italian) caption the intro movie with INTRO.YAK.
			VideoHelper::PlayVideoWithCaptions("intro", [this]() {
				ShowTitleScreen();
			});
		} else {
			ShowTitleScreen();
		}
	});
}

void GEngine::ShowTitleScreen() {
	// Make sure all background loading completes before showing title screen.
	// (not 100% technically necessary, this is just a good "airlock" to ensure all stuff is loaded)
	Loader::DoAfterLoading([]() {
		gGK3UI->ShowTitleScreen();
	});
}

void GEngine::ProcessInput() {
	// Poll for events and feed them to the input manager and text input.
	Common::Event event;
	while (g_system->getEventManager()->pollEvent(event)) {
		gInputManager->OnEvent(event);

		switch (event.type) {
		case Common::EVENT_KEYDOWN: {
			// Ignore if tool overlay is eating keyboard inputs.
			if (Tools::EatingKeyboardInputs()) {
				break;
			}

			TextInput *textInput = gInputManager->GetTextInput();
			bool ctrl = (event.kbd.flags & Common::KBD_CTRL) != 0;

			// When a text input is active, controls for manipulating text and cursor pos.
			switch (event.kbd.keycode) {
			case Common::KEYCODE_BACKSPACE:
				if (textInput != nullptr) {
					textInput->DeletePrev();
				}
				break;
			case Common::KEYCODE_DELETE:
				if (textInput != nullptr) {
					textInput->DeleteNext();
				}
				break;
			case Common::KEYCODE_LEFT:
				if (textInput != nullptr) {
					textInput->MoveCursorBack();
				}
				break;
			case Common::KEYCODE_RIGHT:
				if (textInput != nullptr) {
					textInput->MoveCursorForward();
				}
				break;
			case Common::KEYCODE_HOME:
				if (textInput != nullptr) {
					textInput->MoveCursorToStart();
				}
				break;
			case Common::KEYCODE_END:
				if (textInput != nullptr) {
					textInput->MoveCursorToEnd();
				}
				break;

			// Ctrl + C: Copy text from text input.
			// Ctrl + X: Cut text from text input.
			// Ctrl + V: Paste text into text input.
			case Common::KEYCODE_c:
				if (ctrl && textInput != nullptr) {
					Clipboard::SetClipboardText(textInput->GetText().c_str());
				}
				break;
			case Common::KEYCODE_x:
				if (ctrl && textInput != nullptr) {
					Clipboard::SetClipboardText(textInput->GetText().c_str());
					textInput->SetText("");
				}
				break;
			case Common::KEYCODE_v:
				if (ctrl && textInput != nullptr) {
					textInput->Insert(Clipboard::GetClipboardText());
				}
				break;
			default:
				break;
			}

			// Typed characters: ascii is a Unicode codepoint. Skip control chars and Ctrl shortcuts.
			if (textInput != nullptr && !ctrl) {
				uint32 ch = event.kbd.ascii;
				if (ch >= 32 && ch != 127) {
					Common::U32String typed;
					typed += static_cast<Common::u32char_type_t>(ch);
					textInput->Insert(typed.encode(Common::kUtf8).c_str());
				}
			}
			break;
		}

		case Common::EVENT_SCREEN_CHANGED: {
			Window::OnScreenChanged();
			break;
		}

		// Quit/return-to-launcher is handled by the main loop via shouldQuit().
		default:
			break;
		}
	}

	// Update the input manager.
	// Marks switch from "last frame values" to "current frame values".
	gInputManager->Update();

	// If the UI system can receive mouse input, update UI mouse input.
	if (!Tools::EatingKeyboardInputs() && !gInputManager->IsMouseLocked() && (!gActionManager->IsActionPlaying() || mAllowInteractDuringActions) && !Loader::IsLoading()) {
		UICanvas::UpdateMouseInput();
	}
}

void GEngine::Update() {
	// Wait out the rest of the frame (if vsync isn't doing it), then calculate delta time.
	// Very large deltas (after a hitch) are clamped so the game doesn't jump ahead.
	mFrameLimiter.delayBeforeSwap();
	float deltaTime = MIN(mFrameLimiter.startFrame() / 1000.0f, 0.05f);

	if (!Loader::IsLoading()) {
		// Update game logic.
		UpdateGameWorld(deltaTime * mTimeMultiplier);

		// Perform any pending action skips.
		gActionManager->PerformPendingActionSkip();
	}

	// Update cursor based on high-level game state.
	// If loading or playing an action, the load/wait cursors are higher priority than anything else.
	if (Loader::IsLoading()) {
		gCursorManager->UseLoadCursor();
	} else if (gActionManager->IsActionPlaying() && !mAllowInteractDuringActions) {
		gCursorManager->UseWaitCursor();
	} else if (gCursorManager->IsUsingWaitCursor()) {
		gCursorManager->UseDefaultCursor();
	}

	// Update location system.
	gLocationManager->Update();

	// Also update audio system (before or after game logic?)
	gAudioManager->Update(deltaTime);

	// Update cursors.
	gCursorManager->Update(deltaTime);

	// Update debug visualizations.
	Debug::Update(deltaTime);

	// Update tools.
	Tools::Update();
}

void GEngine::UpdateGameWorld(float deltaTime) {
	// Update the scene.
	gSceneManager->Update(deltaTime);

	// Update timers.
	Timers::Update(deltaTime);
}

void GEngine::GenerateOutputs() {
	if (gSceneManager->IsSceneLoading()) {
		return;
	}

	// Clear screen.
	gRenderer->Clear();

	// Render the game scene.
	gRenderer->Render();

	// Render any tools over the game scene.
	Tools::Render();

	// Present the final result to screen.
	gRenderer->Present();
}

} // namespace GK3
