#include "FunctionMarshaller.h"

namespace RBX
{
     FunctionMarshaller::FunctionMarshaller()
    { mainThread = currentThreadHandle(); }

     FunctionMarshaller::ThreadHandle FunctionMarshaller::currentThreadHandle()
    {
        ThreadHandle h{};
#ifdef _WIN32
        h.handle = static_cast<std::uintptr_t>(::GetCurrentThreadId());
#else
        h.handle = reinterpret_cast<std::uintptr_t>(pthread_self());
#endif
        return h;
    }

     bool FunctionMarshaller::isMainThread(const ThreadHandle& t) const
    {
#ifdef _WIN32
        return t.handle == mainThread.handle;
#else
        return pthread_equal(reinterpret_cast<pthread_t>(t.handle),
                             reinterpret_cast<pthread_t>(mainThread.handle)) != 0;
#endif
    }

     void FunctionMarshaller::execute()
    {
        FuncType* raw;
        while (queue.pop(raw))
        {
            std::unique_ptr<FuncType> task(raw); // take ownership
            (*task)();
        }
    }

     bool FunctionMarshaller::proxyAsync(ThreadHandle target, FuncType&& func)
    {
        if (!isMainThread(target))
            return false;

        auto ptr = std::make_unique<FuncType>(boost::move(func));
        return queue.push(ptr.release());          // give raw ptr to queue
    }

     bool FunctionMarshaller::proxySync(ThreadHandle target, const FuncType& func)
    {
        if (!isMainThread(target))
            return false;

        if (isMainThread(currentThreadHandle()))
        {
            func();
            return true;
        }

        boost::mutex mtx;
        boost::condition_variable cv;
        bool done = false;

        auto job = std::make_unique<FuncType>([&]
        {
            func();
            boost::lock_guard<boost::mutex> lock(mtx);
            done = true;
            cv.notify_one();
        });

        if (!queue.push(job.get()))
            return false;                 // queue full

        job.release();                    // ownership transferred to queue
        boost::unique_lock<boost::mutex> lock(mtx);
        cv.wait(lock, [&] { return done; });
        return true;
    }

} // namespace RBX
