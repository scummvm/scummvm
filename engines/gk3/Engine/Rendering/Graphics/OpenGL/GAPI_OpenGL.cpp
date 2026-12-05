/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/Engine/Rendering/Graphics/OpenGL/GAPI_OpenGL.h"

#include "common/debug.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/opengl/context.h"
#include "graphics/opengl/shader.h"
#include "graphics/opengl/system_headers.h"

// This backend runs on whatever context ScummVM's initGraphics3d() provides:
// desktop OpenGL 2.1+ (compatibility profile) or OpenGL ES 2.0+. It only uses the subset of OpenGL shared by both, as follows:
//  - Shaders are GLSL 1.20 / GLSL ES 1.00, loaded through ScummVM's OpenGL::Shader (which adds the right "#version" and compatibility macros).
//  - Vertex attributes are bound for each draw call. Vertex array objects aren't used (they're not part of GL 2.1/ES 2.0).
//  - BGR(A) pixel data is uploaded as is only if the context can handle it (desktop GL); otherwise it is swizzled to RGB(A) first.
//  - Mipmaps are generated with glGenerateMipmap (or its EXT version, or GL_GENERATE_MIPMAP if neither exists).
//  - Wireframe rendering is desktop-only.
//
// Desktop-only OpenGL entry points (and enums) don't exist when building against plain OpenGL ES 2 headers, so code using them is compiled out there.
// This follows the conditions ScummVM uses in graphics/opengl/system_headers.h: glad declares everything, and the context type is checked at runtime.
#if !USE_FORCED_GLES2 || defined(USE_GLAD)
#define GK3_DESKTOP_GL 1
#else
#define GK3_DESKTOP_GL 0
#endif

namespace GK3 {

namespace {

namespace GLState {
// The front face winding order, so it can be re-applied after ScummVM draws (it doesn't save/restore this state).
GLenum frontFace = GL_CCW;

// Value that never matches a real GL object name; used to mark cached bindings as unknown.
const GLuint kUnknown = 0xFFFFFFFFu;

// The number of vertex attributes our vertex data can provide (see VertexAttribute::Semantic).
const int kAttributeCount = static_cast<int>(VertexAttribute::Semantic::SemanticCount);

// The shader program that was last used. ScummVM's shader class caches the active program,
// so when ScummVM changes the program behind our back, we need to tell that class to forget it.
OpenGL::Shader *activeShader = nullptr;

// How mipmaps are generated, which depends on what the context offers.
enum class MipmapMode {
	Native,    // glGenerateMipmap (GL 3.0, ARB_framebuffer_object, or GLES2)
	Extension, // glGenerateMipmapEXT (EXT_framebuffer_object, e.g. macOS GL 2.1)
#if GK3_DESKTOP_GL
	TexParameter // GL_GENERATE_MIPMAP, which regenerates the mipmaps on every pixel upload (GL 1.4 - 2.1)
#endif
};
MipmapMode mipmapMode = MipmapMode::Native;

// True if NPOT textures can be used without restrictions (any wrap mode, mipmaps).
// In OpenGL ES 2.0 (without OES_texture_npot), NPOT textures must clamp to edge and can't have mipmaps.
bool fullNpotSupported = true;

// The texture unit that is currently active.
uint8_t activeTextureUnit = 0;
void SetTextureUnit(uint8_t textureUnit) {
	if (activeTextureUnit != textureUnit) {
		glActiveTexture(GL_TEXTURE0 + textureUnit);
		activeTextureUnit = textureUnit;
	}
}

// The active texture on each texture unit.
const int kMaxTextureUnits = 8;
GLuint activeTextureId[kMaxTextureUnits] = {GL_NONE};
void BindTexture(GLuint textureId, bool force = false) {
	// As an optimization, we can try to avoid calling to OpenGL if this textureId is already bound.
	if (force || activeTextureId[activeTextureUnit] != textureId) {
		glBindTexture(GL_TEXTURE_2D, textureId);
		activeTextureId[activeTextureUnit] = textureId;
	}
}

// Deleting a texture unbinds it, so the cache must forget it (the id can be reused by the next texture).
void ForgetTexture(GLuint textureId) {
	for (int i = 0; i < kMaxTextureUnits; ++i) {
		if (activeTextureId[i] == textureId) {
			activeTextureId[i] = GL_NONE;
		}
	}
}

GLuint activeIndexBufferId = GL_NONE;
void BindIndexBuffer(GLuint indexBufferId) {
	if (activeIndexBufferId != indexBufferId) {
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferId);
		activeIndexBufferId = indexBufferId;
	}
}

// ScummVM shares our GL context and changes bindings behind our back (e.g. while drawing the cursor).
// It also expects no vertex arrays or buffers to be left enabled/bound by whoever drew before it.
// Whenever that may have happened, re-sync GL to a known state and forget what we thought was bound.
void ResetCache() {
	if (activeShader != nullptr) {
		// Unbinds the program and disables the attribute arrays that shader used.
		activeShader->unbind();
		activeShader = nullptr;
	} else {
		glUseProgram(GL_NONE);
	}

	for (int i = 0; i < kAttributeCount; ++i) {
		glDisableVertexAttribArray(i);
	}
	glBindBuffer(GL_ARRAY_BUFFER, GL_NONE);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, GL_NONE);
	activeIndexBufferId = GL_NONE;

