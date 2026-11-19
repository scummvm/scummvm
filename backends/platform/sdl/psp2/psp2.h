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

#ifndef PLATFORM_SDL_PSP2_H
#define PLATFORM_SDL_PSP2_H

#include "backends/platform/sdl/sdl.h"

class OSystem_PSP2 : public OSystem_SDL {
public:
	void init() override;
	void initBackend() override;
	bool hasFeature(Feature f) override;
	void logMessage(LogMessageType::Type type, const char *message) override;
	Common::HardwareInputSet *getHardwareInputSet() override;
	void addSysArchivesToSearchSet(Common::SearchSet &s, int priority) override;
#if defined(USE_MULTIPLE_RENDERERS) && defined(USE_OPENGL)
	bool setGraphicsMode(int mode, uint flags) override;
	const GraphicsMode *getSupportedGraphicsModes() const override;
#endif

protected:
	Common::Path getDefaultConfigFileName() override;
	Common::Path getDefaultLogFileName() override;

private:
	// OpenGL needs Sony's runtime shader compiler (libshacccg.suprx), which
	// users have to extract themselves. Without it, only SurfaceSDL is offered.
	bool _glAvailable = false;
#if defined(USE_MULTIPLE_RENDERERS) && defined(USE_OPENGL)
	mutable Common::Array<GraphicsMode> _surfaceModes;
#endif
};

#endif
