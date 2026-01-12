#pragma once

#include "v8datamodel/BaseRenderJob.h"
#include "v8datamodel/DataModel.h"
#include "rbx/rbxTime.h"
#include "rbx/TaskScheduler.h"
#include "rbx/TaskScheduler.Job.h"
#include "util/IMetric.h"

namespace RBX
{
    class ViewBase;
    class RenderJob : public BaseRenderJob, public IMetric
    {
        volatile int stopped;

        CEvent prepareBeginEvent;
        CEvent prepareEndEvent;

        static void scheduleRender(const weak_ptr<RenderJob>& selfWeak, ViewBase* view, double timeJobStart);

    public:
        RenderJob(View* robloxView,
                  const shared_ptr<DataModel>& dataModel);

        Time::Interval timeSinceLastRender() const;
        Time::Interval sleepTime(const Stats& stats);
        View* robloxView;

        virtual TaskScheduler::StepResult stepDataModelJob(const Stats& stats);

        virtual std::string getMetric(const std::string& metric) const;
        virtual double getMetricValue(const std::string& metric) const;

        void stop();
    };
} // namespace RBX
