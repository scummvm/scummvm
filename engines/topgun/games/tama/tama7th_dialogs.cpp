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

#include "common/endian.h"
#include "common/file.h"
#include "common/path.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "common/util.h"
#include "gui/ThemeEval.h"
#include "gui/gui-manager.h"
#include "gui/widget.h"

#include "topgun/games/tama/tama7th.h"
#include "topgun/games/tama/tama7th_dialogs.h"

namespace Topgun {

enum {
	kTama7thNicknameOkCommand = MKTAG('T', 'M', 'O', 'K'),
	kTama7thNicknameExitCommand = MKTAG('T', 'M', 'E', 'X'),
	kTama7thDialogMargin = 10,
	kTama7thDialogSpacing = 6
};

Common::String Tama7thMessageDialog::removeMnemonic(const Common::String &label, char &mnemonic) {
	Common::String text;
	mnemonic = 0;

	for (uint32 i = 0; i < label.size(); i++) {
		if (label[i] == '&' && i + 1 < label.size()) {
			i++;
			mnemonic = (char)tolower((byte)label[i]);
		}

		text += label[i];
	}

	return text;
}

Tama7thMessageDialog::Tama7thMessageDialog(PluginServices32 *host, const Common::U32String &message, const Common::U32String &defaultButton, const Common::U32String &otherButton)
		: GUI::MessageDialog(message, defaultButton, otherButton), _host(host) {
}

Tama7thMessageDialog::Tama7thMessageDialog(PluginServices32 *host, const Common::U32String &message, const Common::U32String &defaultButton, const Common::U32StringArray &otherButtons)
		: GUI::MessageDialog(message, defaultButton, otherButtons), _host(host) {
}

void Tama7thMessageDialog::setMnemonics(char defaultMnemonic, char otherMnemonic) {
	_defaultMnemonic = defaultMnemonic;
	_otherMnemonic = otherMnemonic;
}

void Tama7thMessageDialog::setEscapeResult(int result) {
	_escapeResult = result;
}

void Tama7thMessageDialog::handleTickle() {
	_host->serviceModalDialog();
	GUI::MessageDialog::handleTickle();
}

void Tama7thMessageDialog::handleKeyDown(Common::KeyState state) {
	if (state.keycode == Common::KEYCODE_RETURN || state.keycode == Common::KEYCODE_KP_ENTER) {
		endDialog(GUI::kMessageOK);
		return;
	}

	if (state.keycode == Common::KEYCODE_ESCAPE) {
		if (_escapeResult >= 0)
			endDialog(_escapeResult);

		return;
	}

	if (state.ascii == 0 || state.ascii > 0x7F)
		return;

	char key = (char)tolower(state.ascii);

	if (key == _defaultMnemonic)
		endDialog(GUI::kMessageOK);
	else if (key == _otherMnemonic)
		endDialog(GUI::kMessageAlt);
}

void Tama7thMessageDialog::endDialog(int result) {
	setResult(result);
	close();
}

Tama7thEditWidget::Tama7thEditWidget(GUI::GuiObject *boss) : GUI::EditTextWidget(boss, 0, 0, 0, 0, Common::U32String()) {
}

void Tama7thEditWidget::selectAll() {
	_selCaretPos = 0;
	setCaretPos(caretVisualPos(_editString.size()));
	setSelectionOffset(_editString.size());
	markAsDirty();
}

void Tama7thEditWidget::handleOtherEvent(const Common::Event &event) {
	GUI::EditTextWidget::handleOtherEvent(event);

	if (_editString.size() > kTama7thEditLimit)
		setEditString(_editString.substr(0, kTama7thEditLimit));
}

bool Tama7thEditWidget::isCharAllowed(Common::u32char_type_t character) const {
	if (!GUI::EditTextWidget::isCharAllowed(character))
		return false;

	if ((int)_editString.size() - ABS(_selOffset) >= kTama7thEditLimit)
		return false;

	Common::String encoded;

	return Common::U32String(character).encode(encoded, Common::kWindows1252, '?') == Common::kStringEncodingResultSucceeded;
}

Tama7thNicknameDialog::Tama7thNicknameDialog(Tama7thPlugin *plugin, PluginServices32 *host)
		: GUI::Dialog(0, 0, 0, 0), _plugin(plugin), _host(host) {
	_nickname = new Tama7thEditWidget(this);
	_owner = new Tama7thEditWidget(this);
	_okButton = new GUI::ButtonWidget(this, 0, 0, 0, 0, Common::U32String(), Common::U32String(), kTama7thNicknameOkCommand);
	_exitButton = new GUI::ButtonWidget(this, 0, 0, 0, 0, Common::U32String(), Common::U32String(), kTama7thNicknameExitCommand);
}

void Tama7thNicknameDialog::setTitle(const Common::String &text) {
	_title = Common::U32String(text, Common::kWindows1252);
}

void Tama7thNicknameDialog::setItemText(uint32 item, const Common::String &text) {
	switch (item) {
	case kTama7thDialogItemOk:
		_okButton->setLabel(Common::U32String(Tama7thMessageDialog::removeMnemonic(text, _okMnemonic), Common::kWindows1252));
		break;
	case kTama7thDialogItemExit:
		_exitButton->setLabel(Common::U32String(Tama7thMessageDialog::removeMnemonic(text, _exitMnemonic), Common::kWindows1252));
		break;
	case kTama7thDialogItemNicknamePrompt:
		_nicknamePrompt = Common::U32String(text, Common::kWindows1252);
		break;
	case kTama7thDialogItemOwnerPrompt:
		_ownerPrompt = Common::U32String(text, Common::kWindows1252);
		break;
	case kTama7thDialogItemNickname:
		_nickname->setEditString(Common::U32String(text, Common::kWindows1252));
		break;
	case kTama7thDialogItemOwner:
		_owner->setEditString(Common::U32String(text, Common::kWindows1252));
		break;
	default:
		break;
	}
}

Common::String Tama7thNicknameDialog::getItemText(uint32 item, uint32 size) const {
	Tama7thEditWidget *widget = getEditItem(item);
	if (!widget || size == 0)
		return Common::String();

	Common::String text = widget->getEditString().encode(Common::kWindows1252);
	if (text.size() >= size)
		text = text.substr(0, size - 1);

	return text;
}

void Tama7thNicknameDialog::setItemFocus(uint32 item) {
	Tama7thEditWidget *widget = getEditItem(item);
	if (widget)
		setFocusWidget(widget);
}

void Tama7thNicknameDialog::selectItemText(uint32 item) {
	Tama7thEditWidget *widget = getEditItem(item);
	if (widget)
		widget->selectAll();
}

void Tama7thNicknameDialog::endDialog(int result) {
	setResult(result);
	close();
}

void Tama7thNicknameDialog::open() {
	GUI::Dialog::open();

	_plugin->nicknameDialogProc(*this, kTama7thDialogInit, 0);
	reflowLayout();

	setItemFocus(kTama7thDialogItemNickname);
	selectItemText(kTama7thDialogItemNickname);
}

void Tama7thNicknameDialog::reflowLayout() {
	int16 screenWidth = 0;
	int16 screenHeight = 0;
	const Common::Rect safeArea = g_system->getSafeOverlayArea(&screenWidth, &screenHeight);

	int buttonWidth = g_gui.xmlEval()->getVar("Globals.Button.Width", 0);
	int buttonHeight = g_gui.xmlEval()->getVar("Globals.Button.Height", 0);

	int maximumWidth = safeArea.width() - 4 * kTama7thDialogMargin;
	int width = 2 * buttonWidth + kTama7thDialogMargin;

	Common::Array<Common::U32String> lines;
	width = MAX(width, g_gui.getFont().wordWrapText(_nicknamePrompt, maximumWidth, lines));
	lines.clear();
	width = MAX(width, g_gui.getFont().wordWrapText(_ownerPrompt, maximumWidth, lines));
	width = MIN(width, maximumWidth);

	_w = width + 2 * kTama7thDialogMargin;

	int top = layoutLines(_titleLines, _title, kTama7thDialogMargin, width) + kTama7thDialogSpacing;

	top = layoutLines(_nicknamePromptLines, _nicknamePrompt, top, width);
	_nickname->setPos(kTama7thDialogMargin, top);
	_nickname->setSize(width, kLineHeight + 2);
	top += kLineHeight + 2 + kTama7thDialogSpacing;

	top = layoutLines(_ownerPromptLines, _ownerPrompt, top, width);
	_owner->setPos(kTama7thDialogMargin, top);
	_owner->setSize(width, kLineHeight + 2);
	top += kLineHeight + 2 + kTama7thDialogMargin;

	int left = (_w - 2 * buttonWidth - kTama7thDialogMargin) / 2;
	_okButton->setPos(left, top);
	_okButton->setSize(buttonWidth, buttonHeight);
	_exitButton->setPos(left + buttonWidth + kTama7thDialogMargin, top);
	_exitButton->setSize(buttonWidth, buttonHeight);

	_h = top + buttonHeight + kTama7thDialogMargin;
	_x = (screenWidth - _w) / 2;
	_y = (screenHeight - _h) / 2;

	safeArea.constrain(_x, _y, _w, _h);

	GUI::Dialog::reflowLayout();
}

void Tama7thNicknameDialog::handleTickle() {
	_host->serviceModalDialog();
	GUI::Dialog::handleTickle();
}

void Tama7thNicknameDialog::handleKeyDown(Common::KeyState state) {
	if (state.keycode == Common::KEYCODE_RETURN || state.keycode == Common::KEYCODE_KP_ENTER) {
		_plugin->nicknameDialogProc(*this, kTama7thDialogCommand, kTama7thDialogItemOk);
		return;
	}

	if (state.keycode == Common::KEYCODE_ESCAPE) {
		_plugin->nicknameDialogProc(*this, kTama7thDialogCommand, kTama7thDialogItemExit);
		return;
	}

	if (state.keycode == Common::KEYCODE_TAB) {
		uint32 item = kTama7thDialogItemNickname;
		if (getFocusWidget() == _nickname)
			item = kTama7thDialogItemOwner;

		setItemFocus(item);
		selectItemText(item);
		return;
	}

	if (state.hasFlags(Common::KBD_ALT) && state.keycode == _okMnemonic) {
		_plugin->nicknameDialogProc(*this, kTama7thDialogCommand, kTama7thDialogItemOk);
		return;
	}

	if (state.hasFlags(Common::KBD_ALT) && state.keycode == _exitMnemonic) {
		_plugin->nicknameDialogProc(*this, kTama7thDialogCommand, kTama7thDialogItemExit);
		return;
	}

	GUI::Dialog::handleKeyDown(state);
}

void Tama7thNicknameDialog::handleCommand(GUI::CommandSender *sender, uint32 command, uint32 data) {
	if (command == kTama7thNicknameOkCommand)
		_plugin->nicknameDialogProc(*this, kTama7thDialogCommand, kTama7thDialogItemOk);
	else if (command == kTama7thNicknameExitCommand)
		_plugin->nicknameDialogProc(*this, kTama7thDialogCommand, kTama7thDialogItemExit);
	else
		GUI::Dialog::handleCommand(sender, command, data);
}

Tama7thEditWidget *Tama7thNicknameDialog::getEditItem(uint32 item) const {
	if (item == kTama7thDialogItemNickname)
		return _nickname;

	if (item == kTama7thDialogItemOwner)
		return _owner;

	return nullptr;
}

int Tama7thNicknameDialog::layoutLines(Common::Array<GUI::StaticTextWidget *> &widgets, const Common::U32String &text, int top, int width) {
	Common::Array<Common::U32String> lines;
	g_gui.getFont().wordWrapText(text, width, lines);

	while (widgets.size() > lines.size()) {
		GUI::StaticTextWidget *widget = widgets.back();
		widgets.pop_back();
		removeWidget(widget);
		delete widget;
	}

	while (widgets.size() < lines.size())
		widgets.push_back(new GUI::StaticTextWidget(this, 0, 0, 0, 0, Common::U32String(), Graphics::kTextAlignCenter));

	for (uint32 i = 0; i < lines.size(); i++) {
		widgets[i]->setPos(kTama7thDialogMargin, top);
		widgets[i]->setSize(width, kLineHeight);
		widgets[i]->setLabel(lines[i]);
		top += kLineHeight;
	}

	return top;
}

int32 Tama7thPlugin::messageBoxScriptStringArg(uint32 caption, uint32 text, int32 argument, uint32 style, bool format) {
	Common::String title = _resources.loadString(caption);
	Common::String message = _resources.loadString(text);

	if (title.empty() || message.empty())
		return 0;

	if (format && argument != 0) {
		const char *string = _host->getString(argument);
		if (!string) {
			warning("Tama7thPlugin::messageBoxScriptStringArg(): the string %d does not exist", argument);
			string = "";
		}

		message = Common::String::format(message.c_str(), string);
	}

	return showMessageBox(title, message, style);
}

int32 Tama7thPlugin::messageBoxRawArg(uint32 caption, uint32 text, const char *argument, uint32 style, bool format) {
	Common::String title = _resources.loadString(caption);
	Common::String message = _resources.loadString(text);

	if (title.empty() || message.empty())
		return 0;

	if (format && argument)
		message = Common::String::format(message.c_str(), argument);

	return showMessageBox(title, message, style);
}

int32 Tama7thPlugin::showMessageBox(const Common::String &caption, const Common::String &text, uint32 style) {
	Common::U32String message(caption + "\n\n" + text, Common::kWindows1252);

	switch (style & kTama7thBoxTypeMask) {
	case kTama7thBoxOk: {
		Tama7thMessageDialog dialog(_host, message, _("OK"), Common::U32String());
		dialog.setEscapeResult(GUI::kMessageOK);
		_host->runModalDialog(dialog);

		return kTama7thResultOk;
	}

	case kTama7thBoxYesNoCancel: {
		Common::U32StringArray buttons;
		buttons.push_back(_("No"));
		buttons.push_back(_("Cancel"));

		Tama7thMessageDialog dialog(_host, message, _("Yes"), buttons);
		dialog.setMnemonics('y', 'n');
		dialog.setEscapeResult(GUI::kMessageAlt + 1);

		int result = _host->runModalDialog(dialog);

		if (result == GUI::kMessageOK)
			return kTama7thResultYes;

		if (result == GUI::kMessageAlt + 1)
			return kTama7thResultCancel;

		return kTama7thResultNo;
	}

	case kTama7thBoxYesNo: {
		Tama7thMessageDialog dialog(_host, message, _("Yes"), _("No"));
		dialog.setMnemonics('y', 'n');

		if (_host->runModalDialog(dialog) == GUI::kMessageOK)
			return kTama7thResultYes;

		return kTama7thResultNo;
	}

	case kTama7thBoxRetryCancel: {
		Tama7thMessageDialog dialog(_host, message, _("Retry"), _("Cancel"));
		dialog.setMnemonics('r', 0);
		dialog.setEscapeResult(GUI::kMessageAlt);

		if (_host->runModalDialog(dialog) == GUI::kMessageOK)
			return kTama7thResultRetry;

		return kTama7thResultCancel;
	}

	default:
		warning("Tama7thPlugin::showMessageBox(): the box style 0x%X is not supported", style);
		return 0;
	}
}

int32 Tama7thPlugin::hatchNowOrLaterDialogProc() {
	Common::String title = _resources.loadString(kTama7thStringTitle);
	Common::String question = _resources.loadString(kTama7thStringHatchQuestion);

	char nowMnemonic = 0;
	char laterMnemonic = 0;
	Common::String now = Tama7thMessageDialog::removeMnemonic(_resources.loadString(kTama7thStringHatchNow), nowMnemonic);
	Common::String later = Tama7thMessageDialog::removeMnemonic(_resources.loadString(kTama7thStringHatchLater), laterMnemonic);

	Tama7thMessageDialog dialog(_host, Common::U32String(title + "\n\n" + question, Common::kWindows1252),
			Common::U32String(now, Common::kWindows1252), Common::U32String(later, Common::kWindows1252));
	dialog.setMnemonics(nowMnemonic, laterMnemonic);
	dialog.setEscapeResult(GUI::kMessageAlt);

	if (_host->runModalDialog(dialog) == GUI::kMessageOK)
		return 1;

	return 0;
}

void Tama7thPlugin::setDlgItemTextFromStringTable(Tama7thNicknameDialog &dialog, uint32 item, uint32 stringId) {
	Common::String text = _resources.loadString(stringId);
	if (!text.empty())
		dialog.setItemText(item, text);
}

void Tama7thPlugin::setWindowTextFromStringTable(Tama7thNicknameDialog &dialog, uint32 stringId) {
	Common::String text = _resources.loadString(stringId);
	if (!text.empty())
		dialog.setTitle(text);
}

void Tama7thPlugin::nicknameDialogProc(Tama7thNicknameDialog &dialog, uint32 message, uint32 command) {
	if (message == kTama7thDialogInit) {
		setWindowTextFromStringTable(dialog, kTama7thStringTitle);
		setDlgItemTextFromStringTable(dialog, kTama7thDialogItemNicknamePrompt, kTama7thStringNicknamePrompt);
		setDlgItemTextFromStringTable(dialog, kTama7thDialogItemOwnerPrompt, kTama7thStringOwnerPrompt);
		setDlgItemTextFromStringTable(dialog, kTama7thDialogItemOk, kTama7thStringOk);
		setDlgItemTextFromStringTable(dialog, kTama7thDialogItemExit, kTama7thStringExit);

		if (_context->nameVariable != 0) {
			const char *text = _host->getString(_context->nameVariable);
			if (text)
				dialog.setItemText(kTama7thDialogItemNickname, text);
		}

		if (_context->descriptionVariable != 0) {
			const char *text = _host->getString(_context->descriptionVariable);
			if (text)
				dialog.setItemText(kTama7thDialogItemOwner, text);
		}

		return;
	}

	if (message != kTama7thDialogCommand)
		return;

	if (command == kTama7thDialogItemOk) {
		Common::String name = dialog.getItemText(kTama7thDialogItemNickname, kTama7thEditLimit);

		if (name.empty()) {
			messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringNicknameMissing, 0, kTama7thBoxWarningStyle, false);
			dialog.setItemFocus(kTama7thDialogItemNickname);
			return;
		}

		if (!isRegistryValueNameUsable(name.c_str())) {
			messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringNicknameInvalid, 0, kTama7thBoxWarningStyle, false);
			dialog.setItemFocus(kTama7thDialogItemNickname);
			dialog.selectItemText(kTama7thDialogItemNickname);
			return;
		}

