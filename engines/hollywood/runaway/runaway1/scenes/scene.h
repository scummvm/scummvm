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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE_H

#include "hollywood/hotspots.h"
#include "hollywood/resource.h"
#include "hollywood/runaway/runaway1/animation.h"
#include "hollywood/runaway/runaway1/audio.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway1/inventory.h"
#include "hollywood/runaway/runaway1/navigation.h"
#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway1/saveload.h"
#include "hollywood/runaway/runaway1/scenes/scene_data.h"
#include "hollywood/runaway/runaway1/sequence.h"
#include "hollywood/runaway/runaway1/speech.h"
#include "hollywood/scene_text_store.h"

namespace Hollywood {

class RunawayScene : public RunawayPresentation, public HotspotSource {
public:
	struct Transition {
		uint16 scene = 0; // Preserve entry substates, e.g. 2020..2023, until dispatch.
		Common::Point position;
		byte facing = 3;
		bool door = false;
	};
	virtual ~RunawayScene() {}
	virtual bool load(uint16 entryScene) = 0;
	virtual void start(uint32 now) = 0;
	virtual void resume() = 0;
	virtual bool refreshLanguage() { return true; }
	const Transition &transition() const { return _transition; }
	virtual void click(Common::Point mouse, RunawayVerb verb, byte item) = 0;
	virtual bool canSkipExit(byte hotspot) const { return false; }
	virtual void skipExit(byte hotspot) {}
	virtual void waitForExitClick(uint32 now) {}
	virtual void update(uint32 now, int scrollDirection, bool inventoryOpen) = 0;
	virtual void draw() = 0;
	virtual void setCameraX(int x) = 0;
	virtual int cameraX() const { return 0; }
	virtual int roomWidth() const = 0;
	virtual Graphics::ManagedSurface &screen() = 0;
	byte hotspotAt(Common::Point mouse) const override = 0;
	virtual bool hasVerbControls() const { return true; }
	// Cursor tile 3 is talk, 4..7 are exit arrows; zero keeps the usual verbs.
	virtual byte actionCursor(byte hotspot) const { return 0; }
	virtual bool preferLook(byte hotspot) const { return false; }
	// Exit arrows alternate with look or use; walk means the arrow cannot be toggled.
	virtual RunawayVerb alternateVerb(byte hotspot) const { return kVerbLook; }
	virtual bool isWalkHotspot(byte hotspot) const { return false; }
	virtual Common::U32String actionCaption(byte hotspot, RunawayVerb verb, byte item) const = 0;
	const Common::U32String &committedCaption() const { return _caption; }
	void refreshActionCaption();
	virtual const Common::U32String &subtitle() const = 0;
	virtual byte subtitleColor() const { return 11; }
	virtual bool busy() const = 0;
	virtual bool speaking() const = 0;
	virtual byte speechFrame() const { return 0; }
	virtual void skipSpeech() = 0;
	virtual const Common::Array<Common::U32String> &dialogueChoices() const { return _noChoices; }
	virtual void chooseDialogue(uint choice) {}
	virtual bool playingVideo() const { return false; }
	virtual bool inventoryPresentation() const { return false; }
	// A scene can override the inventory portrait during an item action.
	virtual byte inventoryFrame() const { return 0xff; }
	virtual byte inventorySpeechPose() const { return 0; }
	virtual void skipVideo() {}
	virtual void sayInventory(const RunawayInventory::Reply &reply) = 0;
	virtual bool escaped() const { return false; }
	virtual bool canSave() const { return false; }
	virtual void captureState(RunawaySaveState &state) const {}
	// Prepare a replacement scene without changing shared inventory or audio.
	virtual bool restoreState(const RunawaySaveState &state, uint32 now, bool entering = false) { return false; }
	virtual void setOptions(bool antialias, bool fastScrolling) = 0;
	void setRestoredContent(bool enabled) { _restoredContent = enabled; }

protected:
	void setActionCaption(byte hotspot, RunawayVerb verb, byte item);
	Common::U32String hotspotName(byte id) const override { return Common::U32String(); }
	void skipPresentation(uint32 now) override final { skipVideo(); }
	void skipPresentationSpeech(uint32 now) override final { skipSpeech(); }