	glActiveTexture(GL_TEXTURE0);
	activeTextureUnit = 0;
	for (int i = 0; i < kMaxTextureUnits; ++i) {
		activeTextureId[i] = kUnknown;
	}
}

// Applies state that ScummVM doesn't save/restore around its own drawing.
void ApplyGlobalState() {
	// The front face winding order.
	glFrontFace(frontFace);

	// Set a constant line width.
	// TODO: there's no way to control this in a vertex shader, but we might want to specify the line width in the VertexArray object?
	glLineWidth(2.0f);

	// Globally, our pixel data is tightly packed and may be either RGBA/BGRA or RGB/BGR data.
	// Because we have tightly packed RGB/BGR data, the default unpack alignment (4) won't work in certain cases. We need to use 1 instead.
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	// Enable the "gl_PointSize" parameter in vertex shaders, and "gl_PointCoord" in fragment shaders.
	// This allows us to specify on a per-object basis the size of point primitives.
	// We can also dynamically scale point size based on UI scaling.
	// OpenGL ES always works this way, but desktop OpenGL needs these to be switched on.
#if GK3_DESKTOP_GL
	if (OpenGLContext.type == OpenGL::kContextGL) {
		glEnable(GL_PROGRAM_POINT_SIZE);
		glEnable(GL_POINT_SPRITE);

		// Core profiles don't have GL_POINT_SPRITE (point sprites are always on there), and complain about it.
		glGetError();
	}
#endif
}
} // namespace GLState

// Uniforms can only be set on the active program.
// This activates the shader. Setting a uniform the shader doesn't have is not an error (the Uber shader compiles unused uniforms out).
OpenGL::Shader *UseShader(ShaderHandle handle) {
	if (handle == nullptr) {
		return nullptr;
	}

	OpenGL::Shader *shader = static_cast<OpenGL::Shader *>(handle);
	shader->use();
	GLState::activeShader = shader;
	return shader;
}

// Some OpenGL calls take in array indexes/offsets as pointers.
// This function just makes the syntax clearer for the reader.
const void *BufferOffset(uintptr offset) {
	return reinterpret_cast<const void *>(offset);
}

struct VertexBuffer {
	// The VBO (vertex buffer object) holds all mesh vertex data (position, color, normals, etc).
	GLuint vbo = GL_NONE;

	// Number of vertices in the buffer.
	uint32_t count = 0;

	// The distance between the same attribute in two consecutive vertices. Zero for tightly packed data.
	GLsizei stride = 0;

	// How the VBO's memory must be interpreted to read each vertex attribute, indexed by semantic.
	// (It's the job of what used to be the VAO: the VBO is just a big chunk of memory.)
	struct Attribute {
		bool present = false;
		GLint count = 0;
		bool normalize = false;
		uintptr offset = 0;
	};
	Attribute attributes[GLState::kAttributeCount];
};

struct IndexBuffer {
	// The IBO (index buffer object) holds index values for indexed geometry.
	GLuint ibo = GL_NONE;

	// Number of indexes in the buffer.
	uint32_t count = 0;
};

// A 2D texture or cubemap.
struct TextureObject {
	GLuint id = GL_NONE;

	// Whether the texture can have mipmaps and use the "repeat" wrap mode.
	// That's true unless it's a non-power-of-two texture on a context with limited NPOT support.
	bool mipmapsAndRepeatAllowed = true;
};

bool IsPowerOfTwo(uint32_t value) {
	return value != 0 && (value & (value - 1)) == 0;
}

GLuint TextureId(TextureHandle handle) {
	return handle != nullptr ? static_cast<TextureObject *>(handle)->id : GL_NONE;
}

