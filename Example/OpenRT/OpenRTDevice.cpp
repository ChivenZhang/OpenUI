/*=================================================
* Copyright © 2020-2026 ChivenZhang.
* All Rights Reserved.
* =====================Note=========================
*
*
* ====================History=======================
* Created by chivenzhang@gmail.com.
*
* =================================================*/
#ifdef OPENUI_ENABLE_OPENRT
#include "OpenRTDevice.h"
#include "OpenRTRender.h"
#include "OpenRTPainter.h"
#include "SDL3InputEnum.h"
#include <OpenRT/OpenRTX.h>
#include <OpenRT/OpenGL.h>

OpenRTDevice::OpenRTDevice()
{
	// Initialize Window Context

	auto W = 1000, H = 600;
	auto window = SDL_CreateWindow("https://github.com/ChivenZhang/OpenUI.git", W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
	if (window == nullptr) UI_FATAL("Window could not be created! SDL_Error: %s", SDL_GetError());
	auto context = SDL_GL_CreateContext(window);
	if (context == nullptr)
	{
		SDL_DestroyWindow(window);
		UI_FATAL("GL context could not be created! SDL_Error: %s", SDL_GetError());
	}
	SDL_GL_MakeCurrent(window, context);
	SDL_GL_SetSwapInterval(0);
	m_Window = window;
	m_Context = context;

	// Initialize OpenUI context

	auto scale = SDL_GetWindowDisplayScale(window);
	UIConfig config{.DisplayScale = scale};
	auto canvas = UINew<UICanvas>(config);
	canvas->setDevice(this);
    canvas->setRender(UINew<OpenRTRender>(canvas.get()));
    canvas->setPainter(UINew<OpenRTPainter>(canvas.get(), W, H));
    m_Canvas = canvas;

    SDL_ShowWindow(window);
}

OpenRTDevice::~OpenRTDevice()
{
	SDL_GL_MakeCurrent(m_Window, m_Context);
	m_Canvas = nullptr;

	if (m_Cursor) { SDL_DestroyCursor(m_Cursor); m_Cursor = nullptr; }

	SDL_GL_DestroyContext(m_Context); m_Context = nullptr;
    SDL_DestroyWindow(m_Window); m_Window = nullptr;
}

UICanvasRaw OpenRTDevice::getCanvas() const
{
    return m_Canvas.get();
}

void OpenRTDevice::setCursor(UIString type)
{
	SDL_SystemCursor id = SDL_SYSTEM_CURSOR_DEFAULT;
	if (type == "pointer" || type == "hand") id = SDL_SYSTEM_CURSOR_POINTER;
	else if (type == "text" || type == "ibeam") id = SDL_SYSTEM_CURSOR_TEXT;
	else if (type == "crosshair") id = SDL_SYSTEM_CURSOR_CROSSHAIR;
	else if (type == "move" || type == "all-scroll") id = SDL_SYSTEM_CURSOR_MOVE;
	else if (type == "wait") id = SDL_SYSTEM_CURSOR_WAIT;
	else if (type == "progress") id = SDL_SYSTEM_CURSOR_PROGRESS;
	else if (type == "not-allowed" || type == "no-drop") id = SDL_SYSTEM_CURSOR_NOT_ALLOWED;
	else if (type == "ew-resize" || type == "col-resize") id = SDL_SYSTEM_CURSOR_EW_RESIZE;
	else if (type == "ns-resize" || type == "row-resize") id = SDL_SYSTEM_CURSOR_NS_RESIZE;
	else if (type == "nesw-resize") id = SDL_SYSTEM_CURSOR_NESW_RESIZE;
	else if (type == "nwse-resize") id = SDL_SYSTEM_CURSOR_NWSE_RESIZE;
	else if (type == "n-resize") id = SDL_SYSTEM_CURSOR_N_RESIZE;
	else if (type == "s-resize") id = SDL_SYSTEM_CURSOR_S_RESIZE;
	else if (type == "e-resize") id = SDL_SYSTEM_CURSOR_E_RESIZE;
	else if (type == "w-resize") id = SDL_SYSTEM_CURSOR_W_RESIZE;
	else if (type == "ne-resize") id = SDL_SYSTEM_CURSOR_NE_RESIZE;
	else if (type == "nw-resize") id = SDL_SYSTEM_CURSOR_NW_RESIZE;
	else if (type == "se-resize") id = SDL_SYSTEM_CURSOR_SE_RESIZE;
	else if (type == "sw-resize") id = SDL_SYSTEM_CURSOR_SW_RESIZE;

	if (m_Cursor)
	{
		SDL_DestroyCursor(m_Cursor);
		m_Cursor = nullptr;
	}
	m_Cursor = SDL_CreateSystemCursor(id);
	if (m_Cursor) SDL_SetCursor(m_Cursor);
}

UIString OpenRTDevice::getClipText() const
{
	char* text = SDL_GetClipboardText();
	UIString result = text ? text : "";
	SDL_free(text);
	return result;
}

void OpenRTDevice::setClipText(UIString text)
{
	SDL_SetClipboardText(text.c_str());
}

void OpenRTDevice::setKeyboard(bool value)
{
	if (m_Window == nullptr) return;
	if (value) SDL_StartTextInput(m_Window);
	else SDL_StopTextInput(m_Window);
}

bool OpenRTDevice::translateText(UIString text, UIString& result) const
{
	if (text.empty()) return false;
	result = std::move(text);
	return true;
}

void OpenRTDevice::logMessage(uint8_t type, UIString text) const
{
	switch (type)
	{
	case 0: UI_DEBUG("%s", text.c_str()); break;
	case 1: UI_INFO("%s", text.c_str()); break;
	case 2: UI_WARN("%s", text.c_str()); break;
	default: UI_ERROR("%s", text.c_str()); break;
	}
}

bool OpenRTDevice::update()
{
	auto canvas = getCanvas();
	auto window = getWindow();
	auto render = canvas->getRender({});

	// Send events to OpenUI

	SDL_Event event;
	while (SDL_PollEvent(&event))
	{
		switch (event.type)
		{
		case SDL_EVENT_QUIT:
			{
				return false;
			}
			break;
		case SDL_EVENT_KEY_DOWN:
			{
				UIKeyDownEvent event2(SDL3InputEnum::GetKeyboardEnum(event.key.key), SDL3InputEnum::GetModifierEnum(event.key.mod), event.key.scancode, event.key.key, event.key.mod, UIString(), event.key.repeat);
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_KEY_UP:
			{
				UIKeyUpEvent event2(SDL3InputEnum::GetKeyboardEnum(event.key.key), SDL3InputEnum::GetModifierEnum(event.key.mod), event.key.scancode, event.key.key, event.key.mod, UIString(), event.key.repeat);
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_TEXT_EDITING:
			{
				auto modifiers = SDL_GetModState();
				UITextInputEvent event2(0, SDL3InputEnum::GetModifierEnum(modifiers), 0, 0, modifiers,
					event.edit.text ? event.edit.text : "", 1, false,
					event.edit.start < 0 ? UINT32_MAX : uint32_t(event.edit.start),
					event.edit.length < 0 ? 0 : uint32_t(event.edit.length));
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_TEXT_INPUT:
			{
				auto modifiers = SDL_GetModState();
				UITextInputEvent event2(0, SDL3InputEnum::GetModifierEnum(modifiers), 0, 0, modifiers,
					event.text.text ? event.text.text : "", 1, true);
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_MOUSE_MOTION:
			{
				int x, y;
				SDL_GetWindowPosition(window, &x, &y);
				UIMouseMoveEvent event2(event.motion.x, event.motion.y, x + event.motion.x, y + event.motion.y, SDL3InputEnum::GetMouseEnum(event.button.button),
										SDL3InputEnum::GetMouseEnum(event.button.button), SDL3InputEnum::GetModifierEnum(event.key.mod));
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			{
				int x, y;
				SDL_GetWindowPosition(window, &x, &y);
				if (event.button.clicks == 1)
				{
					UIMouseDownEvent event2(event.motion.x, event.motion.y, x + event.motion.x, y + event.motion.y, SDL3InputEnum::GetMouseEnum(event.button.button),
											SDL3InputEnum::GetMouseEnum(event.button.button), SDL3InputEnum::GetModifierEnum(event.key.mod), event.button.clicks);
					canvas->sendEvent(nullptr, &event2);
				}
				else
				{
					UIMouseDblClickEvent event2(event.motion.x, event.motion.y, x + event.motion.x, y + event.motion.y, SDL3InputEnum::GetMouseEnum(event.button.button),
												SDL3InputEnum::GetMouseEnum(event.button.button), SDL3InputEnum::GetModifierEnum(event.key.mod), event.button.clicks);
					canvas->sendEvent(nullptr, &event2);
				}
			}
			break;
		case SDL_EVENT_MOUSE_BUTTON_UP:
			{
				int x, y;
				SDL_GetWindowPosition(window, &x, &y);
				UIMouseUpEvent event2(event.motion.x, event.motion.y, x + event.motion.x, y + event.motion.y, SDL3InputEnum::GetMouseEnum(event.button.button),
									SDL3InputEnum::GetMouseEnum(event.button.button), SDL3InputEnum::GetModifierEnum(event.key.mod));
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_MOUSE_WHEEL:
			{
				int x, y;
				SDL_GetWindowPosition(window, &x, &y);
				UIMouseWheelEvent event2(event.wheel.x, event.wheel.y, event.wheel.x, event.wheel.y, event.wheel.mouse_x, event.wheel.mouse_y, x + event.wheel.mouse_x, y + event.wheel.mouse_y,
										SDL3InputEnum::GetMouseEnum(event.button.button), SDL3InputEnum::GetMouseEnum(event.button.button), SDL3InputEnum::GetModifierEnum(event.key.mod));
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_MOUSE_ENTER:
			{
				int x, y;
				SDL_GetWindowPosition(window, &x, &y);
				UIMouseEnterEvent event2(event.motion.x, event.motion.y, x + event.motion.x, y + event.motion.y, SDL3InputEnum::GetMouseEnum(event.button.button),
										SDL3InputEnum::GetMouseEnum(event.button.button), SDL3InputEnum::GetModifierEnum(event.key.mod));
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_MOUSE_LEAVE:
			{
				int x, y;
				SDL_GetWindowPosition(window, &x, &y);
				UIMouseLeaveEvent event2(event.motion.x, event.motion.y, x + event.motion.x, y + event.motion.y, SDL3InputEnum::GetMouseEnum(event.button.button),
										SDL3InputEnum::GetMouseEnum(event.button.button), SDL3InputEnum::GetModifierEnum(event.key.mod));
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_SHOWN:
			{
				UIShowEvent event2;
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_HIDDEN:
			{
				UIHideEvent event2;
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
			{
				UICloseEvent event2;
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_MOVED:
			{
				UIMoveEvent event2(event.window.data1, event.window.data2);
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
			{
				canvas->layoutWidget();
				UIResizeEvent event2(event.window.data1, event.window.data2);
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_MINIMIZED:
			break;
		case SDL_EVENT_WINDOW_MAXIMIZED:
			break;
		case SDL_EVENT_WINDOW_RESTORED:
			break;
		case SDL_EVENT_WINDOW_FOCUS_GAINED:
			{
				UIFocusEvent event2(true);
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		case SDL_EVENT_WINDOW_FOCUS_LOST:
			{
				UIFocusEvent event2(false);
				canvas->sendEvent(nullptr, &event2);
			}
			break;
		default:
			break;
		}
	}

	// Paint the canvas, then present the premultiplied target over the window.

	int32_t width = 0, height = 0;
	SDL_GetWindowSizeInPixels(window, &width, &height);
	if (width <= 0 || height <= 0) return true;

	SDL_GL_MakeCurrent(m_Window, m_Context);

	auto t0 = SDL_GetTicksNS() * 1e-9;
	if (render)
	{
		auto source = render->newImage((uint32_t)width, (uint32_t)height);
		if (source.Texture)
		{
			canvas->setTarget(source);
			canvas->updateWidget(::clock() * 0.001f, UIRect{0, 0, (float)width, (float)height});
		}
		if (auto target = source.Texture ? (rt_texture_t*)(uintptr_t)source.Texture : nullptr)
		{
			GLuint name = target->default_view.native ? *static_cast<GLuint*>(target->default_view.native) : 0;
			GLuint readFbo = 0;
			glGenFramebuffers(1, &readFbo);
			glBindFramebuffer(GL_READ_FRAMEBUFFER, readFbo);
			glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, name, 0);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
			glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			glDeleteFramebuffers(1, &readFbo);
		}

		SDL_GL_SwapWindow(m_Window);

		if (source.Texture) render->delImage(source);
	}
	else
	{
		glClearColor(0,0,0,0);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		SDL_GL_SwapWindow(m_Window);
	}

	auto t1 = SDL_GetTicksNS() * 1e-9;

	std::cout << 1.0f / (t1 - t0) << " fps" << std::endl;
	return true;
}

SDL_Window* OpenRTDevice::getWindow() const
{
    return m_Window;
}

#endif