		if (messageBoxRawArg(kTama7thStringTitle, kTama7thStringConfirmNickname, name.c_str(), kTama7thBoxConfirmStyle, true) == kTama7thResultNo) {
			dialog.setItemFocus(kTama7thDialogItemNickname);
			return;
		}

		_host->setString(_context->nameVariable, name.c_str());

		Common::String owner = dialog.getItemText(kTama7thDialogItemOwner, kTama7thEditLimit);
		_host->setString(_context->descriptionVariable, owner.c_str());

		dialog.endDialog(1);
		return;
	}

	if (command == kTama7thDialogItemExit) {
		if (messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringTryAgain, 0, kTama7thBoxTryAgainStyle, false) == kTama7thResultNo)
			dialog.endDialog(0);
		else
			dialog.setItemFocus(kTama7thDialogItemNickname);
	}
}

int32 Tama7thPlugin::dialogPrompt(int32 kind, int32 argument, int32 style) {
	switch (kind) {
	case 0:
		return hatchNowOrLaterDialogProc();
	case 2:
		return messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringHatchLaterHint, argument, style, false);
	case 3:
		return messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringOpenFailed, argument, style, true);
	case 4:
		return messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringCreateFailed, argument, style, true);
	case 6:
		return messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringSendHome, argument, style, false);
	case 7:
		return trimLeadingBlanksRequireNonEmpty(argument, style);
	case 8:
		return messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringRenamed, argument, style, true);
	case 10:
		return messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringNicknameUnchanged, argument, style, false);
	case 11:
		return messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringLeaveCareCenter, argument, style, false);
	case 12:
		return messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringClickOnEgg, argument, style, false);
	default:
		return 0;
	}
}

