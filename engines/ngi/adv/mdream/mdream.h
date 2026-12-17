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

#ifndef NGI_MDREAM_MDREAM_H
#define NGI_MDREAM_MDREAM_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/scene.h"

namespace NGI {

namespace Mdream {

enum {
	kScreenWidth = 640,
	kScreenHeight = 480
};

/** The build of 1999 (Czech) plays by the rules of its exe, which differ in some places */
inline bool czechRules() {
	return g_ngi->_gameVersion >= 199907;
}

/** The file of the project has the scenes and the objects of the game, nothing else */
class Loader : public GameLoader {
public:
	bool load(MfcArchive &file) override;
	bool loadScene(int sceneId) override;

	/** The picture of the front layer of the forest (g_nikita2Object) */
	Texture *backLayer() { return _backLayer.get(); }
	/** The highlighted door of the cottage (g_doorObject, 44E25C) */
	Texture *doorObject() { return _doorObject.get(); }
	/** The picture drawn after the pictures of the scene (g_hoverObject, 44E258) */
	Texture *&hoverObject() { return _hoverObject; }

private:
	Common::ScopedPtr<Texture> _backLayer;
	Common::ScopedPtr<Texture> _doorObject;
	Texture *_hoverObject = nullptr;
};

class Scene : public NGI::Scene {
public:
	void render(bool clear = true) override;
	void draw() override;
	void loadShadows() override;

	/** Background_clampViewport (40E0C0) */
	void clampViewport();
	/** The view at the left and top, the scrolling stops */
	void setView(int left, int top);
	/** Scene_reset (40F480): the picture and the view go to the start, the objects are reset */
	void reset();
	/** AniObject_drawShadow (40D9A0) */
	void drawShadow(AniObject *ani);

private:
	void updateScroll();
	const Ngb *findShadow(int width) const;
	bool drawBackLayer(AniObject *ani);

	Common::Array<Ngb> _shadowFrames;
};

} // End of namespace Mdream

} // End of namespace NGI

#endif