// Pixel data in a format that can be handed to glTexImage2D/glTexSubImage2D on the current context.
class PixelUpload {
public:
	PixelUpload(Texture::Format textureFormat, uint32_t width, uint32_t height, const uint8_t *pixels) {
		bool bgr = (textureFormat == Texture::Format::BGR || textureFormat == Texture::Format::BGRA);
		bool alpha = (textureFormat == Texture::Format::BGRA || textureFormat == Texture::Format::RGBA);

		// Even if pixel data is provided in BGR(A) order, the internal format must be RGB order.
		// Why? Simply because OpenGL only supports RGB order for the interal format (see glTexImage2D tables 1 & 2).
		internalFormat = alpha ? GL_RGBA : GL_RGB;
		mPixels = pixels;

		if (!bgr) {
			format = internalFormat;
		}
#if GK3_DESKTOP_GL
		else if (OpenGLContext.type == OpenGL::kContextGL && OpenGLContext.bgraSupported) {
			// Desktop OpenGL can read BGR(A) pixel data directly.
			format = alpha ? GL_BGRA : GL_BGR;
		}
#endif
		else {
			// OpenGL ES has no BGR (and BGRA is only an extension, which also requires BGRA as the internal format).
			// The only portable option is to convert the pixels to RGB(A) order.
			format = internalFormat;
			if (pixels != nullptr) {
				size_t bytesPerPixel = alpha ? 4 : 3;
				size_t size = static_cast<size_t>(width) * height * bytesPerPixel;
				mConverted.resize(size);
				for (size_t i = 0; i + bytesPerPixel <= size; i += bytesPerPixel) {
					mConverted[i] = pixels[i + 2];
					mConverted[i + 1] = pixels[i + 1];
					mConverted[i + 2] = pixels[i];
					if (alpha) {
						mConverted[i + 3] = pixels[i + 3];
					}
				}
				mPixels = mConverted.data();
			}
		}
	}

	// The format of the pixels. Can be BGR(A) on desktop OpenGL.
	GLenum format = GL_RGBA;

	// The format of the texture on the GPU. Always RGB or RGBA.
	GLenum internalFormat = GL_RGBA;

	const void *GetPixels() const { return mPixels; }

private:
	const uint8_t *mPixels = nullptr;
	Common::Array<uint8_t> mConverted;
};

GLenum PrimitiveToDrawMode(GAPI::Primitive primitive) {
	switch (primitive) {
	case GAPI::Primitive::Points:
		return GL_POINTS;
	case GAPI::Primitive::Lines:
		return GL_LINES;
	case GAPI::Primitive::LineLoop:
		return GL_LINE_LOOP;
	default:
	case GAPI::Primitive::Triangles:
		return GL_TRIANGLES;
	case GAPI::Primitive::TriangleStrip:
		return GL_TRIANGLE_STRIP;
	case GAPI::Primitive::TriangleFan:
		return GL_TRIANGLE_FAN;
	}
}

// Points the vertex attributes at the vertex buffer's data.
// Vertex attributes have no per-mesh state in GL 2.1/ES 2.0, so this must happen for every draw call.
void BindVertexBuffer(const VertexBuffer *vertexBuffer) {
	glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer->vbo);
	for (int i = 0; i < GLState::kAttributeCount; ++i) {
		const VertexBuffer::Attribute &attribute = vertexBuffer->attributes[i];
		if (attribute.present) {
			// Must enable the attribute to use it in shader code.
			glEnableVertexAttribArray(i);

			// Note that this links the attribute to the bound VBO.
			// TODO: We can assume float for now...but when supporting other attribute types, we'll need some conversion logic.
			glVertexAttribPointer(i, attribute.count, GL_FLOAT, attribute.normalize ? GL_TRUE : GL_FALSE, vertexBuffer->stride, BufferOffset(attribute.offset));
		} else {
			// If a mesh doesn't include certain vertex data, the shader sees a constant default value instead (see the top of Uber.glsl).
			glDisableVertexAttribArray(i);
			switch (static_cast<VertexAttribute::Semantic>(i)) {
			case VertexAttribute::Semantic::Normal:
				glVertexAttrib4f(i, 0.0f, 0.0f, 1.0f, 1.0f);
				break;
			case VertexAttribute::Semantic::UV1:
				glVertexAttrib4f(i, 0.0f, 1.0f, 0.0f, 1.0f);
				break;
			default:
				glVertexAttrib4f(i, 0.0f, 0.0f, 0.0f, 1.0f);
				break;
			}
		}
	}
}

void SetClearDepth(float depth) {
	// Desktop GL has glClearDepth (double); OpenGL ES has glClearDepthf (float).
#ifdef USE_GLAD
	if (OpenGLContext.type == OpenGL::kContextGL) {
		glClearDepth(depth);
	} else {
		glClearDepthf(depth);
	}
#elif USE_FORCED_GLES2
	glClearDepthf(depth);
#else
	glClearDepth(depth);
#endif
}

} // namespace