	Common::Array<Common::U32String> _noChoices;
	Common::U32String _caption;
	uint16 _entryScene = 0;
	Transition _transition;
	bool _restoredContent = false;

private:
	byte _captionHotspot = 0, _captionItem = 0;
	RunawayVerb _captionVerb = kVerbWalk;
};

class RunawayStrings;
struct RunawayHotspot;

// Shared walking, rendering and interaction for the numbered rooms.
class RunawayRoomScene : public RunawayScene {
public:
	bool refreshLanguage() override;
	RunawayRoomScene(RunawayAudio &audio, RunawayInventory &inventory, const RunawayStrings &strings, RunawayGameType game);
	bool load(uint16 entryScene) override;
	void start(uint32 now) override;
	void resume() override;
	void click(Common::Point mouse, RunawayVerb verb, byte item) override;
	bool canSkipExit(byte id) const override;
	void skipExit(byte id) override;
	void waitForExitClick(uint32 now) override;
	void update(uint32 now, int scrollDirection, bool inventoryOpen) override;
	void draw() override;
	void setCameraX(int x) override;
	int cameraX() const override { return _camera.x; }
	int roomWidth() const override { return _background.w; }
	Graphics::ManagedSurface &screen() override { return _screen; }
	byte hotspotAt(Common::Point mouse) const override;
	byte actionCursor(byte id) const override;
	bool preferLook(byte id) const override;
	bool isWalkHotspot(byte id) const override;
	Common::U32String actionCaption(byte hotspot, RunawayVerb verb, byte item) const override;
	const Common::U32String &subtitle() const override;
	byte subtitleColor() const override { return _sequence.active() ? _sequence.subtitleColor() : _speech.subtitleColor(); }
	bool busy() const override { return _sequence.active() || _inventory.handling() || presentingPickup() || _headMovement.active() || _pendingHotspot != 0 || _transition.scene || _hospitalExit.scene || _arrivalFacing != 0xff || _roomAction || _conversation || _reviewingDesertPlan || speaking(); }
	bool inventoryPresentation() const override { return _reviewingDesertPlan || presentingPickup(); }
	byte inventoryFrame() const override;
	byte inventorySpeechPose() const override { return _lineIndex < _lines.size() ? _lines[_lineIndex].inventoryPose : 0; }
	bool speaking() const override { return _sequence.active() ? !_sequence.subtitle().empty() : _preparingSpeech || !_speech.subtitle().empty(); }
	byte speechFrame() const override { return _sequence.active() ? _sequence.speechFrame() : _preparingSpeech ? 0 : _speech.frame(_now); }
	bool playingVideo() const override { return _sequence.active(); }
	void skipVideo() override { _sequence.skip(); }
	bool escaped() const override { return _chapterComplete; }
	void skipSpeech() override;
	void sayInventory(const RunawayInventory::Reply &reply) override;
	const Common::Array<Common::U32String> &dialogueChoices() const override { return _choices; }
	void chooseDialogue(uint choice) override;
	// The hangar contest's animation progress is transient, like a room action.
	bool canSave() const override { return !busy() && !_walkPath.active() && _desert.guard != 1; }
	void captureState(RunawaySaveState &state) const override;
	bool restoreState(const RunawaySaveState &state, uint32 now, bool entering = false) override;
	void setOptions(bool antialias, bool fastScrolling) override { _antialias = antialias; _fastScrolling = fastScrolling; }

protected:
	enum ObjectState { kUnexamined, kIdentified, kTaken };
	enum ActionResult { kUnhandled, kHandled, kBackgroundChanged };
	struct AnimationFootstep {
		constexpr AnimationFootstep(byte frameNumber, int16 position, byte loudness = 100) :
			frame(frameNumber), x(position), volume(loudness) {}
		byte frame;
		int16 x;
		byte volume;
	};

	virtual bool loadCustomResources() { return true; }
	virtual bool loadBackground();
	virtual bool applyCustomBackgroundPatches() { return true; }
	virtual void applyCustomHotspotState() {}
	virtual void prepareCustomGameplayLoop() {}
	virtual void runCustomEntrySequence() {}
	virtual void advanceCustomGameplayLoop(uint32 delta) {}
	virtual void drawCustomBackgroundComposite(Graphics::ManagedSurface &viewport) {}
	virtual void drawCustomForegroundComposite(Graphics::ManagedSurface &viewport) {}
	virtual ActionResult dispatchCustomSceneAction(uint16 action) { return kUnhandled; }
	virtual byte defaultItemAction(byte item, byte hotspot) const { return 1; }
	// Return true when the scene handles the reply after Brian's dialogue choice.
	virtual bool handleCustomDialogueReply() { return false; }
	virtual void handleCustomDialogueChoice(byte effect) {}
	virtual void runCustomDialogueIntro() {}
	virtual void finishCustomConversation() {}
	virtual void resumeAmbientAudio(bool entering);
	virtual void stopAmbientSpeech() {}
	virtual bool prepareSpeech(byte speaker) { return true; }
	virtual void runExitSideEffectsAfterLoop() {}
	virtual void updateActor(uint elapsed, int scrollDirection, bool inventoryOpen);
	virtual void findWalkPath(Common::Point target);
	virtual void adjustWalkWaypoint(Common::Point from, RunawayWalkWaypoint &waypoint) const {}
	virtual int sceneViewportYOffset() const;

