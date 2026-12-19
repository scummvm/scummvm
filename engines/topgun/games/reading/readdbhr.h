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

#ifndef TOPGUN_GAMES_READING_READDBHR_H
#define TOPGUN_GAMES_READING_READDBHR_H

#include "topgun/games/reading/readdatabase.h"
#include "topgun/games/scrolltext.h"

namespace Topgun {

enum {
	kReadDbHrFontCount = 4,
	kReadDbHrMask = 0x00,
	kReadDbHrQuestionCount = 0x01,
	kReadDbHrSentenceCount = 0x02,
	kReadDbHrTitle = 0x04,
	kReadDbHrDataSize = 0x08,
	kReadDbHrParagraphWave = 0x0C,
	kReadDbHrSentences = 0x0E,
	kReadDbHrMaxSentences = 30,
	kReadDbHrQuestions = 0x86,
	kReadDbHrQuestionSize = 0x14,
	kReadDbHrMaxQuestions = 15,
	kReadDbHrQuestionCode = 0x00,
	kReadDbHrQuestionText = 0x02,
	kReadDbHrQuestionAnswers = 0x06,
	kReadDbHrQuestionAnswerCount = 3,
	kReadDbHrQuestionWave = 0x12,
	kReadDbHrHighlightMarker = 5,
	kReadDbHrFontMarkerLimit = 6,
	kReadDbHrClearSteps = 8,
	kReadDbHrClearRedStep = 12,
	kReadDbHrClearGreenStep = 13,
	kReadDbHrClearBlueStep = 11
};

enum ReadDbHrDisplayMode {
	kReadDbHrDisplayWord = 0,
	kReadDbHrDisplaySentence = 1,
	kReadDbHrDisplayAll = 2
};

class ReadDbHrPlugin : public ReadDatabasePlugin, public ScrollTextWindow {
public:
	ReadDbHrPlugin(PluginHost *host, const Common::String &fileName);
	~ReadDbHrPlugin() override;

	bool init() override;
	int findFunction(const Common::String &name) const override;
	uint16 callFunction(int function, const uint16 *arguments, uint16 count) override;

protected:
	void freeCurrentState() override;
	uint16 databaseInit() override;
	uint16 databaseTerm() override;
	uint16 unloadDatabase() override;
	bool matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const override;
	void formatText(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits) override;
	void fillColorTable(byte *table) const override;

private:
	uint16 _currentList = 0;
	uint16 _currentIndex = 0;
	uint16 _shown = 0;
	uint16 _word = 0;
	byte _baseRed = 0;
	byte _baseGreen = 0;
	byte _baseBlue = 0;
	byte _highlightRed = 0;
	byte _highlightGreen = 0;
	byte _highlightBlue = 0;
	Common::Array<byte> _paragraph;

	uint16 getListTitle(uint16 list, uint16 mode, uint16 index, uint16 stringId);
	uint16 getNumSentences(uint16 list, uint16 index) const;
	uint16 getNumQuestions(uint16 list, uint16 index) const;
	uint16 getListSentence(uint16 list, uint16 index, uint16 sentence, uint16 stringId);
	uint16 getListQuestions(const uint16 *arguments);
	uint16 getParaWave(uint16 list, uint16 index) const;
	uint16 getQuesWave(uint16 list, uint16 index, uint16 question) const;
	uint16 readParagraph(uint16 list, uint16 index);
	uint16 getNumLines() const;
	uint16 getDisplayLines() const;
	uint16 displayNext(uint16 mode);
	uint16 clear();
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_READING_READDBHR_H
