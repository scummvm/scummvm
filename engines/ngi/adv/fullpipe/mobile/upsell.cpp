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
#include "ngi/guimanager.h"
#include "ngi/render.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/platformservices.h"
#include "ngi/adv/fullpipe/mobile/settings.h"
#include "ngi/adv/fullpipe/mobile/upsell.h"

namespace NGI {

namespace Fullpipe {

// CUpsellController::CUpsellController (19D38C)
UpsellController::UpsellController(int sceneId) : FPGuiController(sceneId) {
}

// CUpsellController::OnRender (19D31E): empty
void UpsellController::onRender(Common::Point scroll) {
}

// CUpsellController::OnUpdate (19D3B4)
void UpsellController::onUpdate(uint32 elapsed) {
	if (_close)
		g_ngi->popScene();
}

// CUpsellController::OnShow (19D6F0)
void UpsellController::onShow() {
	// CFlurryEventManager unlock_show_1/2: analytics not ported (D43)
	GuiElement *button = sceneGuiElement(_scene, "BTN_SC_UPSELL_FREE");
	if (button) {
		// the button goes to the bottom right corner of the screen (CRender +8, +12, +24, +28, +36, +40)
		const Vector2 size = button->getSize();
		const Render &render = g_ngi->_render;
		const float x = (render._marginX + render._offsetX) + static_cast<float>(render._width);
		const float y = (render._marginY + render._offsetY) + static_cast<float>(render._height);
		button->setPos(x - size.x, y - size.y);
		button->activate();
	}
	_close = false;
	if (g_ngi->_gameVersion >= 202104) {
		if (button) // crash guard (D2901)
			button->hideAndDeactivate();
	} else {
		platformQuery("PP_FB_GetFriendsInstalled");
	}
}

// CUpsellController::OnMessage (19D4B8)
void UpsellController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message != "PURCHASE_COMPLETED" || param != g_ngi->settings().getUnlockId())
		return;

	// CFlurryEventManager unlock_all_chapters: analytics not ported (D43)
	g_ngi->settings().setIsFull(true);
	if (Scene *menu = g_ngi->findScene(SC_MAINMENU))
		menu->message(message, param, nullptr);
	if (Scene *scene = g_ngi->getSceneInStack(0))
		scene->message("MSG_COMPLTEUPSELL", "", nullptr);
	g_ngi->popScene();
}

// CUpsellController::OnGuiEvent (19D3C8)
void UpsellController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;

	if (id == "BTN_SC_UPSELL_UNLOCK") {
		showNotImplemented(Common::String::format("PP_storeBeginPurchase(%s)", g_ngi->settings().getUnlockId().c_str()).c_str());
	} else if (id == "BTN_SC_UPSELL_FREE") {
		if (platformQuery("PP_CheckInternetConnection"))
			g_ngi->pushScene(SC_FB_FRIENDS);
	} else if (id == "BTN_SC_UPSELL_CLOSE") {
		if (Scene *scene = g_ngi->getSceneInStack(0))
			scene->message("MSG_CLOSEUPSELL", "", nullptr);
		_close = true;
	}
}

// CUpsellController::OnKeyUp (19D870)
void UpsellController::onKeyUp(uint32 key) {
	if (key == 4) { // AKEYCODE_BACK
		if (Scene *scene = g_ngi->getSceneInStack(0))
			scene->message("MSG_CLOSEUPSELL", "", nullptr);
		_close = true;
	}
	FPGuiController::onKeyUp(key);
}

// CUpsellController::OnMouseLKeyUp (19D326): the click stays in the dialog
bool UpsellController::onMouseLKeyUp(uint32 id, float x, float y) {
	return true;
}

} // End of namespace Fullpipe

} // End of namespace NGI
