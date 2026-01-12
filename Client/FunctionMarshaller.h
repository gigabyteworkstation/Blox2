#pragma once
#include <boost/lockfree/spsc_queue.hpp> 
#include <boost/thread/condition_variable.hpp>
#include <boost/thread/mutex.hpp>
#include <boost/thread/thread_only.hpp>
#include <boost/function.hpp>

#include <boost/scoped_ptr.hpp>

#include <memory>

#include <cstdint>

#ifdef _WIN32
#   include <windows.h>
#else
#   include <pthread.h>
#endif

namespace RBX
{
	class FunctionMarshaller {
	public:

		using FuncType = boost::function<void()>;
		using ThreadHandle = struct { std::uintptr_t handle; };

		FunctionMarshaller();

		FunctionMarshaller(const FunctionMarshaller&) = delete;
		FunctionMarshaller& operator=(const FunctionMarshaller&) = delete;

		void execute();
		bool proxyAsync(ThreadHandle target, FuncType&& func);
		bool proxySync(ThreadHandle target, const FuncType& func);
		void setMainThread(ThreadHandle h)               { mainThread = h; }
		bool isMainThread(const ThreadHandle& t) const;

		static ThreadHandle currentThreadHandle();


	private:

		boost::lockfree::spsc_queue<FuncType*, boost::lockfree::capacity<1024>> queue;

		ThreadHandle mainThread;
	};
}