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

#ifndef NGI_FULLPIPE_UPSELL_H
#define NGI_FULLPIPE_UPSELL_H

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

namespace Fullpipe {

// CUpsellController (0x14 bytes, CFPGuiController), SC_UPSELL: the offer of the full version.
class UpsellController : public FPGuiController {
public:
	/** CUpsellController::CUpsellController (19D38C) */
	explicit UpsellController(int sceneId);

	void onRender(Common::Point scroll) override;
	void onUpdate(uint32 elapsed) override;
	void onShow() override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	void onKeyUp(uint32 key) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;

private:
	bool _close = false; // +16: the dialog pops itself at the next update
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_UPSELL_H
