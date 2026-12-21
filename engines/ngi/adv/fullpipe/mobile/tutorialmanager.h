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

#ifndef NGI_FULLPIPE_TUTORIALMANAGER_H
#define NGI_FULLPIPE_TUTORIALMANAGER_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/gobject.h"
#include "ngi/xmlnode.h"

namespace Common {
class Serializer;
}

namespace NGI {

namespace Fullpipe {

/** CArrowData (36 bytes): the arrow of a tutorial, points at a place or an object */
struct TutorialArrow {
	float x = 0; // +0
	float y = 0; // +4
	int view = 0; // +8: "view"
	bool shown = false; // +12: "is"
	int angle = 0; // +16
	int objectId = 0; // +20: "obj"
	int sceneId = 0; // +24: "scene"
	float offsetX = 0; // +28: "offset"
	float offsetY = 0; // +32
};

/** CTutorial: entry of tutorials.xml; state 0 unread, 1 waiting, 2 active, 3 (as 2), 4 done */
class Tutorial {
public:
	Tutorial();

	/** CTutorial::Init */
	bool init(const XmlNode &node);
	/** CTutorial::SetXmlData: "curState" */
	void setXmlData(const XmlNode &node);
	/** CTutorial::GetXmlData (1A2AFC) */
	void getXmlData(Common::String &text) const;
	void cleanXml() { _state = 0; }
	void setState(int state) { _state = state; }
	/** CTutorial::GetArrowData: the arrow of the index (the original copies it) */
	const TutorialArrow &getArrowData(int index) const { return _arrows[index]; }

	Common::String _id; // +0
	int _sceneId = 0; // +4: "scene"
	Common::String _text; // +8: the text of "text_id"
	int _state = 0; // +12
	bool _isExtra = false; // +16
	bool _isArcade = false; // +17
	bool _deferredFinish = false; // +18
	Common::Array<TutorialArrow> _arrows; // +20
	bool _isButton = false; // +32: CLOUD "isButton"
	int _viewButton = 0; // +36
	int _view = 0; // +40: the cloud
	float _leftOffset = 0; // +44: TEXT
	float _topOffset = 0; // +48
	float _rightOffset = 0; // +52
	float _bottomOffset = 0; // +56
	bool _isMirror = false; // +60: BEARDED
	float _beardedX = -1; // +64
	float _beardedY = -1; // +68
};

/** CTutorialManager (CSingleton, NGIEngine::_tutorialManager): the tutorials and the active one */
class TutorialManager : public GObject {
public:
	TutorialManager();
	~TutorialManager() override;

	/** CTutorialManager::Init: reads the file */
	void init(const char *path);
	/** D6516: the texts of the tutorials in the language of the game */
	void relocalize();
	void activate() { _active = true; }
	bool isActive() const { return _active; }
	/** CTutorialManager::Deactivate: non-extra, non-arcade tutorials finish; no message if no scene */
	void deactivate(bool sendMessage = true);
	Tutorial *findTutorial(const Common::String &id) const;
	Tutorial *findActiveTutorial() const;
	void finishTutorial(const Common::String &id);
	void finishActiveTutorial();
	bool isTutorialCompleted() const;
	/** CTutorialManager::ShowTutorial: pushes SC_TUTORIAL (finishes it if the manager is off) */
	bool showTutorial(Tutorial *tutorial);
	bool activateTutorialAnyScene(const Common::String &id);
	bool activateTutorial(const Common::String &id);
	/** CTutorialManager::SetXmlData and CleanXml: the saved state */
	void setXmlData(const XmlNode &node) override;
	void cleanXml() override;
	/** CTutorialManager::GetSavePath (1A3240) and GetXmlData (1A2B70) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	/** CTutorialManager::GetXmlData and SetXmlData for the savegames: isActive, the tutorial states */
	void syncGame(Common::Serializer &s);

private:
	Common::Array<Tutorial *> _tutorials; // +8
	bool _active = true; // +20
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_TUTORIALMANAGER_H
