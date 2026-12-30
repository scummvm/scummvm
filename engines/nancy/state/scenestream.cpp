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

#include "engines/nancy/cursor.h"
#include "engines/nancy/nancy.h"
#include "engines/nancy/resource/iff.h"
#include "engines/nancy/input.h"
#include "engines/nancy/resource/resource.h"
#include "engines/nancy/sound.h"
#include "engines/nancy/util.h"

#include "engines/nancy/action/actionrecord.h"

#include "engines/nancy/state/scene.h"
#include "engines/nancy/state/scenestream.h"

#include "engines/nancy/ui/viewport.h"
#include "engines/nancy/ui/ndui/button.h"
#include "engines/nancy/ui/ndui/manager.h"

#ifdef ENABLE_NANCY_V4
#include "engines/nancy/script/records.h"
#include "engines/nancy/script/scenecontext.h"
#endif

namespace Nancy {
namespace State {

static const uint16 kNoSceneID = 0x7ffe;

void StreamFlags::read(Common::SeekableReadStream &stream) {
	lifetime = stream.readByte();
	capturesInput = stream.readByte();
	runsFirst = stream.readByte();
	restartsParent = stream.readByte();
	zOffset = stream.readSint32LE();
}

SceneStream::SceneStream(const Common::String &name, const StreamFlags &flags, int32 zOffset) :
		_name(name),
		_flags(flags),
		_zOffset(zOffset) {
	_sceneInfo.sceneID = kNoSceneID;
	_genericFlags.resize(g_nancy->getStaticData().genericEventFlags.size());
	clearScene();
}

SceneStream::~SceneStream() {
	clearScene();
}

bool SceneStream::update() {
	if (_isEnded) {
		return false;
	}

	processRecords();

	if (loadNextScene()) {
		processRecords();
	}

	return !_isEnded;
}

bool SceneStream::loadNextScene() {
	if (!_hasNextScene || _isEnded) {
		return false;
	}

	_hasNextScene = false;

	if (loadScene()) {
		return true;
	}

	if (_sceneName.empty()) {
		// There was nothing to run in the first place
		_isEnded = true;
	}

	return false;
}

void SceneStream::processRecords() {
#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		_scriptScene->run(NancySceneState.getStreamFrameSeconds(getName()));
		return;
	}
#endif

	_actionManager.processActionRecords();
}

void SceneStream::onSave(const Common::String &saveName) {
#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		_scriptScene->onSave(saveName);
	}
#endif
}

bool SceneStream::receiveMessage(const Script::Message &message, bool &wasTaken) {
#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		return _scriptScene->receiveMessage(message, wasTaken);
	}
#endif

	return false;
}

void SceneStream::handleInput(NancyInput &input) {
	if (_isEnded) {
		return;
	}

#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		_scriptScene->handleInput(input);
		return;
	}
#endif

	_actionManager.handleInput(input);
}

void SceneStream::changeScene(const Common::String &sceneName, uint16 frameID) {
	// Only the first request made in a frame counts
	if (_hasNextScene || sceneName.equalsIgnoreCase("s32767")) {
		return;
	}

	_hasNextScene = true;
	_nextSceneName = sceneName;
	_nextFrameID = frameID;
}

void SceneStream::setEventFlag(int16 index, byte flag) {
	const Common::Array<uint16> &genericFlags = g_nancy->getStaticData().genericEventFlags;
	for (uint i = 0; i < genericFlags.size(); ++i) {
		if (genericFlags[i] == index) {
			_genericFlags[i] = flag;
		}
	}
}

byte SceneStream::getEventFlag(int16 index) const {
	const Common::Array<uint16> &genericFlags = g_nancy->getStaticData().genericEventFlags;
	for (uint i = 0; i < genericFlags.size(); ++i) {
		if (genericFlags[i] == index) {
			return _genericFlags[i];
		}
	}

	return g_nancy->_false;
}

#ifdef ENABLE_NANCY_V4
// Nancy19 scenes are Lua scripts, which make their own records
bool SceneStream::loadScriptedScene() {
	Script::SceneContext *scriptScene = new Script::SceneContext(_name, _nextSceneName, _nextFrameID, _zOffset);
	NancySceneState.getStreams().beginSceneLoad(scriptScene);
	const bool isLoaded = scriptScene->load();
	NancySceneState.getStreams().endSceneLoad();

	if (!isLoaded) {
		warning("Stream %s: could not load scene %s", _name.c_str(), _nextSceneName.c_str());
		delete scriptScene;
		return false;
	}

	// The outgoing scene goes before the script of the new one runs
	beginScene();

	NancySceneState.getStreams().beginSceneLoad(scriptScene);
	const bool isActive = scriptScene->activate();
	NancySceneState.getStreams().endSceneLoad();

	if (!isActive) {
		error("Stream %s: scene %s has no summary", _name.c_str(), _sceneName.c_str());
	}

	_scriptScene = scriptScene;

	Script::SummaryRecord *summary = _scriptScene->getSummary();
	if (!summary->getBackgroundName().empty()) {
		loadBackground(Common::Path(summary->getBackgroundName()));
	}

	summary->setBackground(_background);
	return true;
}
#endif

