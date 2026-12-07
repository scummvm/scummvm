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

#ifndef NGI_SCENECONTROLLER_H
#define NGI_SCENECONTROLLER_H

#include "common/str.h"
#include "common/rect.h"

#include "ngi/gobject.h"
#include "ngi/physics.h"

namespace NGI {

class Command;
class GuiElement;
class MessageQueue;
class Scene;
class XmlNode;

/** ISceneController, the logic of a scene (CFPController and the scene controllers derive it) */
class ISceneController : public GObject, public PhysController {
public:
	/** CScene::SetController; the original logs an error for a wrong scene */
	explicit ISceneController(int sceneId);
	~ISceneController() override {}

	virtual void onUpdate(uint32 elapsed) {}
	virtual void onUpdateTop(uint32 elapsed) {}
	virtual void onLostDevice() {}
	virtual void onResetRender() {}
	virtual void onRender(Common::Point scroll) {}
	virtual void onRenderTop(Common::Point scroll) {}
	virtual void onRenderBottom(Common::Point scroll) {}
	virtual void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {}
	virtual void onShow() {}
	virtual void onHide() {}
	virtual void onSceneInit() {}
	/** CScene::Init: OnSceneInit once before the first OnShow (the scenes load on first use here) */
	virtual void initScene() {}
	virtual void onKeyDown(uint32 key) {}
	virtual void onChar(char ch) {}
	virtual void onKeyUp(uint32 key) {}
	virtual bool onMouseLKeyDown(uint32 id, float x, float y) { return false; }
	virtual bool onMouseRKeyDown(uint32 id, float x, float y) { return false; }
	virtual bool onMouseLKeyUp(uint32 id, float x, float y) { return false; }
	virtual bool onMouseRKeyUp(uint32 id, float x, float y) { return false; }
	virtual bool onMouseLKeyDownTop(uint32 id, float x, float y) { return false; }
	virtual bool onMouseRKeyDownTop(uint32 id, float x, float y) { return false; }
	virtual bool onMouseLKeyUpTop(uint32 id, float x, float y) { return false; }
	virtual bool onMouseRKeyUpTop(uint32 id, float x, float y) { return false; }
	virtual bool onMouseMove(uint32 id, float x, float y) { return false; }
	virtual bool onMouseMoveTop(uint32 id, float x, float y) { return false; }
	virtual void onGuiEvent(const Common::String &id, const Common::String &event) {}
	virtual int getCursorType(float x, float y) { return -1; }
	virtual int getCursorTypeTop(float x, float y) { return -1; }
	virtual bool isCursorObjectRender(float x, float y) { return true; }
	virtual bool isFinished() { return false; }
	virtual void suspend() {}
	virtual void resume() {}
	virtual void executeUserCmd(Command *cmd, MessageQueue *queue) {}
	/** True while the command still waits (CMessageQueue::UpdateUserCmd goes on when it returns 0) */
	virtual bool updateUserCmd(Command *cmd, uint32 elapsed) { return false; }
	/** True while the command still waits (CMessageQueue::UpdateUserCmd goes on at 0) */
	virtual uint loadAdditional() { return 0; }
	virtual uint unloadAdditional() { return 0; }
	virtual bool isInventoryEnabled() { return false; }
	virtual bool isInventoryRendered() { return false; }
	virtual Common::String getInventorySavePath() { return Common::String(); }
	virtual bool hit(uint32 x, uint32 y) { return false; }
	virtual void onStartQueue(uint32 queueId, uint32 sceneId) {}
	virtual void onStopQueue() {}
	/** A queue of the scene is deleted: forget the pointers kept to it (CheckQueues) */
	virtual void forgetQueue(MessageQueue *queue) {}
	/** ISceneController::CreateCustomGui (11F47E), called by CScene::CreateCustomGui (11F6C6) */
	virtual GuiElement *createCustomGui(const XmlNode &node) { return nullptr; }
	virtual void onRemoveCopies() {}

	Scene *_scene = nullptr; // +8, set by CScene::SetController
	bool _field5 = false; // +5
};

} // End of namespace NGI

#endif // NGI_SCENECONTROLLER_H
