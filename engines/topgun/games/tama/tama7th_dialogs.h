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

#ifndef TOPGUN_GAMES_TAMA_TAMA7TH_DIALOGS_H
#define TOPGUN_GAMES_TAMA_TAMA7TH_DIALOGS_H

#include "common/array.h"
#include "common/str.h"
#include "common/ustr.h"
#include "gui/dialog.h"
#include "gui/message.h"
#include "gui/widgets/edittext.h"

namespace GUI {

class ButtonWidget;
class StaticTextWidget;

} // End of namespace GUI

namespace Topgun {

class PluginServices32;
class Tama7thPlugin;

class Tama7thMessageDialog : public GUI::MessageDialog {
public:
	Tama7thMessageDialog(PluginServices32 *host, const Common::U32String &message, const Common::U32String &defaultButton, const Common::U32String &otherButton);
	Tama7thMessageDialog(PluginServices32 *host, const Common::U32String &message, const Common::U32String &defaultButton, const Common::U32StringArray &otherButtons);

	void setMnemonics(char defaultMnemonic, char otherMnemonic);
	void setEscapeResult(int result);

	static Common::String removeMnemonic(const Common::String &label, char &mnemonic);

protected:
	void handleTickle() override;
	void handleKeyDown(Common::KeyState state) override;

private:
	void endDialog(int result);

	PluginServices32 *_host;
	char _defaultMnemonic = 0;
	char _otherMnemonic = 0;
	int _escapeResult = -1;
};

class Tama7thEditWidget : public GUI::EditTextWidget {
public:
	Tama7thEditWidget(GUI::GuiObject *boss);

	void selectAll();
	void handleOtherEvent(const Common::Event &event) override;

protected:
	bool isCharAllowed(Common::u32char_type_t character) const override;
};

class Tama7thNicknameDialog : public GUI::Dialog {
public:
	Tama7thNicknameDialog(Tama7thPlugin *plugin, PluginServices32 *host);

	void setTitle(const Common::String &text);
	void setItemText(uint32 item, const Common::String &text);
	Common::String getItemText(uint32 item, uint32 size) const;
	void setItemFocus(uint32 item);
	void selectItemText(uint32 item);
	void endDialog(int result);

	void open() override;
	void reflowLayout() override;

protected:
	void handleTickle() override;
	void handleKeyDown(Common::KeyState state) override;
	void handleCommand(GUI::CommandSender *sender, uint32 command, uint32 data) override;

private:
	Tama7thEditWidget *getEditItem(uint32 item) const;
	int layoutLines(Common::Array<GUI::StaticTextWidget *> &widgets, const Common::U32String &text, int top, int width);

	Tama7thPlugin *_plugin;
	PluginServices32 *_host;

	Common::U32String _title;
	Common::U32String _nicknamePrompt;
	Common::U32String _ownerPrompt;
	char _okMnemonic = 0;
	char _exitMnemonic = 0;

	Common::Array<GUI::StaticTextWidget *> _titleLines;
	Common::Array<GUI::StaticTextWidget *> _nicknamePromptLines;
	Common::Array<GUI::StaticTextWidget *> _ownerPromptLines;
	Tama7thEditWidget *_nickname;
	Tama7thEditWidget *_owner;
	GUI::ButtonWidget *_okButton;
	GUI::ButtonWidget *_exitButton;
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_TAMA_TAMA7TH_DIALOGS_H