// Takes the stream from the scene it was running to the one it asked for
void SceneStream::beginScene() {
	// The streams that were started for the outgoing scene end with it
	if (!_sceneName.empty()) {
		for (uint i = 0; i < _children.size(); ) {
			if (_children[i].lifetime == StreamFlags::kEndsWithParentScene) {
				NancySceneState.getStreams().end(_children[i].name);
				_children.remove_at(i);
			} else {
				++i;
			}
		}
	}

	endScene();
	clearScene();

	_sceneName = _nextSceneName;
	_sceneInfo.frameID = _nextFrameID;
	_backgroundName.clear();
	_sceneStartTime = g_nancy->getTotalPlayTime();

	// Numbered scenes are named after their number
	_sceneInfo.sceneID = kNoSceneID;
	if (parseSceneName(_sceneName, _sceneInfo.sceneID)) {
		NancySceneState.addSceneVisit(_sceneInfo.sceneID);
	}

	debugC(0, kDebugScene, "Stream %s: loading scene %s, frame %u", _name.c_str(), _sceneName.c_str(), _nextFrameID);

	if (NancySceneState.getNDUI()) {
		NancySceneState.getNDUI()->requestAutosave();
	}
}

uint32 SceneStream::getSceneTime() const {
	return g_nancy->getTotalPlayTime() - _sceneStartTime;
}

void SceneStream::loadBackground(const Common::Path &videoFile) {
	_background = new UI::Viewport();
	_background->init();
	_background->setZOrder(_background->getZOrder() + _zOffset);
#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		_background->setLayer(Script::RecordGraphic::getScriptLayer(_scriptScene->getZOffset()));
		_background->setExactZ(Script::RecordGraphic::getBackgroundExactZ());
		_background->setZOrder(Script::RecordGraphic::getBackgroundZOrder(_scriptScene->getZOffset()));
	}
#endif
	_background->setViewTransform(&_viewTransform);
	// The scene below shows through, e.g. around the symbol guide of Nancy20 scene 6265
	_background->setKeepsAlpha(true);
	_background->loadVideo(videoFile, _sceneInfo.frameID, 0, kPanNone, kLargeVideoFormat);
	_background->registerGraphics();
}

bool SceneStream::loadScene() {
#ifdef ENABLE_NANCY_V4
	if (g_nancy->getGameType() >= kGameTypeNancy19) {
		return loadScriptedScene();
	}
#endif

	IFF *sceneIFF = g_nancy->_resource->loadIFF(Common::Path(_nextSceneName));
	if (!sceneIFF) {
		warning("Stream %s: missing scene file %s", _name.c_str(), _nextSceneName.c_str());
		return false;
	}

	Common::SeekableReadStream *summaryChunk = sceneIFF->getChunkStream("TSUM");
	if (!summaryChunk) {
		warning("Stream %s: scene file %s has no summary", _name.c_str(), _nextSceneName.c_str());
		delete sceneIFF;
		return false;
	}

	Common::Path videoFile;
	SoundDescription sound;
	summaryChunk->skip(0x32);	// Description
	readFilename(*summaryChunk, videoFile);
	sound.readTerse(*summaryChunk);
	delete summaryChunk;

	beginScene();

	_backgroundName = videoFile;
	if (!videoFile.empty() && !videoFile.equalsIgnoreCase("NO_BG")) {
		loadBackground(videoFile);
	}

	Common::SeekableReadStream *actionRecordChunk = nullptr;
	for (uint i = 0; actionRecordChunk = sceneIFF->getChunkStream("ACT", i), actionRecordChunk != nullptr; ++i) {
		_actionManager.addNewActionRecord(*actionRecordChunk, sceneIFF->getChunkSource("ACT", i));
		delete actionRecordChunk;

		// The records that draw something are stacked along with their stream
		RenderObject *renderObject = dynamic_cast<RenderObject *>(_actionManager._records.back());
		if (renderObject && _zOffset) {
			renderObject->setZOrder(renderObject->getZOrder() + _zOffset);
		}
	}

	delete sceneIFF;

	// Like the main scene, the scene of a stream starts the music of the area it names
	// when the channel of its sound is silent
	if (!sound.name.empty() && !g_nancy->_sound->isSoundPlaying(sound)) {
		g_nancy->_sound->loadSound(sound, nullptr, true);
		g_nancy->_sound->playSound(sound);
	}

	return true;
}

void SceneStream::registerGraphics() {
	if (_background) {
		_background->registerGraphics();
	}

#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		_scriptScene->registerGraphics();
	}
#endif
}

void SceneStream::endScene() {
#ifdef ENABLE_NANCY_V4
	if (_scriptScene) {
		_scriptScene->end();
	}
#endif
}

void SceneStream::clearScene() {
	// Nothing of a stream's scene carries over to the next one
	for (Action::ActionRecord *record : _actionManager._records) {
		delete record;
	}

	_actionManager._records.clear();
	_actionManager.clearActionRecords();

#ifdef ENABLE_NANCY_V4
	delete _scriptScene;
	_scriptScene = nullptr;
#endif

	delete _background;
	_background = nullptr;

	for (byte &flag : _genericFlags) {
		flag = g_nancy->_false;
	}
}

