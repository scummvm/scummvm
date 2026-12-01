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


#include "common/formats/xmlparser.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/inventory.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/fullpipe/mobile/arcadeinterface.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/inventorycontroller.h"

namespace NGI {

namespace {

const int kPicPassive = 23154; // PIC_ARC_PASSIVE
const int kPicActive = 23155; // PIC_ARC_ACTIVE
const int kSoundSkipBlink = 23542; // SND_CMN_084
const int kBlinkTime = 1250; // the highlight of the skip button blinks for this long
const int kBlinkPeriod = 250;
const float kScrollSpeed = 0.1f; // pixels per millisecond
const float kScrollDistance = 100.0f;

// skip.xml: <ARCADE id="SC_4" counter="60"/> the seconds of an arcade until it can be skipped
class SkipParser : public Common::XMLParser {
public:
	explicit SkipParser(Common::HashMap<int, float> &limits) : _limits(limits) {}

private:
	Common::HashMap<int, float> &_limits;

	CUSTOM_XML_PARSER(SkipParser) {
		XML_KEY(ARCADES)
			XML_KEY(ARCADE)
				XML_PROP(id, true)
				XML_PROP(counter, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_ARCADES(ParserNode *) { return true; }

	bool parserCallback_ARCADE(ParserNode *node) {
		uint32 id;
		if (!g_ngi->_gameProject->_objectIds.findId(node->values["id"], id))
			return true;
		_limits[static_cast<int16>(id)] = atof(node->values.getValOrDefault("counter", "120").c_str()) * 1000.0f;
		return true;
	}
};

} // End of anonymous namespace

// CArcadeInterface::CArcadeInterface
ArcadeInterface::ArcadeInterface() {
	uint32 commonId;
	if (g_ngi->_gameProject->_objectIds.findId("SC_COMMON", commonId)) {
		if (Scene *common = g_ngi->findScene(static_cast<int16>(commonId))) {
			_passive = common->findPictureObjectById(kPicPassive, 0);
			_full = common->findPictureObjectById(kPicActive, 0);
		}
	}

	// the elements of the inventory scene
	_skipButton = getElement("BTN_SKIP_ARCADE");
	_skipProgress = static_cast<GuiProgressBar *>(getElement("PRG_SKIP_ARCADE"));
	_skipBackground = getElement("BGR_SKIP_ARCADE");
	_skipHighlight = getElement("HLT_SKIP_ARCADE");

	loadLimits();
}

GuiElement *ArcadeInterface::getElement(const char *id) const {
	Scene *scene = g_ngi->_inventory;
	return scene && scene->_guiManager ? scene->_guiManager->getElement(id) : nullptr;
}

void ArcadeInterface::loadLimits() {
	SkipParser parser(_limits);
	if (!parser.loadFile("data/skip.xml") || !parser.parse())
		warning("Could not read skip.xml");
}

// CArcadeInterface::Init: icons near an edge move out to the widescreen edge
void ArcadeInterface::init(float x, float y, float stepX, float stepY, int total, int active, bool vertical) {
	if (x > g_ngi->gameWidth() - 200.0f)
		x += g_ngi->_wideOfs;
	else if (x < 200.0f)
		x -= g_ngi->_wideOfs;
	_x = x;
	_y = y;
	_stepX = stepX;
	_stepY = stepY;
	_total = total;
	_active = active;
	_speedX = vertical ? 0.0f : kScrollSpeed;
	_speedY = vertical ? kScrollSpeed : 0.0f;
}

void ArcadeInterface::render(Common::Point scroll) {
	if (_state == kHidden)
		return;

	for (int i = 0; i < _total; i++) {
		PictureObject *icon = i < _active ? _full : _passive;
		if (!icon)
			continue;
		const float x = (_x - _offsetX) - scroll.x + i * _stepX;
		const float y = (_y - _offsetY) - scroll.y + i * _stepY;
		// CArcadeInterface::Render (146768): CVisibleObject::RenderAtPos loads the texture
		icon->renderAtPos((int)x, (int)y);
	}
}

void ArcadeInterface::incCounter() {
	if (_active < _total)
		_active++;
}

void ArcadeInterface::decCounter() {
	if (_active)
		_active--;
}

void ArcadeInterface::update(uint32 elapsed) {
	if (_arcadeSceneId) {
		float &progress = _progress[_arcadeSceneId];
		const float limit = _limits[_arcadeSceneId];
		if (progress >= 0) {
			if (limit > progress) {
				progress += elapsed;
				if (limit > progress) {
					if (_skipProgress)
						_skipProgress->setFraction(progress / limit);
					_blinkTime = 0;
				} else {
					// the time is up: the skip button works
					if (_skipProgress)
						_skipProgress->hide();
					if (_skipButton)
						_skipButton->activate();
				}
			} else if (_blinkTime < kBlinkTime) {
				_blinkTime += elapsed;
				if ((_blinkTime / kBlinkPeriod) & 1) {
					if (_skipHighlight)
						_skipHighlight->hide();
				} else {
					if (_skipHighlight)
						_skipHighlight->show();
					const Sound *sound = g_ngi->findSound(kSoundSkipBlink);
					if (sound && !sound->isPlaying())
						g_ngi->playSound(kSoundSkipBlink, 0);
				}
			}
		}
	}

	if (_state == kShown || _state == kHidden)
		return;

	if (_state == kScrollingIn) {
		_offsetX -= elapsed * _speedX;
		_offsetY -= elapsed * _speedY;
		if (ABS(_offsetX) > kScrollDistance || ABS(_offsetY) > kScrollDistance) {
			_offsetX = _offsetX != 0 ? -kScrollDistance : 0;
			_offsetY = _offsetY != 0 ? -kScrollDistance : 0;
			_state = kShown;
		}
	} else {
		_offsetX += elapsed * _speedX;
		_offsetY += elapsed * _speedY;
		if (_offsetX > 0 || _offsetY > 0) {
			_offsetX = 0;
			_offsetY = 0;
			_state = kHidden;
		}
	}
}

void ArcadeInterface::scrollIn() {
	if (_state != kShown) {
		_state = kScrollingIn;
		// CArcadeInterface::ScrollIn: CInventoryController::ScrollOut takes the bar out of the screen
		static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->scrollOut();
	}

	_arcadeSceneId = g_ngi->_currentScene->_sceneId;
	if (!_progress.contains(_arcadeSceneId))
		_progress[_arcadeSceneId] = 0;

	const bool timeIsUp = _limits[_arcadeSceneId] <= _progress[_arcadeSceneId];
	if (timeIsUp) {
		if (_skipButton)
			_skipButton->activate();
		if (_skipProgress)
			_skipProgress->hide();
	} else {
		if (_skipButton)
			_skipButton->deactivate();
		if (_skipProgress)
			_skipProgress->show();
	}

	// CArcadeInterface::ScrollIn: the skip button follows the side of the screen the icons are on
	float x = _arcadeSceneId == SC_8 ? 73.0f : 13.0f;
	if (_x > g_ngi->gameWidth() - 200.0f)
		x += g_ngi->_wideOfs;
	else if (_x < 200.0f)
		x -= g_ngi->_wideOfs;
	GuiElement *positioned[] = { _skipButton, _skipProgress, _skipHighlight };
	for (GuiElement *element : positioned) {
		if (element)
			element->setPos(Common::Point((int)x, 11));
	}
	if (_skipBackground)
		_skipBackground->setPos(Common::Point((int)(x - 13.0f), 0));

	if (_skipButton)
		_skipButton->show();
	if (_skipBackground)
		_skipBackground->show();
	if (_skipHighlight)
		_skipHighlight->hide();
}

void ArcadeInterface::scrollOut() {
	if (_state != kHidden) {
		_state = kScrollingOut;
		static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->scrollIn();
		GuiElement *hidden[] = { _skipButton, _skipProgress, _skipBackground, _skipHighlight };
		for (GuiElement *element : hidden) {
			if (element)
				element->hide();
		}
	}
	_arcadeSceneId = 0;
}

// CArcadeInterface::GetXmlData and SetXmlData: <ARCADES><ARCADE id counter/></ARCADES>
void ArcadeInterface::syncProgress(Common::Serializer &s) {
	uint32 count = _progress.size();
	s.syncAsUint32LE(count);
	if (s.isSaving()) {
		for (const auto &entry : _progress) {
			int id = entry._key;
			float time = entry._value;
			s.syncAsSint32LE(id);
			s.syncAsFloatLE(time);
		}
	} else {
		_progress.clear();
		for (uint32 i = 0; i < count; i++) {
			int id = 0;
			float time = 0;
			s.syncAsSint32LE(id);
			s.syncAsFloatLE(time);
			_progress[id] = time;
		}
	}
}

void ArcadeInterface::cleanProgress() {
	_progress.clear();
	_arcadeSceneId = 0;
}

} // End of namespace NGI
