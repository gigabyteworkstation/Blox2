#include "RenderJob.h"

#include "GfxBase/ViewBase.h"
#include "GfxBase/FrameRateManager.h"

#include "network/api.h"
#include "network/Players.h"

#include "rbx/Log.h"
#include "rbx/SystemUtil.h"

#include "rbx/Profiler.h"
#include "v8datamodel/Workspace.h"

#include "View.h"
#include "RenderSettingsItem.h"

#include <boost/atomic.hpp>

FASTFLAG(RenderLowLatencyLoop)

boost::atomic<bool> stopRendering{false};

namespace RBX
{
    RenderJob::RenderJob(View* robloxView,

                         const shared_ptr<DataModel>& dataModel)
        : BaseRenderJob(CRenderSettingsItem::singleton().getMinFrameRate(),
                        CRenderSettingsItem::singleton().getMaxFrameRate(), dataModel)
          , stopped(0)
          , prepareBeginEvent(false)
          , prepareEndEvent(false)
          , robloxView(robloxView)
    {
    }

    void RenderJob::stop()
    {
        stopped = 1;
    }


    Time::Interval RenderJob::timeSinceLastRender() const
    {
        return Time::now<Time::Fast>() - lastRenderTime;
    }

    Time::Interval RenderJob::sleepTime(const Stats& stats)
    {
        if (isAwake)
            return computeStandardSleepTime(stats, maxFrameRate);
        else
            return RBX::Time::Interval::max();
    }

    void RenderJob::scheduleRender(const weak_ptr<RenderJob>& selfWeak, ViewBase* view, const double timeJobStart)
    {
        const shared_ptr<RenderJob>& self = selfWeak.lock();
        if (!self) return;

        self->prepareBeginEvent.Wait();

        view->renderPrepare(self.get());

        self->prepareEndEvent.Set();

        view->renderPerform(timeJobStart);

        self->wake();
    }

    static void scheduleRenderLegacy(const weak_ptr<RenderJob>& selfWeak, ViewBase* view, const double timeJobStart)
    {
        if (const shared_ptr<RenderJob>& self = selfWeak.lock())
        {
            view->renderPrepare(self.get());
            view->renderPerform(timeJobStart);
            self->wake();
        }
    }


    TaskScheduler::StepResult RenderJob::stepDataModelJob(const Stats& stats)
    {

        const shared_ptr<DataModel> dm = robloxView->getDataModel();
        if (!dm || stopped)
            return TaskScheduler::Done;

        const double timeJobStart = Time::nowFastSec();

        ViewBase* view = robloxView->GetGfxView();

        if (FFlag::RenderLowLatencyLoop)
        {
            DataModel::scoped_write_request request(dm.get());

            const double renderDelta = timeSinceLastRender().seconds();

            lastRenderTime = Time::now<Time::Fast>();
            isAwake = false;

            robloxView->marshaller->proxyAsync(robloxView->mainThread,
                                               bind(&scheduleRender, weak_from(this), view, timeJobStart));

            view->updateVR();

            dm->renderStep(renderDelta);

            prepareBeginEvent.Set();
            prepareEndEvent.Wait();
        }
        else
        {
            DataModel::scoped_write_request request(robloxView->getDataModel().get());

            view->updateVR();

            const float secondsElapsed = robloxView->GetGfxView()->getFrameRateManager()->GetFrameTimeStats().
                                                     getLatest() / 1000.f;

            dm->renderStep(secondsElapsed);

            isAwake = false;
            lastRenderTime = Time::now<Time::Fast>();

            robloxView->marshaller->proxyAsync(robloxView->mainThread,
                                               bind(&scheduleRenderLegacy, weak_from(this), view, timeJobStart));
        }

        return TaskScheduler::Stepped;
    }

    std::string RenderJob::getMetric(const std::string& metric) const
    {
        if (metric == "Graphics Mode")
            return "SDL3_GPU";
        if (metric == "Render")
        {
            // std::format fmt("%.1f/s %d%%");
            // fmt % averageStepsPerSecond() % (int)(100.0 * averageDutyCycle());
            return "Skip";
        }

        ViewBase* view = robloxView->GetGfxView();
        if (RBX::FrameRateManager* frm = view ? view->getFrameRateManager() : 0)
        {
            if (metric == "FRM") return (frm->IsBlockCullingEnabled()) ? "On" : "Off";
            if (metric == "Anti-Aliasing")
                return (frm->getAntialiasingMode() == CRenderSettings::AntialiasingOn)
                           ? "On"
                           : "Off";
        }

        RBXASSERT(0);
        return "?";
    }

    double RenderJob::getMetricValue(const std::string& metric) const
    {
        ViewBase* view = robloxView->GetGfxView();

        if (metric == "Render Duty") return averageDutyCycle();
        if (metric == "Render FPS") return averageStepsPerSecond();
        if (metric == "Render Job Time") return averageStepTime();
        if (metric == "Render Nominal FPS") return 1000.0 / view->getFrameRateManager()->GetRenderTimeAverage();
        if (metric == "Delta Between Renders") return view->getMetricValue(metric);
        if (metric == "Total Render") return view->getMetricValue(metric);
        if (metric == "Present Time") return view->getMetricValue(metric);
        if (metric == "GPU Delay") return view->getMetricValue(metric);
        if (metric == "Video Memory") return SystemUtil::getVideoMemory();

        RBXASSERT(0);
        return 0.0;
    }
} // namespace RBX