static const char *const kMainStreamName = "MainStream";
static const char *const kUIStreamName = "UIStream";

// Nancy22: the stream with the scripts of the environments, and the one with the
// managers, which the scripts of every scene call on
static const char *const kEnvStreamName = "EnvStream";
static const char *const kManagerStreamName = "ManagerStream";

// Nancy26 calls the streams the exe begins by itself by other names, which the
// scripts use too
static const char *const kNancy26MainStreamName = "MAIN";
static const char *const kNancy26UIStreamName = "UI";
static const char *const kNancy26EnvStreamName = "ENV";
static const char *const kNancy26ManagerStreamName = "MANAGER";

const char *SceneStreamManager::getMainStreamName() {
	return g_nancy->getGameType() >= kGameTypeNancy26 ? kNancy26MainStreamName : kMainStreamName;
}

const char *SceneStreamManager::getUIStreamName() {
	return g_nancy->getGameType() >= kGameTypeNancy26 ? kNancy26UIStreamName : kUIStreamName;
}

const char *SceneStreamManager::getManagerStreamName() {
	return g_nancy->getGameType() >= kGameTypeNancy26 ? kNancy26ManagerStreamName : kManagerStreamName;
}

static const char *getEnvStreamName() {
	return g_nancy->getGameType() >= kGameTypeNancy26 ? kNancy26EnvStreamName : kEnvStreamName;
}

#ifdef ENABLE_NANCY_V4
const Script::ScriptMatrix *SceneStreamManager::getTransform(const Common::String &name) {
	if (name.equalsIgnoreCase(getMainStreamName())) {
		return &_mainStreamTransform;
	}

	SceneStream *stream = find(name);
	return stream ? &stream->getTransform() : nullptr;
}

void SceneStreamManager::setTransform(const Common::String &name, const Script::ScriptMatrix &transform) {
	Script::ScriptMatrix *matrix = nullptr;
	ViewTransform *view = nullptr;

	if (name.equalsIgnoreCase(getMainStreamName())) {
		matrix = &_mainStreamTransform;
		view = &_mainStreamViewTransform;
	} else {
		SceneStream *stream = find(name);
		if (!stream) {
			return;
		}

		matrix = &stream->getTransform();
		view = &stream->getViewTransform();
	}

	*matrix = transform;
	view->scaleX = transform.m[0][0];
	view->scaleY = transform.m[1][1];
	view->offsetX = transform.m[3][0];
	view->offsetY = transform.m[3][1];
}
#endif

#ifdef ENABLE_NANCY_V4
bool SceneStream::skipSpeech() {
	return _scriptScene && !_isEnded && _scriptScene->skipSpeech();
}

bool SceneStream::skipMovies() {
	return _scriptScene && !_isEnded && _scriptScene->skipMovies();
}

bool SceneStreamManager::skipSpeech() {
	bool hasSkipped = false;
	for (SceneStream *stream : _streams) {
		if (stream) {
			hasSkipped |= stream->skipSpeech();
		}
	}

	return hasSkipped;
}

bool SceneStreamManager::skipMovies() {
	bool hasSkipped = false;
	for (SceneStream *stream : _streams) {
		if (stream) {
			hasSkipped |= stream->skipMovies();
		}
	}

	return hasSkipped;
}
#endif

const ViewTransform *SceneStreamManager::getViewTransform(const Common::String &name) {
	if (name.equalsIgnoreCase(getMainStreamName())) {
		return &_mainStreamViewTransform;
	}

	SceneStream *stream = find(name);
	return stream ? &stream->getViewTransform() : nullptr;
}

double SceneStreamManager::getZ(const Common::String &name) const {
	const SceneStream *stream = find(name);
#ifdef ENABLE_NANCY_V5
	if (g_nancy->getGameType() >= kGameTypeNancy26) {
		if (name.equalsIgnoreCase(getMainStreamName())) {
			return _mainNodeState.z;
		}

		return stream ? stream->getNodeState().z : 0.0;
	}
#endif

	return stream ? stream->getZOffset() : 0.0;
}

int32 SceneStreamManager::getFrontZOffset() const {
	int32 front = 0;
	for (const SceneStream *stream : _streams) {
		if (stream && !stream->isEnded()) {
			front = MAX(front, stream->getZOffset());
		}
	}

	return front;
}

void SceneStreamManager::getStreamNames(Common::Array<Common::String> &names, bool withUI) const {
	if (withUI && find(getUIStreamName())) {
		names.push_back(getUIStreamName());
	}

	for (const SceneStream *stream : _streams) {
		if (!stream) {
			names.push_back(getMainStreamName());
		} else if (!stream->isEnded() && !stream->getName().equalsIgnoreCase(getUIStreamName())) {
			names.push_back(stream->getName());
		}
	}
}

SceneStream *SceneStreamManager::find(const Common::String &name) const {
	for (SceneStream *stream : _streams) {
		if (stream && !stream->isEnded() && stream->getName().equalsIgnoreCase(name)) {
			return stream;
		}
	}

	return nullptr;
}

bool SceneStreamManager::hasJustEnded(const Common::String &name) const {
	for (const SceneStream *stream : _streams) {
		if (stream && stream->isEnded() && stream->getName().equalsIgnoreCase(name)) {
			return true;
		}
	}

	return false;
}

