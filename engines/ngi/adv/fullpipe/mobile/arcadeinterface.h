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


#ifndef NGI_ARCADEINTERFACE_H
#define NGI_ARCADEINTERFACE_H

#include "common/hashmap.h"
#include "common/rect.h"
#include "common/serializer.h"

#include "ngi/objects.h"

namespace NGI {

class GuiElement;
class GuiProgressBar;
class PictureObject;

namespace Fullpipe {


/** CArcadeInterface: the row of icons (lives, hits, balls) and the skip button of an arcade */
class ArcadeInterface : public GObject {
public:
	enum State { kScrollingIn, kShown, kScrollingOut, kHidden };

	ArcadeInterface();

	/** x, y: the first icon, step: to the next; `active` of `total` icons are full */
	void init(float x, float y, float stepX, float stepY, int total, int active, bool vertical);
	void render(Common::Point scroll = Common::Point());
	void update(uint32 elapsed);
	void scrollIn();
	void scrollOut();

	void incCounter();
	void decCounter();
	void setCounter(int active) { _active = active; }
	int getCounter() const { return _active; }
	State getState() const { return _state; }

	/** CArcadeInterface::GetXmlData / SetXmlData (arcades.sav), not hooked into the savegames yet */
	void syncProgress(Common::Serializer &s);
	/** CArcadeInterface::CleanXml */
	void cleanProgress();

private:
	friend struct NGI::XmlCheck;

	typedef Common::HashMap<int, float> TimeMap;

	void loadLimits();

	float _x = 0;
	float _y = 0;
	float _stepX = 0;
	float _stepY = 0;
	float _offsetX = 0;
	float _offsetY = 0;
	float _speedX = 0;
	float _speedY = 0;
	State _state = kHidden;
	int _total = 0;
	int _active = 0;
	PictureObject *_passive = nullptr;
	PictureObject *_full = nullptr;

	GuiElement *_skipButton = nullptr;
	GuiProgressBar *_skipProgress = nullptr;
	GuiElement *_skipHighlight = nullptr;
	GuiElement *_skipBackground = nullptr;
	int _blinkTime = 0;
	int _arcadeSceneId = 0; // the scene of the arcade that is shown, 0: none
	TimeMap _progress; // the milliseconds spent in an arcade (by the id of its scene)
	TimeMap _limits; // the milliseconds until it can be skipped
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif
