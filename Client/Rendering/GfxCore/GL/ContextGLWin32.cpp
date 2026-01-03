#include "ContextGL.h"

#include "HeadersGL.h"

#include "rbx/Debug.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <SDL3/SDL_video.h>


FASTFLAG(DebugGraphicsGL)
static bool ReloadWGL(HDC dc)
{
    if (!gladLoaderLoadWGL(dc))
    {
        return false;
    }

    return true;
}

namespace RBX
{
namespace Graphics
{
class ContextGLWin32: public ContextGL
{
public:
    ContextGLWin32(void* windowHandle)
        : hwnd(reinterpret_cast<HWND>(windowHandle))
        , hdc(GetDC(hwnd))
        , hglrc(NULL)
    {
        SDL_Window* sdlWindow = reinterpret_cast<SDL_Window*>(windowHandle);

        // Check if it's a valid SDL window
        if (SDL_GetWindowFlags(sdlWindow) != 0)
        {
            // It's an SDL_Window, extract the native handle
            SDL_PropertiesID props = SDL_GetWindowProperties(sdlWindow);
            if (props)
            {
#ifdef _WIN32
                hwnd = (HWND)SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
#elif defined(__linux__)
                // For X11:
                // Display* display = (Display*)SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
                // Window x11window = (Window)SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
#elif defined(__APPLE__)
                // For macOS:
                // NSWindow* nswindow = (__bridge NSWindow*)SDL_GetPointerProperty(props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);
#endif
            }

            if (!hwnd)
                throw RBX::runtime_error("Failed to get native window handle from SDL_Window");
        }
        else
        {
            // It's already a native window handle
            hwnd = reinterpret_cast<HWND>(windowHandle);
        }
        PIXELFORMATDESCRIPTOR pfd = {};
        pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
        pfd.nVersion = 1;
        pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfd.iPixelType = PFD_TYPE_RGBA;
        pfd.cColorBits = 32;
        pfd.cAlphaBits = 8;
        pfd.cDepthBits = 24;
        pfd.cStencilBits = 8;
        pfd.iLayerType = PFD_MAIN_PLANE;

        int pf = ChoosePixelFormat(hdc, &pfd);

        if (!pf)
            throw RBX::runtime_error("Error choosing pixel format: %x", GetLastError());

        if (!SetPixelFormat(hdc, pf, &pfd))
            throw RBX::runtime_error("Error setting pixel format: %x", GetLastError());

        hglrc = wglCreateContext(hdc);

        if (!hglrc)
            throw RBX::runtime_error("Error creating context: %x", GetLastError());

        if (!wglMakeCurrent(hdc, hglrc))
            throw RBX::runtime_error("Error changing context: %x", GetLastError());

        if (!gladLoaderLoadWGL(hdc))
        {
            throw RBX::runtime_error("Failed to load WGL extensions");
        }

        if (FFlag::DebugGraphicsGL)
        {
            if (GLAD_WGL_ARB_create_context)
            {
                wglMakeCurrent(NULL, NULL);
                wglDeleteContext(hglrc);

                const int attribs[] = {
                    WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_DEBUG_BIT_ARB,
                    0, 0
                };

                hglrc = wglCreateContextAttribsARB(hdc, NULL, attribs);

                if (!hglrc)
                    throw RBX::runtime_error("Error creating debug context: %x", GetLastError());

                if (!wglMakeCurrent(hdc, hglrc))
                    throw RBX::runtime_error("Error changing context: %x", GetLastError());

                if (!ReloadWGL(hdc))
                    throw RBX::runtime_error("Failed to reload GLAD");
            }
        }

        // Set swap interval (vsync off)
        if (wglSwapIntervalEXT)
            wglSwapIntervalEXT(0);
    }

    ~ContextGLWin32()
    {
        if (wglGetCurrentContext() == hglrc)
            wglMakeCurrent(NULL, NULL);

        wglDeleteContext(hglrc);
    }

    virtual void setCurrent()
    {
        if (wglGetCurrentContext() != hglrc)
        {
            BOOL result = wglMakeCurrent(hdc, hglrc);
            RBXASSERT(result);
        }
    }

    virtual void swapBuffers()
    {
        RBXASSERT(wglGetCurrentContext() == hglrc);

        SwapBuffers(hdc);
    }

    virtual unsigned int getMainFramebufferId()
    {
        return 0;
    }

    virtual bool isMainFramebufferRetina()
    {
        return false;
    }

    virtual std::pair<unsigned int, unsigned int> updateMainFramebuffer(unsigned int width, unsigned int height)
    {
        RECT rect = {};
        GetClientRect(hwnd, &rect);

        return std::make_pair(rect.right - rect.left, rect.bottom - rect.top);
    }

private:
    HWND hwnd;
    HDC hdc;
    HGLRC hglrc;
};

ContextGL* ContextGL::create(void* windowHandle)
{
    return new ContextGLWin32(windowHandle);
}

}
}