void SceneStreamManager::begin(const Common::String &name, const Common::String &sceneName, uint16 frameID, const StreamFlags &flags) {
	if (find(name)) {
		// Already running
		return;
	}

	// Nancy19 to Nancy20 put a stream that doesn't take the input with the main
	// stream, whichever stream began it
	const GameType gameType = g_nancy->getGameType();
	const bool isWithMainStream = gameType >= kGameTypeNancy19 && gameType < kGameTypeNancyDossier2 && !flags.capturesInput;
	int32 zOffset = flags.zOffset;
	if (_running && !isWithMainStream) {
		zOffset += _running->getZOffset();
	}

	SceneStream *stream = new SceneStream(name, flags, zOffset);
	stream->changeScene(sceneName, frameID);
#ifdef ENABLE_NANCY_V4
	stream->setInputOrder(takeRecordOrder());
#endif

	if (flags.runsFirst) {
		_streams.insert_at(0, stream);
	} else {
		_streams.push_back(stream);
	}

#ifdef ENABLE_NANCY_V5
	if (g_nancy->getGameType() >= kGameTypeNancy26) {
		stream->getNodeState().z = flags.z;
		stream->getNodeState().isInViewport = flags.isInViewport;
		stream->getNodeState().sequence = ++_numBegun;
		updateBands();
	}
#endif

	// The stream that starts another one decides how long it lives
	SceneStream::Child child;
	child.name = name;
	child.lifetime = flags.lifetime;
	child.restartsParent = flags.restartsParent;
	if (_running) {
		_running->_children.push_back(child);
	} else {
		_mainStreamChildren.push_back(child);
	}
}

void SceneStreamManager::registerGraphics() {
	for (SceneStream *stream : _streams) {
		if (stream) {
			stream->registerGraphics();
		}
	}
}

void SceneStreamManager::loadNow(const Common::String &name) {
	SceneStream *stream = find(name);
	if (!stream) {
		return;
	}

	SceneStream *running = _running;
	_running = stream;
	stream->loadNextScene();
	_running = running;
}

void SceneStreamManager::runNow(const Common::String &name) {
	SceneStream *stream = find(name);
	if (!stream) {
		return;
	}

	SceneStream *running = _running;
	_running = stream;
	stream->update();
	_running = running;
}

void SceneStreamManager::end(const Common::String &name) {
	SceneStream *stream = name.empty() ? _running : find(name);
	if (!stream) {
		return;
	}

	stream->end();
	endChildren(stream->_children);
}

void SceneStreamManager::endChildren(const Common::Array<SceneStream::Child> &children) {
	for (const SceneStream::Child &child : children) {
		if (child.lifetime != StreamFlags::kIndependent) {
			end(child.name);
		}
	}
}

bool SceneStreamManager::hasSceneChange() const {
	for (const SceneStream *stream : _streams) {
		if (stream && !stream->isEnded() && stream->hasNextScene()) {
			return true;
		}
	}

	return false;
}

bool SceneStreamManager::removeChild(Common::Array<SceneStream::Child> &children, const Common::String &name, bool &restartsParent) {
	for (uint i = 0; i < children.size(); ++i) {
		if (children[i].name.equalsIgnoreCase(name)) {
			restartsParent = children[i].restartsParent;
			children.remove_at(i);
			return true;
		}
	}

	return false;
}

void SceneStreamManager::restartParentOf(const Common::String &name) {
	bool restartsParent = false;
	Common::String parentName;
	if (removeChild(_mainStreamChildren, name, restartsParent)) {
		parentName = getMainStreamName();
	} else {
		for (SceneStream *stream : _streams) {
			if (stream && !stream->isEnded() && removeChild(stream->_children, name, restartsParent)) {
				parentName = stream->getName();
				break;
			}
		}
	}

	if (!restartsParent || parentName.empty()) {
		return;
	}

	// The scenes of Nancy17 and Nancy18 go by number
	if (g_nancy->getGameType() < kGameTypeNancy19) {
		SceneStream *parent = find(parentName);
		SceneChangeDescription scene = parent ? parent->getSceneInfo() : NancySceneState.getSceneInfo();
		scene.continueSceneSound = kContinueSceneSound;
		changeScene(parentName, scene);
		return;
	}

	changeScene(parentName, getSceneName(parentName), (uint16)MAX(getSceneFrame(parentName), 0));
}

void SceneStreamManager::changeScene(const Common::String &name, const SceneChangeDescription &sceneDescription) {
	SceneStream *stream = name.empty() ? _running : find(name);
	if (stream) {
		stream->changeScene(Common::String::format("s%u", sceneDescription.sceneID), sceneDescription.frameID);
		return;
	}

	if (name.empty() || name.equalsIgnoreCase(getMainStreamName())) {
		SceneStream *running = _running;
		_running = nullptr;
		NancySceneState.changeScene(sceneDescription);
		_running = running;
	} else if (!hasJustEnded(name)) {
		warning("Tried to change the scene of stream %s, which is not running", name.c_str());
	}
}