bool GAPI_OpenGL::Init() {
	// The OpenGL context is created by ScummVM (see Window::Create), and GL functions are loaded by ScummVM's glad.
	// We can use any context that supports shaders: desktop GL 2.1 or newer (ScummVM creates a compatibility context)
	// or OpenGL ES 2.0 or newer. enginesShadersSupported is what ScummVM's own shader loader needs: GLSL 1.20 or GLSL ES 1.00.
	if (!OpenGLContext.enginesShadersSupported) {
		warning("OpenGL context is not suitable: shaders are not supported (context type %d, GLSL %d)", static_cast<int>(OpenGLContext.type), OpenGLContext.glslVersion);
		return false;
	}

	// Figure out how to generate mipmaps on this context.
	// glad leaves functions that the context doesn't provide as null pointers.
	GLState::mipmapMode = GLState::MipmapMode::Native;
#ifdef USE_GLAD
	if (glGenerateMipmap == nullptr) {
		GLState::mipmapMode = (glGenerateMipmapEXT != nullptr) ? GLState::MipmapMode::Extension : GLState::MipmapMode::TexParameter;
	}
#endif

	// Desktop GL always supports NPOT textures from 2.0 on. OpenGL ES 2.0 does not, unless it has an extension or is really ES 3.0+.
	GLState::fullNpotSupported = true;
#ifdef USE_GLAD
	if (OpenGLContext.type != OpenGL::kContextGL) {
		GLState::fullNpotSupported = GLAD_GL_OES_texture_npot || OpenGLContext.isGLVersionOrHigher(3, 0);
	}
#endif

	// Start from a known state.
	GLState::frontFace = GL_CCW;
	GLState::activeShader = nullptr;
	GLState::ResetCache();
	GLState::ApplyGlobalState();
	return true;
}

void GAPI_OpenGL::Shutdown() {
	// The GL context belongs to ScummVM, so there's nothing for us to delete here.
	// Leave things the way ScummVM expects them to be.
	GLState::ResetCache();
}

void GAPI_OpenGL::ResetStateCache() {
	GLState::ResetCache();
}

void GAPI_OpenGL::Clear(Color32 clearColor) {
	glClearColor(clearColor.r / 255.0f,
				 clearColor.g / 255.0f,
				 clearColor.b / 255.0f,
				 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void GAPI_OpenGL::Present() {
	// ScummVM draws its own stuff (cursor, overlays, OSD) using the same context.
	// Make sure none of our objects are bound or enabled while it does.
	GLState::ResetCache();

	// Hand the frame to ScummVM, which draws the mouse cursor on top of it and swaps buffers.
	g_system->updateScreen();

	// ScummVM saves/restores most of the GL state around its drawing, but not everything.
	// Re-apply what it doesn't cover.
	GLState::ResetCache();
	GLState::ApplyGlobalState();
}

void GAPI_OpenGL::SetPolygonCullMode(CullMode cullMode) {
	switch (cullMode) {
	case CullMode::None:
		glDisable(GL_CULL_FACE);
		break;
	case CullMode::Back:
		glEnable(GL_CULL_FACE);
		glCullFace(GL_BACK);
		break;
	case CullMode::Front:
		glEnable(GL_CULL_FACE);
		glCullFace(GL_FRONT);
		break;
	case CullMode::All:
		glEnable(GL_CULL_FACE);
		glCullFace(GL_FRONT_AND_BACK);
		break;
	}
}

void GAPI_OpenGL::SetPolygonWindingOrder(WindingOrder windingOrder) {
	GLState::frontFace = (windingOrder == WindingOrder::CounterClockwise) ? GL_CCW : GL_CW;
	glFrontFace(GLState::frontFace);
}

void GAPI_OpenGL::SetPolygonFillMode(FillMode fillMode) {
	// OpenGL ES has no polygon modes.
#if GK3_DESKTOP_GL
	if (OpenGLContext.type == OpenGL::kContextGL) {
		switch (fillMode) {
		case FillMode::Wireframe:
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			break;
		case FillMode::Filled:
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
			break;
		}
		return;
	}
#endif
	if (fillMode == FillMode::Wireframe) {
		warning("Wireframe polygon fill mode is not supported with OpenGL ES");
	}
}

void GAPI_OpenGL::SetViewSpaceHandedness(Handedness handedness) {
	// OpenGL's depth buffer defaults assume a right-handed view space.
	if (handedness == Handedness::RightHand) {
		// The default behavior.
		SetClearDepth(1.0f);
		glDepthFunc(GL_LESS);
	} else {
		// If using left-hand, we essentially "flip" the depth buffer.
		// Clear to 0 (instead of 1) and use GL_GREATER for depth tests (rather than GL_LESS).
		SetClearDepth(0.0f);
		glDepthFunc(GL_GREATER);
	}
}

void GAPI_OpenGL::SetViewport(int32_t x, int32_t y, uint32_t width, uint32_t height) {
	glViewport(static_cast<GLint>(x), static_cast<GLint>(y),
			   static_cast<GLsizei>(width), static_cast<GLsizei>(height));
}

void GAPI_OpenGL::SetScissorRect(bool enabled, const Rect &rect) {
	if (enabled) {
		glEnable(GL_SCISSOR_TEST);
		glScissor(static_cast<GLint>(rect.x), static_cast<GLint>(rect.y),
				  static_cast<GLint>(rect.width), static_cast<GLint>(rect.height));
	} else {
		glDisable(GL_SCISSOR_TEST);
	}
}

void GAPI_OpenGL::GetScreenPixels(uint32_t width, uint32_t height, uint8_t *pixels) {
	// This reads the framebuffer that is currently being drawn to: ScummVM's framebuffer object, or the back buffer of the window.
	// Pixels are from bottom left corner (0, 0), and width/height must match the screen size.
	GLint prevAlignment = 4;
	glGetIntegerv(GL_PACK_ALIGNMENT, &prevAlignment);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height), GL_RGBA, GL_UNSIGNED_BYTE, pixels);
	glPixelStorei(GL_PACK_ALIGNMENT, prevAlignment);
}