	virtual uint sceneResourceNumber() const { return (_room % 1000) / 10; }
	virtual uint sceneTextNumber() const { return finaleChapter() ? (_room - 2000) / 10 : _room / 10; }
	virtual bool loadWalkMap();
	virtual bool usesAlternateActor() const { return true; }
	virtual byte initialActorFacing() const { return 3; }
	virtual void setupActorDepth(RunawayActor::RenderParams &params) const {}
	virtual bool drawCustomComposite(Graphics::ManagedSurface &viewport) { return false; }
	virtual bool shouldDrawActor() const { return true; }
	virtual bool shouldFollowCamera() const { return shouldDrawActor() && (!drawingRoomAnimation() || !_actionHidesActor); }
	virtual bool roomAnimationInForeground() const { return false; }
	virtual bool shouldUpdateActor() const { return true; }
	virtual bool canWalkDuringSpeech() const { return false; }
	virtual bool shouldPlayGameplayClickPath() const { return true; }
	virtual int8 customizeSceneActionApproach(byte id, bool use, byte item, int8 approach) const { return approach; }
	// Accept the adjusted target without the shared floor-mask adjustment.
	virtual bool adjustCustomWalkTargetToFloorMask(Common::Point &target) const { return false; }
	// Return true when a scene sequence owns this frame's action updates.
	virtual bool updateCustomSequence() { return false; }
	virtual void finishCustomAnimation(uint16 action) {}
	virtual void handleAnimationFrameHook() {}
	virtual void finishCustomFilm() {}
	virtual uint16 dialoguePlayerCue() const { return 80; }
	virtual uint16 dialogueResponseCue() const { return 90; }
	virtual uint16 dialogueCue(byte choice, bool response) const { return response ? dialogueResponseCue() : dialoguePlayerCue(); }

	bool enterRoom(uint16 room, Common::Point position, byte facing);
	bool loadForeground(uint layer, uint chunk, bool pixels = false);
	void drawForeground(Graphics::ManagedSurface &viewport, uint layer);
	virtual void drawRoomAnimation(Graphics::ManagedSurface &viewport);
	void drawAmbientAnimations(Graphics::ManagedSurface &viewport, const RunawayAnimation *animations, uint count);
	bool rebuildBackground();
	bool applyPatch(uint chunk);
	void updateMaps();
	void walkTo(Common::Point target, byte facing = 0xff, bool scripted = false, bool reserved = false, bool stop = true);
	void arrive();
	void execute(uint16 action, bool headMoved = false);
	bool beginActionHeadMovement(uint16 action);
	void beginHeadMovement(uint16 nextAction, RunawayHeadMovement::Direction direction, uint16 hold = 2);
	void returnHeadToCenter(uint16 nextAction = 0);
	void executeItemAction(uint16 action);
	const RunawayItemAction *restoredItemAction(byte item, byte hotspot) const;
	void useItem(byte item, byte hotspot);
	void say(uint16 cue, byte variation = 0, bool global = false, byte speaker = 0, byte color = 0);
	void say(const SceneTextStore &text, const SceneSpeechCue &speech, bool global, byte speaker = 0, byte color = 0);
	void showLine();
	void advanceLine();
	void pickUp(byte item, uint16 cue = 0xffff, byte variation = 0, bool global = false, byte before = 0xff, uint16 effect = 0);
	void addInventoryItem(byte item);
	bool presentingPickup() const { return _lineIndex < _lines.size() && _lines[_lineIndex].inventory; }
	void changeFloor(bool upper, Common::Point position);
	void updateCamera();
	void followCamera(Common::Point camera);
	// Most rooms lock the vertical view, including during scripted pans.
	virtual void setCameraY(int y) {}
	void beginRoomAnimation(uint16 action, uint chunk, uint frames, const byte *order = nullptr, uint count = 0, bool hideActor = true, uint frameDuration = 80);
	void beginActorAnimation(uint16 action, uint bank, uint frames, uint count = 0, uint frameDuration = 60);
	void beginAnimation(uint16 action, uint frames, const byte *order, uint count, bool hideActor, uint frameDuration);
	void beginRoomAnimationRange(uint16 action, uint chunk, uint frames, uint first, uint last, bool hideActor = true, uint frameDuration = 80);
	void holdRoomAnimation(uint16 action, uint chunk, uint frames, uint frame, bool hideActor = true);
	void loopRoomAnimationDuringSpeech(uint16 action, uint chunk, uint frames, uint first, uint last, bool hideActor = true);
	void setRoomAnimationOverlay(uint chunk, uint frames, const byte *order, uint count);
	bool drawingRoomAnimation() const { return !_actionUsesActor && _roomAction && !_actionFrames.empty() && (_actionHoldSpeech || _actionParallel || !speaking()) && (_actionParallel || !_walkPath.active()); }
	void updateRoomAnimation();
	void playAnimationFootsteps(uint frame, byte surface, const AnimationFootstep *steps, uint count);
	virtual float actorHeight() const { return 455; }
	virtual float actorWalkScale() const { return actorHeight() / 455; }
	virtual const RunawayHotspot *hotspot(byte id) const;
	Common::U32String hotspotName(byte id) const override;
	virtual const char *actionCaptionVariant(byte id, bool look, byte item) const { return nullptr; }
	virtual bool isValidHotspot(byte id) const { return hotspot(id) != nullptr; }
	virtual Common::Point customizeSceneActionPosition(byte id, byte item, Common::Point position) const { return position; }
	virtual byte customizeSceneActionFacing(byte id, byte facing) const { return facing; }
	virtual Common::Point sceneActionLookPosition(byte id) const { return hotspot(id)->lookPosition; }

