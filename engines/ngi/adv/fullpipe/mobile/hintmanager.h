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

#ifndef NGI_FULLPIPE_HINTMANAGER_H
#define NGI_FULLPIPE_HINTMANAGER_H

#include "common/array.h"
#include "common/stablemap.h"
#include "common/str.h"

#include "ngi/gobject.h"

namespace Common {
class Serializer;
}

namespace NGI {

class BitmapFont;
class Scene;
class XmlNode;

namespace Fullpipe {


/** CHintInfo (32 bytes), one hint of hints.xml: the text over an arcade scene and its show state */
struct HintInfo {
	Common::String _text; // +0: "text_id"
	float _x = 150; // +4: "pos"
	float _y = 550; // +8
	float _width = 520; // +12: "size"
	float _height = 50; // +16
	const BitmapFont *_font = nullptr; // +20: "font"
	int _time = -1; // +24: the milliseconds that the hint is shown, -1 while it is not
	bool _shown = false; // +28: CHintManager::SetShown; the only field that is saved
	bool _hideCondition = false; // +29: CHintManager::SetHideCondition: hides after 10 seconds
};

/** CHintManager (CSingleton, here NGIEngine::_hintManager): the hints of hints.xml by scene */
class HintManager : public GObject {
public:
	/** CHintManager::CHintManager */
	HintManager();
	/** CHintManager::~CHintManager */
	~HintManager() override;

	/** CHintManager::Init: reads the file */
	void init(const char *path);
	/** D6516: the texts of the hints in the language of the game */
	void relocalize();
	/** CHintManager::CleanXml: no hint was shown (a new game, a load) */
	void cleanXml() override;
	/** CHintManager::SetXmlData: the saved "show" of every HINT (scene, num) */
	void setXmlData(const XmlNode &node) override;
	/** CHintManager::GetXmlData (152660), GetSavePath: hints.sav */
	void getXmlData(Common::String &text) override;
	Common::String getSavePath(bool temp) override;
	/** the part of the ScummVM savegame: the show fields in the order of the scenes */
	void syncGame(Common::Serializer &s);

	/** CHintManager::OnUpdate: the time of the shown hints; a hide condition hides after 10 s */
	void onUpdate(uint32 elapsed);
	/** CHintManager::ShowHint: shows hint num of the scene (HINT_TEXT), its time starts at time */
	void showHint(Scene *scene, int num, int time);
	/** CHintManager::HideHint: HINT_TEXT of the scene is hidden */
	void hideHint(Scene *scene);
	/** CHintManager::SetShown */
	void setShown(Scene *scene, int num);
	/** CHintManager::SetHideCondition: a hint that is shown hides when its time is over */
	void setHideCondition(Scene *scene, int num);

private:
	// +8: std::map<unsigned int, std::vector<CHintInfo>> by the id of the scene
	Common::StableMap<uint32, Common::Array<HintInfo> > _hints;
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_HINTMANAGER_H