void GAPI_OpenGL::SetDepthWriteEnabled(bool enabled) {
	glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}

void GAPI_OpenGL::SetDepthTestEnabled(bool enabled) {
	if (enabled) {
		glEnable(GL_DEPTH_TEST);
	} else {
		glDisable(GL_DEPTH_TEST);
	}
}

void GAPI_OpenGL::SetBlendEnabled(bool enabled) {
	if (enabled) {
		glEnable(GL_BLEND);
	} else {
		glDisable(GL_BLEND);
	}
}

void GAPI_OpenGL::SetBlendMode(BlendMode blendMode) {
	switch (blendMode) {
	case BlendMode::AlphaBlend:
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		break;
	case BlendMode::Multiply:
		glBlendFunc(GL_DST_COLOR, GL_ZERO);
		break;
	}
}

TextureHandle GAPI_OpenGL::CreateTexture(uint32_t width, uint32_t height, Texture::Format format, uint8_t *pixels) {
	// Generate a texture ID.
	// Note that the texture ID is not guaranteed to be unique within the current run of the program!
	// OpenGL can reuse texture IDs: "Texture names returned by a call to glGenTextures are not returned by subsequent calls, unless they are first deleted with glDeleteTextures."
	TextureObject *texture = new TextureObject();
	glGenTextures(1, &texture->id);
	texture->mipmapsAndRepeatAllowed = GLState::fullNpotSupported || (IsPowerOfTwo(width) && IsPowerOfTwo(height));

	// Bind the texture ID.
	// We do a "force bind" here because we know this texture was just created - no way it was bound previously, so skip that optimization check!
	// Not forcing can lead to errors if the generated texture ID is reused, and just happened to be bound previously.
	GLState::BindTexture(texture->id, true);

	// Without glGenerateMipmap, mipmaps can be generated automatically by GL every time the texture's pixels are uploaded.
	// That must be enabled before uploading pixels.
#if GK3_DESKTOP_GL
	if (GLState::mipmapMode == GLState::MipmapMode::TexParameter && texture->mipmapsAndRepeatAllowed) {
		glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
	}
#endif

	// Create the texture, optionally loading pixel data at the same time.
	//      OpenGL assumes the pixel data is from bottom-left, but GK3 pixel arrays are from top left!
	//      You'd think this would be a problem, but GK3 also uses DX style UVs (top-left).
	//      So...having both the texture and UVs upside down, two wrongs make a right!
	PixelUpload upload(format, width, height, pixels);
	glTexImage2D(GL_TEXTURE_2D, 0, upload.internalFormat, width, height, 0, upload.format, GL_UNSIGNED_BYTE, upload.GetPixels());
	return texture;
}

void GAPI_OpenGL::DestroyTexture(TextureHandle handle) {
	// It's valid to destroy a null handle.
	if (handle != nullptr) {
		TextureObject *texture = static_cast<TextureObject *>(handle);
		GLState::ForgetTexture(texture->id);
		glDeleteTextures(1, &texture->id);
		delete texture;
	}
}

void GAPI_OpenGL::SetTexturePixels(TextureHandle handle, uint32_t width, uint32_t height, Texture::Format format, uint8_t *pixels) {
	GLState::BindTexture(TextureId(handle));

	PixelUpload upload(format, width, height, pixels);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, upload.format, GL_UNSIGNED_BYTE, upload.GetPixels());
}

void GAPI_OpenGL::GenerateMipmaps(TextureHandle handle) {
	// Not possible for NPOT textures on some contexts.
	TextureObject *texture = static_cast<TextureObject *>(handle);
	if (texture == nullptr || !texture->mipmapsAndRepeatAllowed) {
		return;
	}

	GLState::BindTexture(texture->id);
	switch (GLState::mipmapMode) {
	case GLState::MipmapMode::Native:
		glGenerateMipmap(GL_TEXTURE_2D);
		break;
	case GLState::MipmapMode::Extension:
#ifdef USE_GLAD
		glGenerateMipmapEXT(GL_TEXTURE_2D);
#endif
		break;
#if GK3_DESKTOP_GL
	case GLState::MipmapMode::TexParameter:
		// Mipmaps are regenerated whenever pixels are uploaded (see CreateTexture), so there's nothing to do.
		break;
#endif
	}
}

