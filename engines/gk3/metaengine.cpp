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

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/standard-actions.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"

#include "graphics/surface.h"

#include "gk3/gk3.h"
#include "gk3/saveload.h"
#include "gk3/Engine/Input/InputActions.h"

class GK3MetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override {
		return "gk3";
	}

	Common::Error createInstance(OSystem *syst, Engine **engine, const ADGameDescription *desc) const override {
		*engine = new GK3::GK3Engine(syst, desc);
		return Common::kNoError;
	}

	bool hasFeature(MetaEngineFeature f) const override {
		// Saves are in ScummVM's extended format (G-Engine's payload followed by a standard header), named <target>.NNN.
		// That gives us listing, deleting and metadata (description, date, play time, thumbnail) from MetaEngine.
		return (f == kSupportsListSaves) ||
			   (f == kSupportsDeleteSave) ||
			   (f == kSupportsLoadingDuringStartup) ||
			   (f == kSavesSupportMetaInfo) ||
			   (f == kSavesSupportThumbnail) ||
			   (f == kSavesSupportCreationDate) ||
			   (f == kSavesSupportPlayTime) ||
			   (f == kSimpleSavesNames) ||
			   (f == kSavesUseExtendedFormat);
	}

	// The slot above this one is reserved for the quick save (F5), so user saves can't overwrite it.
	int getMaximumSaveSlot() const override {
		return GK3::SaveIO::getMaxSlot();
	}

	Common::KeymapArray initKeymaps(const char *target) const override;

	void getSavegameThumbnail(Graphics::Surface &thumb) override {
		// The engine can't read the screen back like most engines do (it renders with OpenGL),
		// so the save code provides the thumbnail.
		GK3::SaveIO::copyThumbnail(thumb);
	}
};

namespace {

// Actions that have a standard id get it, so backends can supply default bindings (e.g. for game controllers).
const char *getActionId(int action) {
	switch (action) {
	case GK3::kActionUp:
		return Common::kStandardActionMoveUp;
	case GK3::kActionDown:
		return Common::kStandardActionMoveDown;
	case GK3::kActionLeft:
		return Common::kStandardActionMoveLeft;
	case GK3::kActionRight:
		return Common::kStandardActionMoveRight;
	case GK3::kActionPause:
		return Common::kStandardActionPause;
	case GK3::kActionSkip:
		return Common::kStandardActionSkip;
	case GK3::kActionQuickSave:
		return Common::kStandardActionSave;
	case GK3::kActionQuickLoad:
		return Common::kStandardActionLoad;
	default:
		return GK3::GetInputActionInfo(action).id;
	}
}

} // End of anonymous namespace

Common::KeymapArray GK3MetaEngine::initKeymaps(const char *target) const {
	using namespace Common;

	// The mouse buttons are in their own keymap, which stays enabled while typing (see InputManager::ApplyKeymapState).
	Keymap *mouseKeymap = new Keymap(Keymap::kKeymapTypeGame, GK3::kMouseKeymapId, _("Mouse"));
	Action *act;

	act = new Action(kStandardActionLeftClick, _("Left click"));
	act->setLeftClickEvent();
	act->addDefaultInputMapping("MOUSE_LEFT");
	act->addDefaultInputMapping("JOY_A");
	mouseKeymap->addAction(act);

	act = new Action(kStandardActionMiddleClick, _("Middle click"));
	act->setMiddleClickEvent();
	act->addDefaultInputMapping("MOUSE_MIDDLE");
	mouseKeymap->addAction(act);

	act = new Action(kStandardActionRightClick, _("Right click"));
	act->setRightClickEvent();
	act->addDefaultInputMapping("MOUSE_RIGHT");
	act->addDefaultInputMapping("JOY_B");
	mouseKeymap->addAction(act);

	// The keyboard actions, one keymap per context so the same key can be used on different screens without a conflict.
	// Each action stands for the key game code checks for that function (see InputActions.h).
	KeymapArray keymaps;
	keymaps.push_back(mouseKeymap);
	for (int c = 0; c < (int)GK3::KeymapContext::Count; ++c) {
		GK3::KeymapContext context = (GK3::KeymapContext)c;
		Keymap *keymap = new Keymap(Keymap::kKeymapTypeGame, GK3::GetKeymapContextId(context), _(GK3::GetKeymapContextName(context)));
		for (int i = 0; i < GK3::kActionCount; ++i) {
			const GK3::InputActionInfo &info = GK3::GetInputActionInfo(i);
			if (info.context != context)
				continue;

			act = new Action(getActionId(i), _(info.description));
			act->setCustomEngineActionEvent(i);
			for (uint j = 0; j < ARRAYSIZE(info.defaultInputs); ++j) {
				if (info.defaultInputs[j])
					act->addDefaultInputMapping(info.defaultInputs[j]);
			}
			keymap->addAction(act);
		}
		keymaps.push_back(keymap);
	}
	return keymaps;
}

#if PLUGIN_ENABLED_DYNAMIC(GK3)
REGISTER_PLUGIN_DYNAMIC(GK3, PLUGIN_TYPE_ENGINE, GK3MetaEngine);
#else
REGISTER_PLUGIN_STATIC(GK3, PLUGIN_TYPE_ENGINE, GK3MetaEngine);
#endif