	byte walkZone() const {
		if (!Common::Rect(_background.w, _background.h).contains(_position))
			return 0;
		return _originalMaps[_mask[_position.y * _background.w + _position.x]];
	}

	bool hospitalChapter() const { return _game == kRunawayFullGame && _room / 1000 == 2; }
	void resumeHospital();
	void updateHospital(uint elapsed);
	void updateHospitalAudio();
	bool sayHospitalInventory(const RunawayInventory::Reply &reply);
	void updateHospitalInventory();
	void leaveHospitalRoom(uint16 scene, Common::Point position, byte facing);

	bool museumChapter() const { return _room / 1000 == 4; }
	void startMuseum();
	void resumeMuseum();
	void updateMuseum(uint elapsed);
	bool sayMuseumInventory(const RunawayInventory::Reply &reply);
	void setMuseumInventorySpeechPoses(uint16 cue, byte variation, uint firstLine);
	bool updateMuseumInventory();
	void deferMuseumAction(uint16 action);
	void refreshMuseum();
	void leaveMuseumRoom(uint16 scene, Common::Point position, byte facing = 3, bool door = false);
	enum MuseumFilm { kArrivalFilm, kCliveFilm, kDrillingFilm, kLaserFilm, kRubyFilm,
		kCrucifixFilm, kMobstersFilm, kPhoneFilm, kScannerFilm, kBetrayalFilm, kMuseumExitFilm };
	void startMuseumFilm(MuseumFilm film);
	void startConversation(byte character);
	void updateConversation();
	void buildDialogueChoices();
	void finishConversation();
	byte speaker() const { return !_preparingSpeech && speaking() && _lineIndex < _lines.size() ? _lines[_lineIndex].speaker : 0; }

	bool desertChapter() const { return _game != kRunawayMuseumDemo && _room / 1000 == 5; }
	void startDesert();
	void resumeDesert();
	void updateDesert(uint elapsed);
	void visitDesertRoom(byte index, byte lines);
	void leaveDesertRoom(uint16 scene);
	void deferDesertAction(uint16 action);
	void reviewDesertPlan(byte variation);

	bool townChapter() const { return _game == kRunawayFullGame && _room / 1000 == 6; }
	void resumeTown();
	bool sayTownInventory(const RunawayInventory::Reply &reply);
	void leaveTownRoom(uint16 scene);
	void deferTownAction(uint16 action);
	void walkTown(Common::Point target);

