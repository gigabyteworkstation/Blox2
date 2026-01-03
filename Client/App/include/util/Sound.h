/* Copyright 2003-2014 ROBLOX Corporation, All Rights Reserved */
/* OpenAL Soft Implementation */

#pragma once

#include "v8tree/Instance.h"
#include "reflection/Event.h"

#include <AL/al.h>
#include <AL/alc.h>

namespace RBX
{
	namespace Soundscape
	{
		// A wrapper of contentId we expose to lua as a type
		class SoundId : public ContentId
		{
		public:
			SoundId(const ContentId& id):ContentId(id) {}
			SoundId(const char* id):ContentId(id) {}
			SoundId(const std::string& id):ContentId(id) {}
			SoundId() {}
		};

		// Audio format info
		struct AudioInfo
		{
			ALenum format;
			ALsizei sampleRate;
			size_t totalSamples;
			size_t channels;

			AudioInfo() : format(AL_FORMAT_MONO16), sampleRate(44100), totalSamples(0), channels(1) {}
		};

		// OpenAL wrapper for sound data
		class Sound : boost::noncopyable
		{
			ALuint alBuffer;
			int refCount;
			bool isStreaming;
			AudioInfo audioInfo;

		public:
			SoundId const id;
			bool const is3D;

			Sound(SoundId id, bool is3D);
			~Sound();

			ALuint getBuffer() const { return alBuffer; }
			bool tryLoad(const RBX::Instance* context);
			void release();

			bool isReferenced() const { return refCount > 0; }
			void acquire() { ++refCount; }
			void unacquire() { refCount = std::max(0, refCount - 1); }

			bool getIsStreaming() const { return isStreaming; }
			const AudioInfo& getAudioInfo() const { return audioInfo; }

		private:
			bool loadFromFile(const std::string& fileName);
			bool loadFromMemory(const char* data, size_t dataSize);
		};

	} // namespace Soundscape
} // namespace RBX