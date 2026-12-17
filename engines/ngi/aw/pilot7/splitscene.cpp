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

#include "ngi/ngi.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

// SplitScene_ctorFromArchive (43F510), the load is the one of Scene
SplitScene::SplitScene() : Scene(), _divider(nullptr) {
	memset(&_viewports, 0, sizeof(_viewports));
}

// SplitScene_setViewports (43F680)
bool SplitScene::setViewports(const SplitViewports &viewports) {
	_viewports = viewports;

	PictureObject *divider = findPictureObjectById(static_cast<uint16>(_viewports._dividerId), 0);

	_divider = divider ? divider->getTexture() : nullptr;

	return true;
}

// SplitScene_render (43F550)
void SplitScene::render(bool clear) {
	if (clear)
		g_ngi->_backgroundSurface.clear(0);

	const bool savedActive = g_ngi->_drawClipActive;
	const Common::Point savedOrigin = g_ngi->_drawOrigin;
	const Common::Rect savedClip = g_ngi->_drawClip;

	g_ngi->_drawClipActive = true;

	g_ngi->_drawOrigin = Common::Point(_viewports._dest1[0] - _viewports._src1[0], _viewports._dest1[1] - _viewports._src1[1]);
	g_ngi->_drawClip = Common::Rect(_viewports._src1[0], _viewports._src1[1], _viewports._src1[2], _viewports._src1[3]);
	Scene::render(false);

	g_ngi->_drawOrigin = Common::Point(_viewports._dest2[0] - _viewports._src2[0], _viewports._dest2[1] - _viewports._src2[1]);
	g_ngi->_drawClip = Common::Rect(_viewports._src2[0], _viewports._src2[1], _viewports._src2[2], _viewports._src2[3]);
	Scene::render(false);

	g_ngi->_drawClipActive = savedActive;
	g_ngi->_drawOrigin = savedOrigin;
	g_ngi->_drawClip = savedClip;

	// guard: a scene without the divider picture
	if (_divider)
		_divider->render(_viewports._dest1[2] + 1, _viewports._dest1[1], 0, 0);
}

// Scene_drawViaRender (43F2D0)
void SplitScene::draw() {
	render(false);
}

} // End of namespace Pilot7

} // End of namespace NGI
