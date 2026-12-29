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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_CUTSCENE_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_CUTSCENE_H

#include "hollywood/runaway/runaway2/engine.h"
#include "video/bink_decoder.h"

#ifdef USE_BINK

namespace Hollywood {
namespace Runaway2 {

class RunawayEngine::Cutscene {
public:
	explicit Cutscene(RunawayEngine &vm);
	~Cutscene();

	bool skipped() const { return _skipped; }
	bool playMovie(const char *clip);
	bool logos();
	bool intro(uint entry);
	bool chat(uint scene);
	bool colonelReply(uint line);
	bool bridgeSign();
	bool chapterTwoMovie(uint number);
	bool chapterThreeMovie(uint number);
	bool chapterFourMovie(uint number);
	bool yachtMovie(uint number);
	bool pirateMovie(uint number);
	bool pirateFinale(uint entry);
	bool ending();
	bool epilogue(uint entry);

private:
	// Movie frames are one-based. Dialogue numbers are relative to the scene.
	struct Cue {
		uint16 frame, line;
		byte color;
	};
	struct Transition {
		uint16 fadeInFrames, fadeOutFrame, earliestCut;
	};
	struct Face {
		Common::Rect mouth, eyes;
		byte color;
	};

	class Chat {
	public:
		enum View { kHands = 1, kSide = 4, kFront = 7 };

		explicit Chat(Cutscene &scene) : _scene(scene) {}
		bool open();
		bool view(View view, uint frame = 0);
		void draw(uint frame);
		void type(uint fragmentsLeft = 0, uint limit = 0);
		void read(uint fragmentsLeft = 0);
		void reply(uint line, uint fragmentsLeft = 0);
		void send();
		void pressEnter();
		void leanBack(bool hold = true);
		void leanForward();
		void fadeIn();
		bool finish(uint duration);
		bool firstMessage(uint line);

	private:
		void loop(uint first, uint last, uint fragmentsLeft, uint limit, bool typing);
		void render(uint frame);
		void fadeHands(uint duration, bool fadeIn);
		void sound(uint sample, byte volume = 153);

		Cutscene &_scene;
		View _view = kHands;
		uint _frame = 0;
		uint _key = 133;
		uint32 _nextFrame = 0;
	};

	bool playing();
	void show();
	void showFrame(uint32 &nextFrame, uint interval);
	void black();
	void fade(uint duration, bool fadeIn);
	void wait(uint ms);
	void startLine(uint line, byte color = 12);
	void waitLine();
	void say(uint line, byte color = 12);
	void stopSpeech();
	void music(uint track, byte volume);
	void ambient(uint track, byte volume, bool loop = true);
	void effect(uint sample, byte volume = 128, bool loop = false);

	bool openMovie(const char *clip);
	bool openColonelMovie();
	bool openFaces(const char *clip, uint stride = 66);
	bool play(uint first, uint last, const Cue *cues = nullptr, uint count = 0, Transition transition = {0, 0, 0});
	bool closeUp(uint frame, uint line, uint pose);
	bool drawFace(uint pose, uint base, bool eyes, byte expression);
	void movieSound(uint frame);
	void interviewDialogue(uint line);
	void diveDialogue(uint line);

	bool openScene(const char *name, uint chunks);
	bool loadBackground(uint chunk, uint width = kRunawayScreenWidth);
	bool loadLayer(uint chunk, RoomGraphic::Format format = RoomGraphic::kAnimation);
	void background(int camera = 0);
	void layer(uint chunk, uint frame = 0, int x = 0);

	bool professorSimon();
	bool attack();
	bool dream();
	bool laboratory();
	bool airport();
	bool flight();
	bool finale();
	bool village();
	bool beach(bool second);
	bool cliff();

	RunawayEngine &_vm;
	Graphics::ManagedSurface &_screen;
	RunawayAudio &_audio;
	OSystem *_system;
	bool _skipped = false;
	uint _scene = 0;
	byte _color = 0;
	const char *_musicBank = "RESOURCE.M01";
	const char *_effectsBank = "RESOURCE.S01";
	SoundChannel _music, _ambient, _effect, _loop, _surf;
	Video::BinkDecoder _movie, _faces;
	Common::String _clip;
	const Face *_poses = nullptr;
	uint _faceStride = 0;
	ChunkArchive _archive;
	Graphics::ManagedSurface _background;
	Common::Array<RoomGraphic> _layers;
};

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif // USE_BINK
#endif
