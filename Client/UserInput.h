#pragma once

#include "boost/shared_ptr.hpp"
#include "v8datamodel/DataModel.h"

#include <SDL3/SDL.h>

namespace RBX {

	class View;
	class InputObject;

	class UserInput
	{
	private:
		View* window;
		boost::shared_ptr<DataModel> dataModel;
		bool leftMouseButtonDown;
		bool middleMouseButtonDown;
		bool rightMouseButtonDown;
		boost::thread inputThread;

	public:
		UserInput(View* window, const boost::shared_ptr<DataModel>& dataModel);
		~UserInput();

		void sendEvent(const boost::shared_ptr<InputObject>& event) const;
		void processEvent(const SDL_Event& event) const;

		bool safeProcessEvent(const SDL_Event& event) const;
		void sendEventWithCircuitBreaker(const boost::shared_ptr<InputObject>& event) const;

		bool isLeftMouseButtonDown() const { return leftMouseButtonDown; }
		bool isMiddleMouseButtonDown() const { return middleMouseButtonDown; }
		bool isRightMouseButtonDown() const { return rightMouseButtonDown; }
	};

} // namespace RBX