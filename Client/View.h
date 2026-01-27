#pragma once

#include <SDL3/SDL_events.h>
#include "FunctionMarshaller.h"

#include "GfxBase/ViewBase.h"
#include "v8datamodel/DataModel.h"
#include "UserInput.h"

namespace RBX
{
    class RenderJob;
    namespace Tasks { class Sequence; }
    class View
    {
    public:
        explicit View(void* hWnd);
        ~View();

        shared_ptr<DataModel> getDataModel() const;
        FunctionMarshaller::ThreadHandle mainThread;
        shared_ptr<FunctionMarshaller> marshaller;
	    scoped_ptr<UserInput> userInput;

        ViewBase* GetGfxView() const { return view.get(); }
        void* GetHWnd() const { return context.hWnd; }

        void bindWorkspace() const;
        void unbindWorkspace() const;

        void resetScheduler() const;
        void initializeJobs();
	    void initializeInput();

        void Start (const shared_ptr<Game>& game);
        void RemoveJobs();
        void Execute();
        void OnResize(int width, int height) const;
        void PollEvent(const SDL_Event& event) const;
        void Stop();
        bool IsFullscreen() const;
        void SetFullscreen(bool value);
        void Close() const;


        int getWidth() const;
        int getHeight() const;

    private:
        bool fullscreen;

        shared_ptr<Game> game;
        scoped_ptr<ViewBase> view;
        OSContext context;
        shared_ptr<Tasks::Sequence> sequence;
        shared_ptr<RenderJob> renderJob;

    };


} // namespace RBX
