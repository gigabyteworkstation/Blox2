#include "View.h"
#include "RenderJob.h"
#include "FunctionMarshaller.h"
#include "GfxBase/FrameRateManager.h"
#include "GfxBase/ViewBase.h"
#include "RenderSettingsItem.h"
#include "network/Players.h"
#include "rbx/Log.h"
#include "rbx/Profiler.h"
#include "v8datamodel/DataModel.h"
#include "v8datamodel/UserController.h"
#include "v8datamodel/Workspace.h"
#include <format>

namespace RBX {

View::View(void* hWnd) 
    : fullscreen(false)
{
    marshaller = rbx::make_shared<FunctionMarshaller>();
    mainThread.handle = FunctionMarshaller::currentThreadHandle().handle;

    context.hWnd = hWnd;
    ViewBase::InitPluginModules();

    SDL_GetWindowSize(static_cast<SDL_Window*>(hWnd), &context.width, &context.height);
    
    view.reset(ViewBase::CreateView(CRenderSettings::OpenGL, &context,
                                    &CRenderSettingsItem::singleton()));
    view->initResources();
}

View::~View()
{
    RBXASSERT(!this->game && "Call Stop() before shutting down!");
    view.reset();
}

shared_ptr<DataModel> View::getDataModel() const
{
    return game ? game->getDataModel() : shared_ptr<DataModel>();
}

void View::unbindWorkspace() const
{
    shared_ptr<DataModel> dm = getDataModel();
    if (!dm) return;
    
    DataModel::LegacyLock lock(dm, DataModelJob::Write);
    view->bindWorkspace(boost::shared_ptr<DataModel>());
}

void View::bindWorkspace() const
{
    shared_ptr<DataModel> dm = getDataModel();
    if (!dm) return;
    
    DataModel::LegacyLock lock(dm, DataModelJob::Write);
    view->bindWorkspace(game->getDataModel());
    view->buildGui();
}

void View::resetScheduler() const
{
    TaskScheduler& taskScheduler = TaskScheduler::singleton();
    taskScheduler.add(renderJob);
}

void View::initializeJobs()
{
    shared_ptr<DataModel> dataModel = game->getDataModel();
    renderJob.reset(new RenderJob(this, dataModel));
}

void View::initializeInput()
{
    userInput.reset(new UserInput(this, game));

    if (userInput)
    {
        DataModel::LegacyLock lock(game->getDataModel(), DataModelJob::Write);

        ControllerService* service =
            ServiceProvider::create<ControllerService>(game->getDataModel().get());
        service->setHardwareDevice(userInput.get());
    }
}

void View::PollEvent(const SDL_Event& event) const
{
    SDL_Window* hWnd = static_cast<SDL_Window*>(context.hWnd);
    
    // Handle window events
    if (event.type == SDL_EVENT_WINDOW_FOCUS_GAINED)
    {
        if (fullscreen)
        {
            SDL_ShowWindow(hWnd);
            SDL_RaiseWindow(hWnd);
            SDL_SetWindowFocusable(hWnd, true);
        }
    }
    else if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
    {
        if (fullscreen)
        {
            SDL_MinimizeWindow(hWnd);
        }
    }
    else if (event.type == SDL_EVENT_WINDOW_RESIZED)
    {
        OnResize(event.window.data1, event.window.data2);
    }
    
    // Forward input events to UserInput
    if (userInput)
    {
        userInput->processEvent(event);
    }
}

void View::Start(const shared_ptr<Game>& game)
{
    RBXASSERT(!this->game);
    this->game = game;

    bindWorkspace();
    initializeJobs();
    initializeInput();
    resetScheduler();
}

void View::RemoveJobs()
{
    if (renderJob)
    {
        // Wait for render job to complete
        TaskScheduler::singleton().removeBlocking(renderJob, 
            boost::bind(&FunctionMarshaller::execute, marshaller.get()));
    }

    // Process any remaining marshalled events
    marshaller->execute();

    renderJob.reset();
}

void View::Stop()
{
    RBXASSERT(this->game);
    
    RemoveJobs();

    // Clean up input
    if (game && game->getDataModel())
    {
        if (ControllerService* service = 
            ServiceProvider::create<ControllerService>(game->getDataModel().get()))
        {
            service->setHardwareDevice(nullptr);
        }
    }

    if (userInput)
    {
        userInput->removeJobs();
        userInput.reset();
    }

    unbindWorkspace();
    game.reset();
}

void View::SetFullscreen(bool value)
{
    SDL_Window* hWnd = static_cast<SDL_Window*>(context.hWnd);
    
    if (value)
    {
        SDL_SetWindowFullscreen(hWnd, true);
    }
    else
    {
        SDL_SetWindowFullscreen(hWnd, false);
    }
    
    fullscreen = value;
}

bool View::IsFullscreen() const
{
    return fullscreen;
}

void View::Close() const
{
    SDL_DestroyWindow(static_cast<SDL_Window*>(context.hWnd));
}

void View::OnResize(int width, int height) const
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