	bool hopiChapter() const { return _game == kRunawayFullGame && _room / 1000 == 7; }
	bool sayHopiInventory(const RunawayInventory::Reply &reply);
	bool finaleChapter() const { return _game == kRunawayFullGame && _room / 1000 == 8; }
	bool sayFinaleInventory(const RunawayInventory::Reply &reply);
	byte pendingGinaUpdate() const;
	void resumeFinaleOutdoorAudio(bool entering, uint16 windCue, byte windVolume);
	void updateFinaleOutdoorAudio(byte wildlifeVolume = 0);
	void resumeFinaleJailAudio(bool entering);
	void updateFinaleJailAudio();
	void updateAmbientMusic();
	void updateOutdoorMusic(byte cueCount = 3);
	void updateGameplay(uint32 delta);
	void findGameplayWalkPath(Common::Point target);
	void deferAction(uint16 action);
	void leaveRoom(uint16 scene);

	RunawayAudio &_audio;
	RunawaySequence _sequence;
	bool _inventorySequence = false;
	RunawayInventory &_inventory;
	const RunawayStrings &_strings;
	const RunawayGameType _game;
	Common::RandomSource _random;
	RunawaySpeech _speech;
	RunawayIdleHead _idleHead;
	RunawayHeadMovement _headMovement;
	uint16 _afterHeadMovement = 0;
	RunawayIdleBody _idleBody;
	ChunkArchive _archive;
	SceneTextStore _text;
	RunawayActor _actor;
	RunawayAnimation _actionAnimation, _secondaryAnimation;
	Common::Array<byte> _actionFrames, _secondaryFrames;
	Graphics::ManagedSurface _background, _screen;
	Common::Array<byte> _mask, _originalMaps, _maps;
	Common::Array<byte> _walkRoutes;
	Common::Array<Common::Rect> _foreground[5];
	RunawayWalkPath _walkPath;
	RunawayCamera _cameraFollow;
	struct SpeechLine {
		Common::U32String text;
		uint16 sample = 0;
		bool global = false;
		byte speaker = 0, color = 11;
		byte inventoryPose = 0;
		bool inventory = false;
		byte pickup = 0;
		bool animatePickup = true;
		uint16 pickupEffect = 0;
	};
	Common::Array<SpeechLine> _lines;
	// Local animation speaker IDs map to the original font palette.
	byte _speechColors[7] = {11, 11, 11, 11, 11, 11, 11};
	Common::Point _position, _camera;
	uint _lineIndex = 0;
	bool _preparingSpeech = false;
	const RunawayRoom *_roomData = nullptr;
	uint16 _room = 0, _pendingAction = 0;
	byte _facing = 3, _pendingHotspot = 0, _pendingItem = 0;
	byte _arrivalFacing = 0xff;
	uint32 _now = 0, _lastUpdate = 0;
	bool _upperFloor = true, _antialias = true, _fastScrolling = true;
	bool _inventoryOpen = false;
	bool _skippingExit = false;
	ObjectState _books = kUnexamined, _recorder = kUnexamined;
	bool _moneyIdentified = false, _safeOpen = false;
	bool _varnishTaken = false, _talcTaken = false, _coffeeTaken = false;
	byte _keyCount = 0;
	RunawaySaveState::Hospital _hospital;
	RunawaySaveState::Museum _museum;
	RunawaySaveState::Desert _desert;
	bool _reviewingDesertPlan = false;
	RunawaySaveState::Town _town;
	RunawaySaveState::Hopi _hopi;
	RunawaySaveState::Finale _finale;
	MuseumFilm _museumFilm = kArrivalFilm;
	SceneTextStore _filmText;
	Common::Array<RunawaySequence::Command> _filmCommands;
	struct DialogueChoice {
		byte enabled, node, transition, player, response, disable, selectable;
	};
	DialogueChoice _dialogue[22][8] = {};
	Common::Array<Common::U32String> _choices;
	Common::Array<byte> _choiceIndices;
	byte _conversation = 0, _dialogueDepth = 0, _dialogueNode = 0, _dialogueIntro = 0;
	bool _dialogueEnding = false;
	uint16 _afterConversation = 0;
	uint32 _finaleAmbientTick = 0;
	byte _finaleLastAmbient = 0;
	bool _entering = false;
	uint16 _roomAction = 0;
	bool _actionHidesActor = true;
	bool _actionUsesActor = false;
	bool _actionHoldSpeech = false;
	bool _actionLoopSpeech = false;
	bool _actionParallel = false; // Animate alongside speech and walking, waiting at the last frame.
	byte _actionStage = 0;
	uint _actionStep = 0;
	uint _actionFrameDuration = 80;
	uint32 _actionStarted = 0;
	Transition _hospitalExit;
	bool _chapterComplete = false;
};

} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_SCENES_SCENE_H
