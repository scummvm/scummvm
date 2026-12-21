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


#include "common/ustr.h"
#include "common/str-enc.h"

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/fpu.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/finaldialog.h"
#include "ngi/adv/anigames/ui/fundsdialog.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/report.h"
#include "ngi/adv/anigames/ui/ui.h"
#include "ngi/adv/anigames/ui/userform.h"

namespace NGI {

namespace AniGames {

namespace {

// the tags of the fields of the form, in the order of the form
const char *const kPlayerTags[UserFormData::kFields] = {
	"NAME1", "NAME2", "NAME3", "SEX", "BIRTHYEAR", "COUNTRY", "ZIP_CODE", "REGION", "CITY", "ADDRESS", "PHONE", "EMAIL"
};

// the tags of the numbers of a year, in the order of YearData::Record
const char *const kYearTags[12] = {
	"LEO", "MUSK", "ROE", "DEER", "COM", "POA", "EDU", "EVI", "FIR", "FOD", "MEM", "CRP"
};

MapContext &map() {
	return *ui()->map();
}

void line(Common::String &text, const char *tag, const Common::String &value) {
	text += Common::String::format("<%s>%s</%s>\r\n", tag, value.c_str(), tag);
}

// the text of the player: the first & is a blank, Windows 1251 becomes UTF-8
Common::String utf8(const Common::String &value) {
	Common::String text = value;
	const char *amp = strchr(text.c_str(), '&');

	if (amp)
		text.setChar(' ', amp - text.c_str());

	const Common::String result = Common::U32String(text, Common::kWindows1251).encode(Common::kUtf8);

	// WideCharToMultiByte has a buffer of 256 bytes and writes nothing when the text is longer
	return result.size() > 256 ? Common::String() : result;
}

}

// Report_write (44DED0)
void Report::build(Common::Array<byte> &data) {
	const MapContext &m = map();
	const UserFormData &form = UserFormData::instance();
	Common::String text = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n<DATA>\r\n<PLAYERINFO>\r\n";

	for (int i = 0; i < UserFormData::kFields; i++) {
		const char *key = UserFormData::key(i);

		if (form.has(key)) {
			text += Common::String::format("<%s>", kPlayerTags[i]);
			text += utf8(form.get(key));
			text += Common::String::format("</%s>\r\n", kPlayerTags[i]);
		}
	}

	text += "</PLAYERINFO>\r\n<GAMEINFO>\r\n";
	line(text, "LEVEL", Common::String::format("%d", m._game->mode() + 1));
	line(text, "RATE", Common::String::format("%d", currentScore()));
	text += "<YEAR_HISTORY>\r\n";

	for (int year = 0; year < YearData::kYears && m._year->yearStart(year) != -1; year++) {
		const YearData::Record &record = m._year->getRecord(m._year->yearStart(year));

		text += Common::String::format("<ROW YEAR=\"%d\">\r\n", year + 1);

		for (int i = 0; i < 12; i++)
			line(text, kYearTags[i], Common::String::format("%d", roundToInt(record.field(i))));

		text += "</ROW>\r\n";
	}

	text += "</YEAR_HISTORY>\r\n<DEAL_HISTORY>\r\n";

	const Common::Array<YearData::LogEntry> &log = m._year->log();

	for (uint i = 0; i < log.size(); i++) {
		const YearData::LogEntry &entry = log[i];
		const DealInfo *deal = m._table->find(entry._scenario);
		Common::String title;

		// auto-accepted: crash guard, the original reads the deal without a test
		if (deal)
			title = ui()->resources().getText(Common::String("desc_") + deal->_name);

		if (entry._scenario == 34) {
			Common::String name, header, description;

			fundTexts(entry._answer28, name, header, description);
			title += ": " + name;
		}

		text += Common::String::format("<ROW DATE=\"%02d.%02d.%02d\">\r\n", entry._day, entry._month, entry._year);
		text += "<TITLE>" + utf8(title) + "</TITLE>\r\n";
		line(text, "ONCE_COST", Common::String::format("%d", entry._once));
		line(text, "YEAR_COST", Common::String::format("%d", entry._unit));
		text += "</ROW>\r\n";
	}

	text += "</DEAL_HISTORY>\r\n</GAMEINFO>\r\n</DATA>\r\n";
	data = Common::Array<byte>((const byte *)text.c_str(), text.size());
}

// ReportFile_writeString (4513A0), ReportFile_writeBuffer (451420)
void Report::mask(Common::Array<byte> &data) {
	for (uint i = 0; i < data.size(); i++)
		data[i] ^= (byte)((i & 255) ^ 0xAA);
}

// Report_write (44DED0)
bool Report::write() {
	Common::Array<byte> data;

	build(data);
	mask(data);

	return map()._host->writeFile(map()._ini->getString("urls", "dat_file"), data);
}

// Report_send (454070), the mail link is not opened
void Report::send() {
	CursorStack &cursors = ui()->app().cursors();

	cursors.push(CursorStack::kWait, true);
	write();
	cursors.pop();
}

} // End of namespace AniGames

} // End of namespace NGI