void SceneStreamManager::changeScene(const Common::String &name, const Common::String &sceneName, uint16 frameID) {
	SceneStream *stream = name.empty() ? _running : find(name);
	if (stream) {
		stream->changeScene(sceneName, frameID);
	} else if (name.empty() || name.equalsIgnoreCase(getMainStreamName())) {
		SceneStream *running = _running;
		_running = nullptr;
#ifdef ENABLE_NANCY_V4
		// Nancy20 has scenes of the main stream that go by name
		if (g_nancy->getGameType() >= kGameTypeNancy19) {
			NancySceneState.changeScene(sceneName, frameID);
			_running = running;
			return;
		}
#endif

		// Nancy17-18 number the scenes of the main stream
		SceneChangeDescription scene;
		if (parseSceneName(sceneName, scene.sceneID)) {
			scene.frameID = frameID;
			NancySceneState.changeScene(scene);
		}

		_running = running;
	} else if (!hasJustEnded(name)) {
		// A stream can end itself and change its scene in the same frame, like
		// Dossier1 scene 1003 when its phone message is done
		warning("Tried to change the scene of stream %s, which is not running", name.c_str());
	}
}

Common::String SceneStreamManager::getSceneName(const Common::String &name) const {
	if (name.equalsIgnoreCase(getMainStreamName())) {
#ifdef ENABLE_NANCY_V4
		// Nancy22's managers run before the scene of a saved game loads, and
		// wait for one to be there
		if (g_nancy->getGameType() >= kGameTypeNancy19 && !findScriptScene(name)) {
			return Common::String();
		}
#endif
		return NancySceneState.getMainSceneName();
	}

	const SceneStream *stream = name.empty() ? _running : find(name);
	return stream ? stream->getSceneName() : Common::String();
}

#ifdef ENABLE_NANCY_V4
const Script::SceneContext *SceneStreamManager::findScriptScene(const Common::String &name) const {
	for (uint i = _loadingScenes.size(); i > 0; --i) {
		if (!name.empty() && name.equalsIgnoreCase(_loadingScenes[i - 1]->getStreamName())) {
			return _loadingScenes[i - 1];
		}
	}

	if (name.equalsIgnoreCase(getMainStreamName())) {
		return NancySceneState.getScriptScene();
	}

	const SceneStream *stream = name.empty() ? _running : find(name);
	return stream ? stream->getScriptScene() : nullptr;
}
#endif

double SceneStreamManager::getSceneTime(const Common::String &name) const {
#ifdef ENABLE_NANCY_V4
	const Script::SceneContext *scene = findScriptScene(name);
	if (scene) {
		return scene->getTime();
	}
#endif

	// Nancy17-18
	const SceneStream *stream = find(name);
	if (stream) {
		return stream->getSceneTime() / 1000.0;
	}

	return name.equalsIgnoreCase(getMainStreamName()) ? NancySceneState._timers.sceneTime.getTotalMilliseconds() / 1000.0 : -1.0;
}

int SceneStreamManager::getSceneFrame(const Common::String &name) const {
#ifdef ENABLE_NANCY_V4
	const Script::SceneContext *scene = findScriptScene(name);
	if (scene) {
		return scene->getFrame();
	}
#endif

	// Nancy17-18
	SceneStream *stream = find(name);
	if (stream) {
		return stream->getSceneInfo().frameID;
	}

	return name.equalsIgnoreCase(getMainStreamName()) ? NancySceneState.getMainSceneInfo().frameID : -1;
}

Common::String SceneStreamManager::getBackgroundName(const Common::String &name) const {
#ifdef ENABLE_NANCY_V4
	const Script::SceneContext *scene = findScriptScene(name);
	if (scene && scene->getSummary()) {
		return scene->getSummary()->getBackgroundName();
	}
#endif

	// Nancy17-18
	const SceneStream *stream = find(name);
	if (stream) {
		return stream->getBackgroundName().toString();
	}

	return name.equalsIgnoreCase(getMainStreamName()) ? NancySceneState.getSceneSummary().videoFile.toString() : Common::String();
}

Common::String SceneStreamManager::getCreatorName(const Common::String &name) const {
	for (const SceneStream::Child &child : _mainStreamChildren) {
		if (child.name.equalsIgnoreCase(name)) {
			return getMainStreamName();
		}
	}

	for (const SceneStream *stream : _streams) {
		if (!stream || stream->isEnded()) {
			continue;
		}

		for (const SceneStream::Child &child : stream->_children) {
			if (child.name.equalsIgnoreCase(name)) {
				return stream->getName();
			}
		}
	}

	return Common::String();
}

// Nancy17 to Nancy25 take an item out of the inventory while its scene is up, in
// a stream named after it. The item's scene doesn't put it back: the stream
// ending does.
static void returnViewedItem(const SceneStream &stream) {
	const INVD *items = GetEngineData(INVD);
	if (!items || g_nancy->getGameType() >= kGameTypeNancy26 || !stream.isViewedItemReturned()) {
		return;
	}

	for (const INVD::Item &item : items->items) {
		if (item.kind == UI::NDUI::InvButton::kItemView &&
				stream.getName().equalsIgnoreCase(UI::NDUI::InvButton::getStreamName(item.name))) {
			NancySceneState.addItemToInventory(item.id);
			return;
		}
	}
}