void GAPI_OpenGL::SetTextureWrapMode(TextureHandle handle, Texture::WrapMode wrapMode) {
	GLState::BindTexture(TextureId(handle));

	// Only power-of-two textures can repeat on contexts with limited NPOT support.
	TextureObject *texture = static_cast<TextureObject *>(handle);
	bool repeat = (wrapMode == Texture::WrapMode::Repeat) && texture != nullptr && texture->mipmapsAndRepeatAllowed;
	if (wrapMode == Texture::WrapMode::Repeat && !repeat && texture != nullptr) {
		debug(2, "Texture %u is non-power-of-two and this OpenGL ES context can't repeat it; clamping instead", texture->id);
	}

	GLint wrapParam = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapParam);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapParam);
}

void GAPI_OpenGL::SetTextureFilterMode(TextureHandle handle, Texture::FilterMode filterMode, bool useMipmaps) {
	GLState::BindTexture(TextureId(handle));

	// Mipmaps are only used if the texture can have them.
	TextureObject *texture = static_cast<TextureObject *>(handle);
	useMipmaps = useMipmaps && texture != nullptr && texture->mipmapsAndRepeatAllowed;

	// Determine min/mag filters. These are a little complicated, based on desired filter mode and mipmaps.
	// Defaults (GL_NEAREST) correlate to point filtering.
	GLint minFilterParam = GL_NEAREST;
	GLint magFilterParam = GL_NEAREST;
	if (filterMode == Texture::FilterMode::Bilinear) {
		// Bilinear filtering uses GL_LINEAR. We can also use mipmaps with bilinear filtering.
		minFilterParam = useMipmaps ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR;
		magFilterParam = GL_LINEAR;
	} else if (filterMode == Texture::FilterMode::Trilinear) {
		// Trilinear filtering technically requires mipmaps.
		// If we don't have mipmaps, it is really just bilinear filtering!
		minFilterParam = useMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
		magFilterParam = GL_LINEAR;
	}
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilterParam);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilterParam);
}

void GAPI_OpenGL::SetTextureUnit(uint8_t textureUnit) {
	GLState::SetTextureUnit(textureUnit);
}

void GAPI_OpenGL::ActivateTexture(TextureHandle handle) {
	GLState::BindTexture(TextureId(handle));
}

TextureHandle GAPI_OpenGL::CreateCubemap(const CubemapParams &params) {
	// Generate cube map texture id.
	TextureObject *cubemap = new TextureObject();
	glGenTextures(1, &cubemap->id);

	// Bind the texture id.
	glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap->id);

	// Create each texture for the cubemap.
	// Note that we MUST create 6 textures, or the cubemap will not display properly.
	struct Face {
		GLenum target;
		const CubemapSide *side;
	};
	const Face faces[6] = {
		{GL_TEXTURE_CUBE_MAP_POSITIVE_Z, &params.front},
		{GL_TEXTURE_CUBE_MAP_NEGATIVE_Z, &params.back},
		{GL_TEXTURE_CUBE_MAP_POSITIVE_X, &params.right},
		{GL_TEXTURE_CUBE_MAP_NEGATIVE_X, &params.left},
		{GL_TEXTURE_CUBE_MAP_POSITIVE_Y, &params.top},
		{GL_TEXTURE_CUBE_MAP_NEGATIVE_Y, &params.bottom}};
	for (int i = 0; i < 6; ++i) {
		const CubemapSide &side = *faces[i].side;
		PixelUpload upload(side.format, side.width, side.height, side.pixels);
		glTexImage2D(faces[i].target, 0, upload.internalFormat, side.width, side.height, 0, upload.format, GL_UNSIGNED_BYTE, upload.GetPixels());
	}

	// These settings help to avoid visible seams around the edges of the skybox.
	// Cubemaps never use mipmaps here, so they're complete with a linear filter and clamping (which also is all OpenGL ES 2.0 allows for NPOT).
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
#if GK3_DESKTOP_GL
	if (OpenGLContext.type == OpenGL::kContextGL) {
		// The third wrap coordinate only exists on desktop GL (and ES 3.0); it doesn't matter for cubemaps in ES 2.0.
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	}
#endif
	return cubemap;
}

void GAPI_OpenGL::DestroyCubemap(TextureHandle handle) {
	// Same as destroying any other texture.
	DestroyTexture(handle);
}

void GAPI_OpenGL::ActivateCubemap(TextureHandle handle) {
	GLState::SetTextureUnit(0);
	glBindTexture(GL_TEXTURE_CUBE_MAP, TextureId(handle));
}

