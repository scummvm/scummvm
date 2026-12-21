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


#ifndef NGI_ANIGAMES_CLIENT_SCENE_H
#define NGI_ANIGAMES_CLIENT_SCENE_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/anigames/client/ambient.h"
#include "ngi/adv/anigames/client/lists.h"

namespace NGI {

namespace AniGames {

class GameSystem;

/** The messages of the client: the server sends them as the window gives them */
enum MessageId {
	kMsgLoop = 5000,
	kMsgSceneStart = 5001,
	kMsgSceneStop = 5002,
	kMsgLeftDown = 5003,
	kMsgMouseMove = 5004,
	kMsgScroll = 5005,
	kMsgEscape = 5006,
	kMsgDummy = 5007,
	kMsgKeyUp = 5008,
	kMsgKeyDown = 5009,
	kMsgSpace = 5010,
	kMsgScrollAgain = 5011,
	kMsgLeftUp = 5013,
	kMsgPreLoop = 5014,
	kMsgRightKeyDown = 5015,
	kMsgLeftKeyDown = 5016,
	kMsgRightKeyUp = 5017,
	kMsgLeftKeyUp = 5018
};

/** The scene of the client (Scene, vtable off_1007F024, ctor 100075C0): a mini game or cut scene */
class ClientScene {
public:
	enum Status {
		kPassive = 1,
		kActive = 2
	};

	ClientScene(GameSystem *system, uint16 dataScene);
	virtual ~ClientScene();

	/** Slot 0: what the scene does with a message */
	virtual void handleMessage(const Message *message) = 0;
	/** MScene_switchDataScene (10005320) for the scenes that have more than one data scene */
	virtual void switchDataScene(uint16 id);

	/** Scene_processMessage (10007800) */
	void processMessage(const Message *message);
	/** Scene_start (10007950): the kind is the code of the process */
	void start(int kind);
	/** Scene_stop (10007B40) */
	void stop();
	/** Scene_setFinish (10007770): the processor goes on with the code */
	void setFinish(int code);
	/** Scene_startBackSound (10007E50) */
	void startBackSound(const Common::String &name);

	Status status() const { return _status; }
	/** Scene_getRequest (10007740) */
	int request() const { return _request; }
	void clearRequest() { _request = 0; }
	int kind() const { return _kind; }
	int result() const { return _result; }
	void setResult(int result) { _result = result; }
	uint frame() const { return _frame; }
	uint16 dataScene() const { return _dataScene; }
	int mouseX() const { return _mouseX; }
	int mouseY() const { return _mouseY; }
	void acceptEscape(bool accept) { _acceptEscape = accept; }

	AmbientSounds &ambient() { return _ambient; }
	ParamList *params() { return _params.get(); }
	PlayList *plays() { return _plays.get(); }

protected:
	GameSystem *_system;
	uint16 _dataScene;

private:
	/** Scene_standardMessage (10007C80) */
	void standardMessage(const Message *message);
	void freeLists();

	int _mouseX = 0;
	int _mouseY = 0;
	AmbientSounds _ambient;
	Common::ScopedPtr<ParamList> _params;
	int _request = 0;
	int _kind = 0;
	uint _frame = 0;
	int _result = 0;
	bool _acceptEscape = false;
	Status _status = kPassive;
	Common::ScopedPtr<ISound> _backSound;
	Common::ScopedPtr<PlayList> _plays;
};

/** MScene (vtable off_1007F018, ctor 10005010): a list of data scenes, a count of multiobjects */
class MScene : public ClientScene {
public:
	MScene(GameSystem *system, const uint16 *dataScenes);
	~MScene() override;

	/** MScene_switchDataScene (10005320): a running scene stops first */
	void switchDataScene(uint16 id) override;

	/** MScene_createMultiObject (10005210) and MScene_freeMultiObject (100052D0) keep the count */
	void createMultiObject() { _multiObjects++; }
	void freeMultiObject() { _multiObjects--; }
	int multiObjects() const { return _multiObjects; }
	/** The data scenes of the list (MultiObject +0) */
	const Common::Array<uint16> &dataScenes() const { return _dataScenes; }

private:
	Common::Array<uint16> _dataScenes;
	int _multiObjects = 1;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
