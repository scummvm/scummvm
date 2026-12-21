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

#ifndef NGI_GAMELOADER_H
#define NGI_GAMELOADER_H

#include "common/ptr.h"
#include "engines/savestate.h"

#include "ngi/objects.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"

namespace NGI {

namespace Fullpipe {
class SplashScreenController;
} // End of namespace Fullpipe

#define NGI_SAVEGAME_VERSION 4

class SceneTag;
class MctlCompound;
class CursorController;
class InteractionController;
class MotionController;
class MovGraph;

class Sc2 : public CObject {
 public:
	int16 _sceneId;
	int16 _padding2;
	Scene *_scene;
	/** owned */
	MotionController *_motionController;
	Common::Array<int32> _data1; // FIXME, could be a struct
	PicAniInfoList _defPicAniInfos;
	PicAniInfoList _picAniInfos;
	bool _isLoaded;
	Common::Array<Entrance> _entranceData;

 public:
	Sc2();
	~Sc2() override;
	bool load(MfcArchive &file) override;
};

typedef Common::Array<Sc2> Sc2Array;

struct WinPreloadItem {
	int preloadId1;
	int preloadId2;
	int sceneId;
	int param;
};

bool preloadCallback(WinPreloadItem &pre, int flag);

class PreloadItems : public Common::Array<WinPreloadItem>, public CObject {
 public:
	bool load(MfcArchive &file) override;
};


struct SaveHeader {
	int32 version;
	char magic[32];
	int32 updateCounter;
	int32 unkField;
	int32 encSize;
};

class GameLoader : public CObject {
 public:
	GameLoader();
	~GameLoader() override;

	bool load(MfcArchive &file) override;
	virtual bool loadScene(int sceneId);
	/** The steps of CGame::Create and of the splash controller */
	Common::Error openProject(const Common::Path &projectPath, int &width, int &height);
	Common::Error createContent();
	Common::Error createControllers(Fullpipe::SplashScreenController *splash);
	/** CGame::OnShow (FCE28), called by createControllers */
	Common::Error onShow();
	virtual bool setScene(int sceneId, int entranceId, bool fromSave = false);
	virtual bool preloadScene(int sceneId, int entranceId);
	virtual bool unloadScene(int sceneId);

	void addPreloadItem(const WinPreloadItem &item);

	virtual bool updateContent(int counterdiff);

	int getSceneTagBySceneId(int sceneId, SceneTag **st);
	/** GameLoader_getSc2BySceneId (4472C0): the record of the scene, null without one */
	Sc2 *getSc2BySceneId(int sceneId);
	void applyPicAniInfos(Scene *sc, const PicAniInfoList &picAniInfo);
	virtual void saveScenePicAniInfos(int sceneId);
	PicAniInfoList savePicAniInfos(Scene *sc, int flag1, int flag2);

	bool readSavegame(const char *fname);
	/** The savegame from a stream (the test mode: the Event Recorder serves recorded saves only) */
	virtual bool readSavegame(Common::SeekableReadStream &stream);
	virtual bool writeSavegame(Scene *sc, const char *fname, const Common::String &description, bool isAutosave = false);

	virtual void addVar(GameVar *var, GameVar *subvar);

	void restoreDefPicAniInfos();

	Common::ScopedPtr<GameProject> _gameProject;
	InteractionController *_interactionController;
	CursorController *_inputController;
	Inventory2 _inventory;
	Sc2Array _sc2array;
	void *_sceneSwitcher;
	bool (*_preloadCallback)(WinPreloadItem &pre, int flag);
	void (*_savegameCallback)(MfcArchive *archive, bool mode);
	int16 _heroSceneId;
	int16 _heroId;
	PreloadItems _preloadItems;
	GameVar *_gameVar;
	Common::String _gameName;
	Command _exCommand;
	int _updateCounter;
	/** dobrynya +376: set when the entrance of the scene has no queue to run */
	int _noEntranceQueue = 0;
	int _preloadSceneId;
	int _preloadEntranceId;
};


Inventory2 *getGameLoaderInventory();
InteractionController *getGameLoaderInteractionController();
MctlCompound *getSc2MctlCompoundBySceneId(int16 sceneId);
MovGraph *getSc2MovGraphBySceneId(int16 sceneId);
MctlCompound *getCurrSceneSc2MotionController();

} // End of namespace NGI

#endif /* NGI_GAMELOADER_H */