void SceneStreamManager::dropViewedItem(int16 itemID) {
	const INVD *items = GetEngineData(INVD);
	if (!items) {
		return;
	}

	for (const INVD::Item &item : items->items) {
		if (item.id != itemID || item.kind != UI::NDUI::InvButton::kItemView) {
			continue;
		}

		// Also when the stream has already been told to end
		const Common::String streamName = UI::NDUI::InvButton::getStreamName(item.name);
		for (SceneStream *stream : _streams) {
			if (stream && stream->getName().equalsIgnoreCase(streamName)) {
				stream->dropViewedItem();
			}
		}

		end(streamName);
		return;
	}
}

void SceneStreamManager::onPause(bool isPaused) {
	for (SceneStream *stream : _streams) {
		if (stream) {
			stream->onPause(isPaused);
		}
	}
}

void SceneStreamManager::process() {
	if (_streams.empty()) {
		NancySceneState.processMainStream();
		return;
	}

	// Streams begin and end while the records run. Nancy26 runs the frontmost
	// ones first, so the managers are ready for the scenes that call on them.
	Common::Array<SceneStream *> streams = _streams;
#ifdef ENABLE_NANCY_V5
	if (g_nancy->getGameType() >= kGameTypeNancy26) {
		getDrawOrder(streams);
		for (uint i = 0; i < streams.size() / 2; ++i) {
			SWAP(streams[i], streams[streams.size() - 1 - i]);
		}
	}
#endif

	for (SceneStream *stream : streams) {
		if (!stream) {
			NancySceneState.processMainStream();
			continue;
		}

		_running = stream;
		if (!stream->update()) {
			// Takes the streams that depend on it along
			endChildren(stream->_children);
		}

		_running = nullptr;
	}

	for (uint i = 0; i < _streams.size(); ) {
		if (_streams[i] && _streams[i]->isEnded()) {
			restartParentOf(_streams[i]->getName());
			_streams[i]->endScene();
			returnViewedItem(*_streams[i]);
			delete _streams[i];
			_streams.remove_at(i);

#ifdef ENABLE_NANCY_V5
			if (g_nancy->getGameType() >= kGameTypeNancy26) {
				updateBands();
			}
#endif
		} else {
			++i;
		}
	}
}

// Returns whether a stream kept the input to itself
bool SceneStreamManager::handleInput(NancyInput &input, bool beforeMainStream) {
	// The frontmost stream gets the input first, so one that takes it keeps it
	// from the ones behind: the map of Lights, Camera, Curses from the journal
	// that opens it. Streams at the same z go in the order they began.
	Common::Array<SceneStream *> streams;
	bool isBeforeMainStream = true;

	for (SceneStream *stream : _streams) {
		if (!stream) {
			isBeforeMainStream = false;
			continue;
		}

		// From Nancy19 on, a stream drawn in front of the main one gets the mouse
		// before it too, like the phone, or the close-up of the plate that
		// Nancy19 scene 2065 opens
		bool isInFront = isBeforeMainStream;
		if (g_nancy->getGameType() >= kGameTypeNancy19 && stream->getZOffset() > 0) {
			isInFront = true;
		}

		if (isInFront != beforeMainStream) {
			continue;
		}

		uint i = 0;
		while (i < streams.size() && streams[i]->getZOffset() >= stream->getZOffset()) {
			++i;
		}

		streams.insert_at(i, stream);
	}

	for (SceneStream *stream : streams) {
		_running = stream;
		stream->handleInput(input);
		_running = nullptr;

		if (stream->getFlags().capturesInput) {
			return true;
		}
	}

	return false;
}

#ifdef ENABLE_NANCY_V4

// A record of one of the streams, or with no record, a stream that keeps the
// input from the ones behind it. That stream comes just behind its scene.
struct ScriptInputEntry {
	Script::Record *record;
	SceneStream *stream;
	double z;
	uint32 order;
};

// The frontmost first; at the same z, the one that came last
static bool isScriptInputInFront(const ScriptInputEntry &a, const ScriptInputEntry &b) {
	return a.z != b.z ? a.z > b.z : a.order > b.order;
}

// Only clicks can be taken by a record; the rest goes to every record in front
// of a stream that keeps the input, and past it when a button comes up
static void sendScriptMouseEvent(const Common::Array<ScriptInputEntry> &entries, int event, const Common::Point32 &point, bool inViewport, SceneStream *&running) {
	const bool canBeTaken = event == Script::kEventLeftClick || event == Script::kEventRightClick;
	const bool isRelease = event == Script::kEventLeftUp || event == Script::kEventRightUp;

	for (const ScriptInputEntry &entry : entries) {
		if (!entry.record) {
			if (isRelease) {
				continue;
			}

			break;
		}

		running = entry.stream;
		if (entry.record->sendMouseEvent((Script::RecordEvent)event, point, inViewport) && canBeTaken) {
			break;
		}
	}

	running = nullptr;
}

