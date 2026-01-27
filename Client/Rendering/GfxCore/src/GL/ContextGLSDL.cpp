#include "GL/ContextGL.h"
#include "rbx/Debug.h"

#include <SDL3/SDL_video.h>

#include "GL/HeadersGL.h"

#include "GfxBase/ViewBase.h"

#ifdef GFX_GLBINDING 
#include <glbinding/glbinding.h>
#endif

LOGGROUP(Graphics)

namespace RBX { 
namespace Graphics
{

    class ContextGLSDL: public ContextGL
    {
    public:
        ContextGLSDL(void* handle)
            : window(static_cast<SDL_Window*>(handle)), surfaceWidth(0), surfaceHeight(0)
        {

            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
            context = SDL_GL_CreateContext(window);
            if (!context)
            {
                FASTLOGS(FLog::Graphics, "No current GL context, SDL ERROR: %s", SDL_GetError());
                throw RBX::runtime_error("No current GL context");
            }

            glbinding::initialize(SDL_GL_GetProcAddress);

            SDL_GL_MakeCurrent(window, context);
            SDL_GL_SetSwapInterval(0);

            int w = 0, h = 0;
            SDL_GetWindowSize(window, &w, &h);
            surfaceWidth = static_cast<unsigned int>(w);
            surfaceHeight = static_cast<unsigned int>(h);

            FASTLOG2(FLog::Graphics, "Window size: %dx%d", surfaceWidth, surfaceHeight);
        }

        ~ContextGLSDL()
        {
            printf("~ContextGLSDL()\n");
            SDL_GL_DestroyContext(context);
        }

        virtual void setCurrent()
        {
            SDL_GL_MakeCurrent(window, context);
        }

        virtual void swapBuffers()
        {
            SDL_GL_SwapWindow(window);
        }

        virtual unsigned int getMainFramebufferId()
        {
            return 0;
        }

        virtual bool isMainFramebufferRetina()
        {
            return false;
        }

        virtual void updateWindowHandle(void * handle)
        {
        }

        virtual std::pair<unsigned int, unsigned int> updateMainFramebuffer(unsigned int width, unsigned int height)
        {
            return std::make_pair(surfaceWidth, surfaceHeight);
        }

    private:
        SDL_Window* window;
        SDL_GLContext context;
        unsigned int surfaceWidth;
        unsigned int surfaceHeight;
    };

    ContextGL* ContextGL::create(void* handle)
    {
        return new ContextGLSDL(handle);
    }
} }