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

#include "harold/bcb/options.h"
#include "common/config-manager.h"
#include "common/fs.h"
#include "common/language.h"
#include "common/str-array.h"
#include "common/translation.h"
#include "gui/ThemeEval.h"
#include "gui/gui-manager.h"
#include "gui/widget.h"
#include "gui/widgets/popup.h"
#include "harold/bcb/translation.h"

namespace BCB {

static const char *const kTextLanguageConfigKey = "bcb_text_language";

class BCBOptionsWidget : public GUI::OptionsContainerWidget {
public:
	BCBOptionsWidget(GUI::GuiObject *boss, const Common::String &name, const Common::String &domain);

	void load() override;
	bool save() override;

private:
	void defineLayout(GUI::ThemeEval &layouts, const Common::String &layoutName, const Common::String &overlayedLayout) const override;

	Common::StringArray _languageCodes;
	GUI::PopUpWidget *_textLanguagePopUp;
	GUI::CheckboxWidget *_cinematicMode;
};

BCBOptionsWidget::BCBOptionsWidget(GUI::GuiObject *boss, const Common::String &name, const Common::String &domain)
	: OptionsContainerWidget(boss, name, "BCBGameOptionsDialog", domain),
	  _textLanguagePopUp(nullptr) {

	Common::Array<TranslationPackageDefinition> packages;
	if (Common::parseLanguage(ConfMan.get("language", domain)) != Common::KO_KOR)
		listAvailableTranslationPackages(Common::FSNode(ConfMan.getPath("path", domain)), packages, domain);
	if (!packages.empty()) {
		GUI::StaticTextWidget *languageLabel = new GUI::StaticTextWidget(
			widgetsBoss(),
			_dialogLayout + ".text_language_desc",
			_("Translation:"),
			_("Choose a translation package or use the original language"));
		languageLabel->setAlign(Graphics::kTextAlignRight);

		_textLanguagePopUp = new GUI::PopUpWidget(
			widgetsBoss(),
			_dialogLayout + ".text_language",
			_("Choose a translation package or use the original language"));

		_languageCodes.push_back("");
		_textLanguagePopUp->appendEntry(_("Original"), 0);

		for (uint i = 0; i < packages.size(); ++i) {
			const TranslationPackageDefinition &package = packages[i];
			_languageCodes.push_back(package.code);
			_textLanguagePopUp->appendEntry(package.displayName.c_str(), _languageCodes.size() - 1);
		}
	}

	_cinematicMode = new GUI::CheckboxWidget(widgetsBoss(), _dialogLayout + ".cinematic_mode",
		_("Cinematic mode"), _("Show full-width videos and overlay choices on scene images"));
}

void BCBOptionsWidget::load() {
	_cinematicMode->setState(ConfMan.hasKey("bcb_cinematic_layout", _domain) && ConfMan.getBool("bcb_cinematic_layout", _domain));
	if (!_textLanguagePopUp)
		return;

	uint32 selectedTag = 0;
	Common::ConfigManager::Domain *gameConfig = ConfMan.getDomain(_domain);
	if (gameConfig) {
		Common::String selectedCode;
		gameConfig->tryGetVal(kTextLanguageConfigKey, selectedCode);
		for (uint i = 0; i < _languageCodes.size(); ++i) {
			if (_languageCodes[i].equalsIgnoreCase(selectedCode)) {
				selectedTag = i;
				break;
			}
		}
	}

	_textLanguagePopUp->setSelectedTag(selectedTag);
}

bool BCBOptionsWidget::save() {
	ConfMan.setBool("bcb_cinematic_layout", _cinematicMode->getState(), _domain);
	if (!_textLanguagePopUp)
		return true;

	const uint32 selectedTag = _textLanguagePopUp->getSelectedTag();
	if (selectedTag > 0 && selectedTag < _languageCodes.size())
		ConfMan.set(kTextLanguageConfigKey, _languageCodes[selectedTag], _domain);
	else
		ConfMan.removeKey(kTextLanguageConfigKey, _domain);

	return true;
}

void BCBOptionsWidget::defineLayout(GUI::ThemeEval &layouts, const Common::String &layoutName, const Common::String &overlayedLayout) const {
	layouts.addDialog(layoutName, overlayedLayout);
	layouts.addLayout(GUI::ThemeLayout::kLayoutVertical).addPadding(0, 0, 0, 0);
	if (_textLanguagePopUp) {
		const int spacing = layouts.getVar("Globals.GameOptions.Spacing", (g_gui.useLowResGUI() ? 6 : 10) * g_gui.getScaleFactor());
		layouts.addLayout(GUI::ThemeLayout::kLayoutHorizontal, spacing, GUI::ThemeLayout::kItemAlignCenter)
			.addPadding(0, 0, 0, 0)
			.addWidget("text_language_desc", "GameOptionsLabel")
			.addWidget("text_language", "PopUp")
		.closeLayout()
		.addSpace((g_gui.useLowResGUI() ? 2 : 5) * g_gui.getScaleFactor());
	}
	layouts.addWidget("cinematic_mode", "Checkbox");
	layouts.closeLayout().closeDialog();
}

GUI::OptionsContainerWidget *createTranslationOptionsWidget(GUI::GuiObject *boss, const Common::String &name, const Common::String &target) {
	return new BCBOptionsWidget(boss, name, target);
}

} // End of namespace BCB
