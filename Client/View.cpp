
#include "View.h"
#include "RenderJob.h"

#include "FunctionMarshaller.h"
#include "GfxBase/ViewBase.h"
#include "GfxBase/FrameRateManager.h"
#include "network/api.h"
#include "network/Players.h"
#include "rbx/Log.h"
#include "RenderSettingsItem.h"
#include <format>

#include "rbx/Profiler.h"
#include "v8datamodel/UserController.h"
#include "v8datamodel/Workspace.h"

namespace RBX
{
    View::View(void* hWnd): fullscreen(false)
    {
        marshaller = rbx::make_shared<FunctionMarshaller>();
        mainThread.handle = FunctionMarshaller::currentThreadHandle().handle;

        context.hWnd = hWnd;
        ViewBase::InitPluginModules();

        SDL_GetWindowSize(static_cast<SDL_Window*>(hWnd), &context.width, &context.height);
        view.reset(RBX::ViewBase::CreateView(RBX::CRenderSettings::OpenGL, &context,
                                             &CRenderSettingsItem::singleton()));
        view->initResources();
    }

    View::~View()
    {
        RBXASSERT(!this->game && "Call Stop() before shutting down!");
        view.reset();
    }

    shared_ptr<RBX::DataModel> View::getDataModel() const
    {
        return game ? game->getDataModel() : shared_ptr<RBX::DataModel>();
    }

    void View::unbindWorkspace() const
    {
        const shared_ptr<DataModel> dm = getDataModel();
        DataModel::LegacyLock lock(dm, DataModelJob::Write);
        view->bindWorkspace(boost::shared_ptr<DataModel>());
    }

    void View::bindWorkspace() const
    {
        const shared_ptr<DataModel> dm = getDataModel();
        DataModel::LegacyLock lock(dm, DataModelJob::Write);
        
        marshaller->proxySync(mainThread, [this]() {
            view->bindWorkspace(game->getDataModel());
            view->buildGui();
        });
    }

    void View::resetScheduler() const
    {
        TaskScheduler& taskScheduler = TaskScheduler::singleton();
        taskScheduler.add(renderJob);
    }

    void View::initializeJobs()
    {
        const shared_ptr<DataModel> dataModel = game->getDataModel();
        renderJob.reset(new RenderJob(this, dataModel));
    }

    void View::PollEvent(const SDL_Event& event) const
    {
        const auto& hWnd = static_cast<SDL_Window*>(context.hWnd);
        if (event.type)
        {
            if (event.window.type == SDL_EVENT_WINDOW_FOCUS_GAINED)
            {
                if (fullscreen)
                {
                    SDL_ShowWindow(hWnd);
                    SDL_RaiseWindow(hWnd);
                    SDL_SetWindowFocusable(hWnd, true);
                }
            }
            else if (event.window.type == SDL_EVENT_WINDOW_FOCUS_LOST)
            {
                if (fullscreen)
                {
                    SDL_MinimizeWindow(hWnd);
                }
            }
        }
        else
        {
        }
    }

    void View::Start(const shared_ptr<Game>& game)
    {
        RBXASSERT(!this->game);
        this->game = game;

        marshaller->proxySync(mainThread, [this]() {
            bindWorkspace();
            initializeJobs();
            resetScheduler();
        });
    }

    void View::RemoveJobs()
    {
        if (renderJob)
        {
            //const boost::function<void()> callback;
            //TaskScheduler::singleton().removeBlocking(renderJob, callback);
        }

        renderJob.reset();
    }

    void View::SetFullscreen(const bool value)
    {
        fullscreen = value;
    }

    bool View::IsFullscreen() const
    {
        return fullscreen;
    }

    void View::Stop()
    {
        RBXASSERT(this->game);
        this->RemoveJobs();

        if (game && game->getDataModel())
            if (ControllerService* service = ServiceProvider::create<ControllerService>(
                game->getDataModel().get()))
                service->setHardwareDevice(nullptr);

        // if (userInput)
        // {
        //    userInput->removeJobs();
        //     userInput.reset();
        //  }

        unbindWorkspace();
        game.reset();
    }

    void View::Close() const
    {
        SDL_DestroyWindow(static_cast<SDL_Window*>(context.hWnd));
    }

    void View::OnResize(const int width, const int height) const
    {
        view->onResize(width, height);
    }

    void View::Execute()
    {
        marshaller->execute();
    }

    int View::getWidth() const
    {
        int width;
        SDL_GetWindowSize(static_cast<SDL_Window*>(context.hWnd), &width, nullptr);
        return width;
    }

    int View::getHeight() const
    {
        int height;
        SDL_GetWindowSize(static_cast<SDL_Window*>(context.hWnd), nullptr, &height);
        return height;
    }
} // namespace RBX