// Each event is passed to the records from front to back, until one of them
// handles it. A stream that captures the input stops every event except button
// and key releases, so the records behind it don't get them. Mouse movement only
// reaches the records in front of such a stream. The cursor comes from the first
// record that sets one; when a capturing stream is reached first, it is the
// normal cursor.
void SceneStreamManager::handleScriptInput(NancyInput &input) {
	Script::SceneContext *mainScene = NancySceneState.getScriptScene();
	if (!mainScene) {
		return;
	}

	Common::Array<ScriptInputEntry> entries;
	for (SceneStream *stream : _streams) {
		Script::SceneContext *scene = stream ? stream->getScriptScene() : mainScene;
		if (!scene || (stream && stream->isEnded())) {
			continue;
		}

		const int32 zOffset = scene->getZOffset();
		for (Script::Record *record : scene->getInputOrder()) {
			const ScriptInputEntry entry = { record, stream, record->getZ() + zOffset, record->getDrawOrder() };
			entries.push_back(entry);
		}

		// The stream is just behind its scene, whose background is at -1
		if (stream && stream->getFlags().capturesInput) {
			const ScriptInputEntry entry = { nullptr, stream, zOffset - 1.0, stream->getInputOrder() };
			entries.push_back(entry);
		}
	}

	Common::sort(entries.begin(), entries.end(), isScriptInputInFront);

	Common::Point32 point;
	const bool inViewport = Script::SceneContext::getViewportMouse(input, point);

	for (const ScriptInputEntry &entry : entries) {
		if (!entry.record) {
			break;
		}

		_running = entry.stream;
		entry.record->sendMouseMove(point, inViewport);
	}

	// The UI that took the mouse already picked the cursor
	if (input.mousePos.x >= 0) {
		for (const ScriptInputEntry &entry : entries) {
			if (!entry.record) {
				g_nancy->_cursor->setCursorType(CursorManager::kNormal);
				break;
			}

			uint cursorType = 0;
			bool isHot = false;
			_running = entry.stream;
			if (entry.record->sendChangeCursor(point, inViewport, cursorType, isHot)) {
				g_nancy->_cursor->setCursorType((CursorManager::CursorType)cursorType, true, isHot);
				break;
			}
		}
	}

	if (input.input & NancyInput::kLeftMouseButtonDown) {
		sendScriptMouseEvent(entries, Script::kEventLeftDown, point, inViewport, _running);
	}

	// A click goes out before the release of the button, as in the original
	if (input.input & NancyInput::kLeftMouseButtonUp) {
		sendScriptMouseEvent(entries, Script::kEventLeftClick, point, inViewport, _running);
		sendScriptMouseEvent(entries, Script::kEventLeftUp, point, inViewport, _running);
	}

	if (input.input & NancyInput::kRightMouseButtonDown) {
		sendScriptMouseEvent(entries, Script::kEventRightDown, point, inViewport, _running);
	}

	if (input.input & NancyInput::kRightMouseButtonUp) {
		sendScriptMouseEvent(entries, Script::kEventRightClick, point, inViewport, _running);
		sendScriptMouseEvent(entries, Script::kEventRightUp, point, inViewport, _running);
	}

	// Every record tracks mouse wheel events, one notch at a time; up is 1
	if (input.input & NancyInput::kMouseWheel) {
		const int notches = (input.input & NancyInput::kMouseWheelUp) ? 1 : -1;
		for (const ScriptInputEntry &entry : entries) {
			if (!entry.record) {
				break;
			}

			_running = entry.stream;
			entry.record->sendMouseScroll(point, inViewport, notches);
		}
	}

	// The keys are the ones the main scene keeps track of
	Common::Array<Script::SceneContext::KeyEvent> keyEvents;
	mainScene->takeKeyEvents(input, keyEvents);
	for (const Script::SceneContext::KeyEvent &keyEvent : keyEvents) {
		for (const ScriptInputEntry &entry : entries) {
			if (!entry.record) {
				if (keyEvent.event == Script::kEventKeyUp) {
					continue;
				}

				break;
			}

			_running = entry.stream;
			if (entry.record->sendKeyEvent((Script::RecordEvent)keyEvent.event, keyEvent.key) && keyEvent.event == Script::kEventKey) {
				break;
			}
		}
	}

	_running = nullptr;
}

bool SceneStreamManager::hasCapturingStream() const {
	for (const SceneStream *stream : _streams) {
		if (stream && !stream->isEnded() && stream->getFlags().capturesInput) {
			return true;
		}
	}

	return false;
}

#endif

void SceneStreamManager::clear() {
	for (SceneStream *stream : _streams) {
		delete stream;
	}

	_streams.clear();
	_mainStreamChildren.clear();
	_environment.clear();
#ifdef ENABLE_NANCY_V5
	_isViewportLocked = false;

	// The main stream starts over like the others. A popup of Nancy26 locks it,
	// and a game loaded from a popup left it locked.
	_mainNodeState = Script::StreamNodeState();
#endif

	if (g_nancy->getGameType() >= kGameTypeNancy17) {
		// The main stream
		_streams.push_back(nullptr);
	}
}

// The streams that were started for the outgoing scene of the main stream end with it
void SceneStreamManager::onMainSceneChange() {
	for (uint i = 0; i < _mainStreamChildren.size(); ) {
		if (_mainStreamChildren[i].lifetime == StreamFlags::kEndsWithParentScene) {
			end(_mainStreamChildren[i].name);
			_mainStreamChildren.remove_at(i);
		} else {
			++i;
		}
	}
}

