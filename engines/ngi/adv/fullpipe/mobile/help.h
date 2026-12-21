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

#ifndef NGI_FULLPIPE_HELP_H
#define NGI_FULLPIPE_HELP_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/gobject.h"
#include "ngi/scenecontroller.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h" // LogicState

namespace Common {
class Serializer;
}

namespace NGI {

class AniObject;
class VisibleObject;
class Interact;
class Scene;
class XmlNode;

namespace Fullpipe {


/** CHelpItem (40 bytes), one HELP of help.xml: a bubble picture of SC_HELP */
class HelpItem {
public:
	/** CHelpItem::CHelpItem: the picture of the id in the scene SC_HELP */
	explicit HelpItem(uint id);
	/** CHelpItem::~CHelpItem */
	~HelpItem();

	/** CHelpItem::AddInteraction: the interaction by name (FindInteraction(name, 0, 0)) */
	void addInteraction(const Common::String &name);
	/** CHelpItem::AddLogicState: the object with the title and the value of its state */
	void addLogicState(const Common::String &title, const Common::String &state);
	/** CHelpItem::SetXmlData: "enable" */
	void setXmlData(const XmlNode &node);
	/** CHelpItem::GetXmlData (151808): "enable" */
	void getXmlData(Common::String &text) const;
	/** CHelpItem::GetXmlData for the savegame (see Help::syncGame): "enable" */
	void syncGame(Common::Serializer &s);
	/** CHelpItem::CleanXml: enabled again */
	void cleanXml() { _enabled = true; }
	/** CHelpItem::Hide: the picture is hidden */
	void hide();
	/** CHelpItem::TryShow: shows the picture when enabled and an interaction or state holds */
	bool tryShow();

	Scene *_scene = nullptr; // +0: SC_HELP
	bool _enabled = true; // +4
	uint32 _chapter = 0; // +8: "enableChapter"
	VisibleObject *_object = nullptr; // +12: the picture

private:
	Common::Array<Interact *> _interactions; // +16
	Common::Array<LogicState> _logicStates; // +28
};

/** CHelpController, the controller of SC_HELP (pushed over the game scene) */
class HelpController : public ISceneController {
public:
	explicit HelpController(int sceneId);
	~HelpController() override {}

	void onSceneInit() override;
	void onShow() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override {}
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool isInventoryRendered() override { return true; }

	/** CHelpController::CalculationPostHelp: the place of the help scene (hero, scroll) */
	void calculationPostHelp(float &x, float &y, float centerX, float centerY, float sizeX, float sizeY, float scrollX, float scrollY) const;

private:
	float _width = 0; // +12: the size of the first picture of the scene
	float _height = 0; // +16
	AniObject *_hero = nullptr; // +20: ANI_MAN of SC_COMMON
};

/** CHelp (CSingleton, here NGIEngine::_help): the help items of help.xml and the current chapter */
class Help : public GObject {
public:
	/** CHelp::CHelp */
	Help();
	/** CHelp::~CHelp */
	~Help() override;

	/** CHelp::Init: reads the file */
	void init(const char *path);
	/** CHelp::CleanXml: chapter 0, every item enabled */
	void cleanXml() override;
	/** CHelp::SetXmlData: "chapter" and the "enable" of every HELP */
	void setXmlData(const XmlNode &node) override;
	/** CHelp::GetXmlData (15187C), GetSavePath (151F50): help.sav */
	void getXmlData(Common::String &text) override;
	Common::String getSavePath(bool temp) override;
	/** the part of the ScummVM savegame */
	void syncGame(Common::Serializer &s);

	/** CHelp::SetChapter: the chapter only grows */
	void setChapter(uint32 chapter);
	/** CHelp::DisableHelpWithId: the item with the picture of the id is disabled */
	void disableHelpWithId(uint id);
	/** CHelp::OnShowScene: the help of the arcades is disabled in the scene that shows it itself */
	void onShowScene(int sceneId);
	/** CHelp::Hide: the pictures hide and the scene SC_HELP is popped */
	void hide();
	/** CHelp::Show: the first item of the chapter that shows goes over the scene (pushes SC_HELP) */
	void show();

private:
	ISceneController *_controller = nullptr; // +8: the controller of SC_HELP (CHelpController)
	Common::Array<HelpItem *> _items; // +12
	uint32 _chapter = 0; // +24
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_HELP_H