BufferHandle GAPI_OpenGL::CreateVertexBuffer(uint32_t vertexCount, const VertexDefinition &vertexDefinition, void *data, MeshUsage usage) {
	VertexBuffer *vertexBuffer = new VertexBuffer();
	vertexBuffer->count = vertexCount;

	// Create vertex buffer of appropriate size.
	{
		// Calculate needed size for buffer based on vertex count and size of each vertex.
		uint32_t size = vertexCount * vertexDefinition.CalculateSize();

		// Create the buffer. It's OK if data is null - this will then just create a properly sized empty buffer.
		vertexBuffer->vbo = OpenGL::Shader::createBuffer(GL_ARRAY_BUFFER, size, data, (usage == MeshUsage::Static) ? GL_STATIC_DRAW : GL_DYNAMIC_DRAW);
	}

	// The VBO is just a chunk of memory, so we must also remember how to interpret it to read each vertex attribute.
	// These are mapped to shader inputs by their semantic (see gAttributeNames).
	// Stride can be calculated once and used over and over.
	// For packed data, stride is zero. For interleaved data, stride is size of vertex.
	vertexBuffer->stride = vertexDefinition.CalculateStride();
	for (size_t attributeIndex = 0; attributeIndex < vertexDefinition.attributes.size(); ++attributeIndex) {
		const VertexAttribute &attribute = vertexDefinition.attributes[attributeIndex];
		int attributeId = static_cast<int>(attribute.semantic);
		if (attributeId < 0 || attributeId >= GLState::kAttributeCount) {
			warning("Vertex attribute semantic %d has no shader input", attributeId);
			continue;
		}

		VertexBuffer::Attribute &bufferAttribute = vertexBuffer->attributes[attributeId];
		bufferAttribute.present = true;
		bufferAttribute.count = attribute.count;
		bufferAttribute.normalize = attribute.normalize;
		bufferAttribute.offset = vertexDefinition.CalculateAttributeOffset(static_cast<int>(attributeIndex), vertexCount);
	}
	return vertexBuffer;
}

void GAPI_OpenGL::DestroyVertexBuffer(BufferHandle handle) {
	// It's valid to destroy a null handle.
	if (handle != nullptr) {
		VertexBuffer *vertexBuffer = static_cast<VertexBuffer *>(handle);
		OpenGL::Shader::freeBuffer(vertexBuffer->vbo);
		delete vertexBuffer;
	}
}

void GAPI_OpenGL::SetVertexBufferData(BufferHandle handle, uint32_t offset, uint32_t size, void *data) {
	glBindBuffer(GL_ARRAY_BUFFER, static_cast<VertexBuffer *>(handle)->vbo);
	glBufferSubData(GL_ARRAY_BUFFER, offset, size, data);
}

BufferHandle GAPI_OpenGL::CreateIndexBuffer(uint32_t indexCount, uint16_t *indexData, MeshUsage usage) {
	// Create the buffer. Even if index data is null, it's fine - this just creates an empty (but properly sized) buffer in that case.
	// This leaves the new buffer bound as the element array buffer.
	// Forced to be the cached binding, because a deleted buffer's id can be reused (see DestroyIndexBuffer), and the id may just happen to be the cached one.
	GLenum glUsage = (usage == MeshUsage::Static) ? GL_STATIC_DRAW : GL_DYNAMIC_DRAW;
	GLuint indexBufferId = OpenGL::Shader::createBuffer(GL_ELEMENT_ARRAY_BUFFER, indexCount * sizeof(GLushort), indexData, glUsage);
	GLState::activeIndexBufferId = indexBufferId;

	// Return handle.
	IndexBuffer *indexBuffer = new IndexBuffer();
	indexBuffer->ibo = indexBufferId;
	indexBuffer->count = indexCount;
	return indexBuffer;
}

void GAPI_OpenGL::DestroyIndexBuffer(BufferHandle handle) {
	// It's valid to destroy a null handle.
	if (handle != nullptr) {
		IndexBuffer *indexBuffer = static_cast<IndexBuffer *>(handle);

		// Deleting a bound buffer unbinds it.
		if (GLState::activeIndexBufferId == indexBuffer->ibo) {
			GLState::activeIndexBufferId = GL_NONE;
		}
		OpenGL::Shader::freeBuffer(indexBuffer->ibo);
		delete indexBuffer;
	}
}

void GAPI_OpenGL::SetIndexBufferData(BufferHandle handle, uint32_t indexCount, uint16_t *indexData) {
	// Bind the buffer.
	GLState::BindIndexBuffer(static_cast<IndexBuffer *>(handle)->ibo);

	// Update its data.
	glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, indexCount * sizeof(GLushort), indexData);
}