// Every environment has a script of its own, with its ambient sounds for example,
// which runs for as long as the main stream stays in it. It can have another one
// that is run once the main stream leaves it.
void SceneStreamManager::changeEnvironment(const Common::String &newEnvironment) {
	if (newEnvironment.equalsIgnoreCase(_environment)) {
		return;
	}

	const ENVS *envs = GetEngineData(ENVS);
	if (!envs) {
		return;
	}

	if (g_nancy->getGameType() >= kGameTypeNancy22) {
		changeEnvironmentStream(*envs, newEnvironment);
		return;
	}

	for (const ENVS::Environment &env : envs->environments) {
		if (env.code.equalsIgnoreCase(_environment)) {
			end(env.code + "_Enter_Stream");

			if (!env.leaveScriptName.empty()) {
				StreamFlags flags;
				flags.runsFirst = true;
				begin(env.code + "_Leave_Stream", env.leaveScriptName.toString(), 0, flags);
			}
		}
	}

	_environment = newEnvironment;

	for (const ENVS::Environment &env : envs->environments) {
		if (env.code.equalsIgnoreCase(newEnvironment) && !env.ambientScriptName.empty()) {
			StreamFlags flags;
			flags.runsFirst = true;
			begin(env.code + "_Enter_Stream", env.ambientScriptName.toString(), 0, flags);
		}
	}
}

// Nancy22 runs the script of every environment in the same stream, which moves
// on to the script of the next environment, and ends in one without a script
void SceneStreamManager::changeEnvironmentStream(const ENVS &envs, const Common::String &newEnvironment) {
	_environment = newEnvironment;

	Common::String sceneName;
	for (const ENVS::Environment &env : envs.environments) {
		if (env.code.equalsIgnoreCase(newEnvironment)) {
			sceneName = env.ambientScriptName.toString();
			break;
		}
	}

	if (sceneName.empty()) {
		end(getEnvStreamName());
	} else if (find(getEnvStreamName())) {
		changeScene(getEnvStreamName(), sceneName, 0);
	} else {
		begin(getEnvStreamName(), sceneName, 0, StreamFlags());
	}
}

bool SceneStreamManager::receiveMessage(const Script::Message &message, bool &wasTaken) {
	bool hasReceiver = false;
	wasTaken = false;

#ifdef ENABLE_NANCY_V4
	// A scene can end its stream when it gets a message
	const Common::Array<SceneStream *> streams = _streams;
	for (SceneStream *stream : streams) {
		if (wasTaken) {
			break;
		}

		if (!stream) {
			hasReceiver |= NancySceneState.receiveMainSceneMessage(message, wasTaken);
		} else if (!stream->isEnded()) {
			hasReceiver |= stream->receiveMessage(message, wasTaken);
		}
	}
#endif

	return hasReceiver;
}

// Only the scenes of the streams get saved; their records start over
void SceneStreamManager::store() {
	StreamData *data = (StreamData *)NancySceneState.getPuzzleData(StreamData::getTag());
	data->streams.clear();

	for (SceneStream *stream : _streams) {
		StreamData::Stream saved;

		if (stream) {
			// Nancy26's popups and cheat tools are left out
			if (stream->isEnded() || !stream->getFlags().isSaved) {
				continue;
			}

			stream->onSave(g_nancy->getSaveName());
			saved.name = stream->getName();
			saved.lifetime = stream->getFlags().lifetime;
			saved.capturesInput = stream->getFlags().capturesInput;
			saved.runsFirst = stream->getFlags().runsFirst;
			saved.zOffset = stream->getZOffset();
			saved.sceneName = stream->getSceneName();
			saved.frameID = stream->getSceneInfo().frameID;
			saved.children = stream->_children;
		} else {
			saved.isMainStream = true;
			saved.children = _mainStreamChildren;
		}

		data->streams.push_back(saved);
	}
}

void SceneStreamManager::restore() {
	const StreamData *data = (const StreamData *)NancySceneState.getPuzzleData(StreamData::getTag());

	for (const StreamData::Stream &saved : data->streams) {
		if (saved.isMainStream) {
			_mainStreamChildren = saved.children;
			continue;
		}

		// Loading the scene has already started some of them, like the stream of the
		// environment. The streams that it started before the save still end with it.
		SceneStream *running = find(saved.name);
		if (running) {
			for (const SceneStream::Child &child : saved.children) {
				bool restartsParent = false;
				removeChild(running->_children, child.name, restartsParent);
				running->_children.push_back(child);
			}
			continue;
		}

		if (saved.sceneName.empty()) {
			continue;
		}

		StreamFlags flags;
		flags.lifetime = saved.lifetime;
		flags.capturesInput = saved.capturesInput;
		flags.runsFirst = saved.runsFirst;

		SceneStream *stream = new SceneStream(saved.name, flags, saved.zOffset);
		stream->changeScene(saved.sceneName, saved.frameID);
#ifdef ENABLE_NANCY_V4
		stream->setInputOrder(takeRecordOrder());
#endif
		stream->_children = saved.children;
		_streams.push_back(stream);
	}
}

} // End of namespace State
} // End of namespace Nancy