int32 Tama7thPlugin::trimLeadingBlanksRequireNonEmpty(int32 text, int32 style) {
	const char *string = _host->getString(text);
	if (!string) {
		warning("Tama7thPlugin::trimLeadingBlanksRequireNonEmpty(): the string %d does not exist", text);
		return 0;
	}

	while (*string == ' ')
		string++;

	if (*string) {
		Common::String trimmed(string);
		_host->setString(text, trimmed.c_str());
		return 1;
	}

	messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringNicknameInvalid, 0, style, false);

	return 0;
}

int32 Tama7thPlugin::dialogSetLanguage(int32 language) {
	_context->dialogLanguage = (uint32)language << kTama7thLanguageShift;

	return 1;
}

int32 Tama7thPlugin::dialogSignalAttention() const {
	return 0;
}

int32 Tama7thPlugin::dialogHatchSequence(int32 nameVariable, int32 descriptionVariable, int32 checkCd) {
	if (checkCd != 0 && !findCdRomWithTama7thData())
		return 0;

	if (!showNameDescriptionDialog(nameVariable, descriptionVariable))
		return 0;

	return 1;
}

bool Tama7thPlugin::findCdRomWithTama7thData() {
	while (!Common::File::exists(Common::Path(_fileName))) {
		int32 result = messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringInsertCd, 0, kTama7thBoxInsertCdStyle, false);

		if (result == 0) {
			warning("Tama7thPlugin::findCdRomWithTama7thData(): the file '%s' is missing and cannot be asked for", _fileName.c_str());
			return false;
		}

		if (result == kTama7thResultCancel)
			return false;
	}

	return true;
}

bool Tama7thPlugin::showNameDescriptionDialog(int32 nameVariable, int32 descriptionVariable) {
	_context->nameVariable = nameVariable;
	_context->descriptionVariable = descriptionVariable;

	Tama7thNicknameDialog dialog(this, _host);

	return _host->runModalDialog(dialog) == 1;
}

} // End of namespace Topgun