ShaderHandle GAPI_OpenGL::CreateShader(const ShaderParams &shaderParams) {
	// Generate a #define string from the feature flag list.
	// The same flags are used for the vertex and fragment shader, as is the shader's name (in error messages).
	Common::String defines;
	Common::String name = "GK3";
	for (size_t i = 0; i < shaderParams.featureFlags.size(); ++i) {
		defines += "#define " + shaderParams.featureFlags[i] + " 1\n";
		name += "+" + shaderParams.featureFlags[i];
	}

	// The sources are in the GLSL 1.20 / GLSL ES 1.00 common subset. OpenGL::Shader adds the "#version" and some compatibility defines before the source.
	// (#defines are fine anywhere in the source, so these just go first.)
	Common::String vertexSource = "#define VERTEX_SHADER 1\n" + defines + shaderParams.vertexShaderSource;
	Common::String fragmentSource = "#define FRAGMENT_SHADER 1\n" + defines + shaderParams.fragmentShaderSource;

	// Compile and link the shaders, binding attribute names to attribute indexes (see gAttributeNames).
	// If compiling or linking fail, ScummVM's shader class has already logged the compiler output.
	OpenGL::Shader *shader = new OpenGL::Shader();
	if (!shader->loadFromStrings(name, vertexSource.c_str(), fragmentSource.c_str(), gAttributeNames, 120) || shader->hasError()) {
		warning("Failed to create shader %s", name.c_str());
		delete shader;
		return nullptr;
	}
	return shader;
}

void GAPI_OpenGL::DestroyShader(ShaderHandle handle) {
	OpenGL::Shader *shader = static_cast<OpenGL::Shader *>(handle);
	if (GLState::activeShader == shader) {
		GLState::activeShader = nullptr;
	}

	// If this was the active shader, the destructor unbinds it.
	delete shader;
}

void GAPI_OpenGL::ActivateShader(ShaderHandle handle) {
	if (handle != nullptr) {
		static_cast<OpenGL::Shader *>(handle)->use();
		GLState::activeShader = static_cast<OpenGL::Shader *>(handle);
	}
}

void GAPI_OpenGL::SetShaderUniformInt(ShaderHandle handle, const char *name, int value) {
	if (OpenGL::Shader *shader = UseShader(handle)) {
		shader->setUniform(name, static_cast<unsigned int>(value));
	}
}

void GAPI_OpenGL::SetShaderUniformFloat(ShaderHandle handle, const char *name, float value) {
	if (OpenGL::Shader *shader = UseShader(handle)) {
		shader->setUniform1f(name, value);
	}
}

void GAPI_OpenGL::SetShaderUniformVector3(ShaderHandle handle, const char *name, const Math::Vector3d &value) {
	if (OpenGL::Shader *shader = UseShader(handle)) {
		shader->setUniform(name, value);
	}
}

void GAPI_OpenGL::SetShaderUniformVector4(ShaderHandle handle, const char *name, const Math::Vector4d &value) {
	if (OpenGL::Shader *shader = UseShader(handle)) {
		shader->setUniform(name, value);
	}
}

void GAPI_OpenGL::SetShaderUniformMatrix4(ShaderHandle handle, const char *name, const Math::Matrix4 &mat) {
	if (OpenGL::Shader *shader = UseShader(handle)) {
		// Math::Matrix4 is row-major, but OpenGL (with transpose = GL_FALSE, which is all that GL ES 2 allows) expects column-major data.
		// So, transpose the matrix before uploading it.
		Math::Matrix4 transposed = mat;
		transposed.transpose();
		shader->setUniform(name, transposed);
	}
}

void GAPI_OpenGL::SetShaderUniformColor(ShaderHandle handle, const char *name, const Color32 &color) {
	if (OpenGL::Shader *shader = UseShader(handle)) {
		shader->setUniform(name, Math::Vector4d(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f));
	}
}

void GAPI_OpenGL::Draw(Primitive primitive, BufferHandle vertexBuffer) {
	// Draw all vertices in the vertex buffer.
	Draw(primitive, vertexBuffer, 0, static_cast<VertexBuffer *>(vertexBuffer)->count);
}

void GAPI_OpenGL::Draw(Primitive primitive, BufferHandle vertexBuffer, uint32_t vertexOffset, uint32_t vertexCount) {
	// Point the shader's vertex attributes at the vertex buffer.
	BindVertexBuffer(static_cast<VertexBuffer *>(vertexBuffer));

	// Draw "count" vertices at offset.
	glDrawArrays(PrimitiveToDrawMode(primitive), vertexOffset, vertexCount);
}

void GAPI_OpenGL::Draw(Primitive primitive, BufferHandle vertexBuffer, BufferHandle indexBuffer) {
	// Draw all indexes in the index buffer.
	Draw(primitive, vertexBuffer, indexBuffer, 0, static_cast<IndexBuffer *>(indexBuffer)->count);
}

void GAPI_OpenGL::Draw(Primitive primitive, BufferHandle vertexBuffer, BufferHandle indexBuffer, uint32_t indexOffset, uint32_t indexCount) {
	// Point the shader's vertex attributes at the vertex buffer.
	BindVertexBuffer(static_cast<VertexBuffer *>(vertexBuffer));

	// Bind the index buffer, since we're drawing with it here.
	GLState::BindIndexBuffer(static_cast<IndexBuffer *>(indexBuffer)->ibo);

	// Draw "count" indices at offset.
	glDrawElements(PrimitiveToDrawMode(primitive), indexCount, GL_UNSIGNED_SHORT, BufferOffset(indexOffset * sizeof(GLushort)));
}

} // namespace GK3
