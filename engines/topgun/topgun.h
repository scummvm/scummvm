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

#ifndef TOPGUN_H
#define TOPGUN_H

#include "common/error.h"
#include "common/fs.h"
#include "common/hash-str.h"
#include "common/random.h"
#include "common/scummsys.h"
#include "common/system.h"
#include "common/util.h"
#include "engines/engine.h"
#include "graphics/screen.h"

#include "topgun/detection.h"

namespace Topgun {

class AudioLibrary;
class Console;
class Display;
class ResourceLibrary;
class SpriteLibrary;
class UtilsLibrary;

enum MessageId {
	kMsgActivate = 0x06,
	kMsgPaint = 0x0F,
	kMsgClose = 0x10,
	kMsgQuit = 0x12,
	kMsgKeyDown = 0x100,
	kMsgLButtonDown = 0x201,
	kMsgRButtonDown = 0x204,
	kMsgSceneEnd = 0x464,
	kMsgGotoScene = 0x465,
	kMsgRunScript = 0x466
};

class TopgunEngine : public Engine {
	friend class AudioLibrary;
	friend class AudioLibrary_v1_2;
	friend class AudioLibrary_v1_2_4;
	friend class Console;
	friend class EnginePluginHost;
	friend class RePlugin;
	friend class ResourceLibrary;
	friend class ResourceLibrary_v1_2;
	friend class ResourceLibrary_v1_2_4;
	friend class SpriteLibrary;
	friend class SpriteLibrary_v1_2;
	friend class SpriteLibrary_v1_2_4;
	friend class TopgunEngine_v1_0;
	friend class TopgunEngine_v1_2;
	friend class TopgunEngine_v1_2_4;
	friend class TopgunEngine_v2_0;
	friend class UtilsLibrary;

private:
	const ADGameDescription *_gameDescription;
	int _version;
	Common::RandomSource _randomSource{"Topgun"};
	Graphics::Screen *_screen = nullptr;
	UtilsLibrary *_utilsLibrary = nullptr;
	AudioLibrary *_audioLibrary = nullptr;
	ResourceLibrary *_resourceLibrary = nullptr;
	SpriteLibrary *_spriteLibrary = nullptr;
	Display *_display = nullptr;
	uint32 _pausedMillis = 0;
	uint32 _pauseStartMillis = 0;

protected:
	Common::Error run() override;
	void pauseEngineIntern(bool pause) override;

	// Services
	void setAudioLibrary(AudioLibrary *library) { _audioLibrary = library; }
	void setResourceLibrary(ResourceLibrary *library) { _resourceLibrary = library; }
	void setSpriteLibrary(SpriteLibrary *library) { _spriteLibrary = library; }
	Graphics::Screen *screen() { return _screen; }
	UtilsLibrary *utilsLibrary() { return _utilsLibrary; }
	AudioLibrary *audioLibrary() { return _audioLibrary; }
	ResourceLibrary *resourceLibrary() { return _resourceLibrary; }
	SpriteLibrary *spriteLibrary() { return _spriteLibrary; }
	Display *display() { return _display; }
	void setScreenSize(uint16 width, uint16 height);

	// Version
	bool is32Bit() const { return _version >= kVersionV2_0_4 || _version == kVersionV2_0_2_1; }
	int32 wrapCoordinate(int32 value) const { return is32Bit() ? value : (int16)value; }
	int32 wrapSize(int32 value) const { return is32Bit() ? value : (uint16)value; }

	// Files
	void addDemoDirectory(const char *folder);
	void addGameSubDirectory(const char *folder);
	void addSiblingDirectory(const char *folder);

	// Main loop
	virtual void syncKeymapControls() {}
	virtual bool rtStartup(bool runChecks) = 0;
	virtual uint16 mainLoop() = 0;
	virtual void requestClose() { quitGame(); }
	virtual bool postMessage(uint16 id, uint32 param, uint32 data) { return false; }
	virtual void resourceLoadProgressCallback() {}
	virtual void presentScreenAndWait() {}
	virtual bool skipFade() { return false; }

	// Scripts
	virtual void spriteMessageService(byte *record) {}

public:
	TopgunEngine(OSystem *syst, const ADGameDescription *gameDesc, int version);
	~TopgunEngine() override;

	uint32 getFeatures() const;

	/**
	 * Returns the system time without the time spent in pause
	 */
	uint32 getEngineMillis() const {
		return g_system->getMillis() - _pausedMillis;
	}

	/**
	 * Returns the game Id
	 */
	Common::String getGameId() const;
	void initializePath(const Common::FSNode &gamePath) override;

	/**
	 * Gets a random number
	 */
	uint32 getRandomNumber(uint maxNum) {
		return _randomSource.getRandomNumber(maxNum);
	}

	uint16 getRandom15Bit() {
		return _randomSource.getRandomNumber(0x7FFF);
	}

	bool hasFeature(EngineFeature f) const override {
		return f == kSupportsReturnToLauncher;
	}

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override {
		return false;
	}
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override {
		return false;
	}
};

extern TopgunEngine *g_engine;
#define SHOULD_QUIT ::Topgun::g_engine->shouldQuit()

} // End of namespace Topgun

#endif // TOPGUN_H
