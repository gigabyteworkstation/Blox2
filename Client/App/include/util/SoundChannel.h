/* Copyright 2003-2014 ROBLOX Corporation, All Rights Reserved */
/* OpenAL Soft Implementation */

#pragma once

#include "v8tree/Instance.h"
#include "reflection/Event.h"
#include "util/Sound.h"
#include "util/RunStateOwner.h"

#include <AL/al.h>
#include <AL/alc.h>

namespace RBX {

	class PartInstance;
	extern void registerSound();

	namespace Soundscape
	{
		enum RollOffMode
		{
			Inverse = 0,
			Linear,
		};

		extern const char* const sSoundChannel;

		class SoundChannel
			: public DescribedCreatable<SoundChannel, Instance, sSoundChannel>
			, public Diagnostics::Countable<SoundChannel>
		{
		private:
			typedef DescribedCreatable<SoundChannel, Instance, sSoundChannel> Super;
			shared_ptr<Sound> sound;
			ALuint alSource;

			RBX::Timer<RBX::Time::Fast> lastTimePosReplication;

			SoundId soundId;
			float volume;
			float pitch;
			float minDistance;
			float maxDistance;
			RollOffMode rollOff;
			float defaultFrequency;

			double soundPositionSeconds;
			int numOfTimesLooped;
			unsigned lastSoundPositionMsec;

			bool playOnRemove;
			bool is3D : 1;
			bool looped : 1;
			bool soundDisabled : 1;
			int playCount;
			int reqPlayCount;
			mutable bool invalidSource : 1;

			PartInstance* part;

			rbx::signals::scoped_connection serverUpdatedTimeConnection;
			rbx::signals::scoped_connection serverScriptUpdatedTimeConnection;
			rbx::signals::scoped_connection serverResumedSoundConnection;

			bool isHeardLocally(const Instance* context) const;
			bool isHeardGlobally() const;

			void updateLooped();
			void update3D(ALuint source);
			void playLocal(const Instance *context);
			void playSound(bool isResuming = false);
			void playSound(const Instance* context, bool isResuming = false);
			void releaseSource();
			void loadSound(const Instance *context, bool shouldPlayOnLoad);

			void serverUpdatedTimePositionFromScript(unsigned int timePosition);
			void serverUpdatedTimePosition(unsigned int timePosition);

			bool controlledByAndIsServer() const;

		protected:
			/*override*/ bool askSetParent(const Instance* instance) const;
			/*override*/ void onAncestorChanged(const AncestorChanged& event);
			/*override*/ void onServiceProvider(ServiceProvider* oldProvider, ServiceProvider* newProvider);

		public:
			rbx::signal<void(std::string soundId, int)> soundLoopedSignal;
			rbx::signal<void(std::string soundId)> soundPausedSignal;
			rbx::signal<void(std::string soundId)> soundStoppedSignal;
			rbx::signal<void(std::string soundId)> soundPlayedSignal;
			rbx::signal<void(std::string soundId)> soundEndedSignal;

			rbx::remote_signal<void(int)> timePositionUpdatedFromServerSignal;
			rbx::remote_signal<void(int)> timePositionUpdatedFromServerScriptSignal;
			rbx::remote_signal<void(int)> soundResumedFromServerSignal;

			SoundChannel();
			~SoundChannel();

			static Reflection::BoundProp<bool> sound_desc_playOnRemove;

			ALuint getALSource() const { return alSource; }

			void setSoundId(SoundId value);
			const SoundId &getSoundId() const;

			float getVolume() const;
			void setVolume(float value);

			float getPitch() const;
			void setPitch(float value);

			float getMinDistance() const;
			void setMinDistance(float value);
			float getMaxDistance() const;
			void setMaxDistance(float value);

			RollOffMode getRollOffMode() const { return rollOff; }
			void setRollOffMode(Soundscape::RollOffMode value);

			bool getLooped() const;
			void setLooped(bool value);

			int getPlayCount() const { return playCount; }
			void setPlayCount(int value);

			void resume();
			void play();
			void pause();
			void stop();

			void playLocal();
			void pauseLocal();

			bool isPlaying() const;
			bool isPaused() const;
			bool isSoundLoaded() const;

			double getSoundLength() const;

			void setSoundPosition(double position, bool setFromLua = false);
			void setSoundPositionLua(double position);
			double getSoundPosition() const;

			bool getHasPlayed() const;
			void setHasPlayed(bool value);

			void updateListenState(const Time::Interval& timeSinceLastStep);

			static void soundEnded(weak_ptr<SoundChannel> channelWeak, std::string soundId);
			void onSoundLoaded(const Instance *context, bool shouldPlayOnLoad);
		};

	} // namespace Soundscape
} // namespace RBX