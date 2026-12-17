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

#ifndef NGI_FULLPIPE_SAVEGAMEDLG_H
#define NGI_FULLPIPE_SAVEGAMEDLG_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

class PictureObject;

namespace Fullpipe {

class QueryDlgController;

// CSaveGameDlg (0x68 bytes, CFPGuiController), SC_SAVELOAD: the profiles and their last save date.
// Named SaveGameDlgController because the Windows dialog (modal.h) is a class of its own.
class SaveGameDlgController : public FPGuiController {
public:
	/** _SAVEGAME_ITEM (292 bytes): a profile, the digits of its date and its box on screen */
	struct Item {
		Common::String name; // +0, 256 bytes: never written
		bool empty = false; // +256
		byte digits[16] = {}; // +257: dd.mm.yyyy hh:mm as indices into the digit pictures (10 ':', 11 '.', 12 ' ')
		int left = 0; // +276
		int top = 0; // +280
		int right = 0; // +284
		int bottom = 0; // +288
	};

	/** CSaveGameDlg::CSaveGameDlg (19A9A0) */
	explicit SaveGameDlgController(int sceneId);

	/** CSaveGameDlg::Init (19C308): the pictures and the boxes of the 7 profiles; saving or loading */
	bool init(bool saving);
	/** CSaveGameDlg::DoModal (19A9F4): the scene that is drawn below the list */
	bool doModal(Scene *scene);
	/** CSaveGameDlg::GetRetVal (19AA00): the name of the chosen item, empty without a choice */
	Common::String getRetVal() const;
	/** CSaveGameDlg::IsSaving (19AA26) */
	bool isSaving() const {
		return _isSaving;
	}
	/** CSaveGameDlg::PrintTime (19B840): the digits of the time of a profile, false without one */
	bool printTime(int index, Item &item) const;

	void onKeyUp(uint32 key) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onRender(Common::Point scroll) override;

private:
	PictureObject *_bgr = nullptr; // +16
	PictureObject *_okD = nullptr; // +20
	PictureObject *_okL = nullptr; // +24
	PictureObject *_cancelD = nullptr; // +28
	PictureObject *_cancelL = nullptr; // +32
	PictureObject *_emptyD = nullptr; // +36
	PictureObject *_emptyL = nullptr; // +40
	PictureObject *_fullD = nullptr; // +44
	PictureObject *_fullL = nullptr; // +48
	Scene *_menuScene = nullptr; // +52
	bool _isSaving = true; // +56
	QueryDlgController *_queryDlg = nullptr; // +60
	Common::Array<Item> _items; // +64
	Common::Array<PictureObject *> _digitsD; // +76
	Common::Array<PictureObject *> _digitsL; // +88
	int _selected = -1; // +100: 1 ... 7 a profile, 0 cancel
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_SAVEGAMEDLG_H
