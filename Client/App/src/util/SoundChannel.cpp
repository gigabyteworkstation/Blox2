/* Copyright 2003-2014 ROBLOX Corporation, All Rights Reserved */
/* OpenAL Soft Implementation */

#include "stdafx.h"
#include "util/SoundChannel.h"
#include "v8datamodel/ContentProvider.h"
#include "util/SoundService.h"
#include "v8datamodel/Workspace.h"
#include "v8datamodel/PartInstance.h"
#include "v8datamodel/GameSettings.h"
#include "v8datamodel/PlayerGui.h"
#include "network/Players.h"
#include "FastLog.h"
#include "rbx/RbxDbgInfo.h"

#define AL_DEFAULT_CHANNEL_PRIORITY 128
#define AL_LONG_SOUND_CHANNEL_PRIORITY (AL_DEFAULT_CHANNEL_PRIORITY - 16)

LOGGROUP(Sound)
DYNAMIC_LOGGROUP(SoundTiming)
DYNAMIC_LOGGROUP(SoundTrace)

FASTINTVARIABLE(MinMsecBetweenTimePosEventReplication, 100)
FASTINTVARIABLE(MinSecondLengthForLongSoundChannel, 5)
FASTSTRINGVARIABLE(AssetTypeHeaderForSounds, "")
DYNAMIC_FASTFLAGVARIABLE(SoundFailedToLoadContext, false)
DYNAMIC_FASTFLAGVARIABLE(MinMaxDistanceEnabled, false)
DYNAMIC_FASTFLAGVARIABLE(RollOffModeEnabled, false)

namespace RBX
{

namespace Reflection
{
template<>
EnumDesc<RBX::Soundscape::RollOffMode>::EnumDesc()
	:EnumDescriptor("RollOffMode")
{
	addPair(RBX::Soundscape::Inverse, "Inverse");
	addPair(RBX::Soundscape::Linear, "Linear");
}
template<>
RBX::Soundscape::RollOffMode& Variant::convert<RBX::Soundscape::RollOffMode>(void)
{
	return genericConvert<RBX::Soundscape::RollOffMode>();
}
} //namespace Reflection

template<>
bool StringConverter<RBX::Soundscape::RollOffMode>::convertToValue(const std::string& text, RBX::Soundscape::RollOffMode& value)
{
	return Reflection::EnumDesc<RBX::Soundscape::RollOffMode>::singleton().convertToValue(text.c_str(),value);
}
}

namespace RBX
{

void registerSound()
{
    Soundscape::SoundChannel::classDescriptor();
}

namespace Soundscape
{
REFLECTION_BEGIN();
static Reflection::PropDescriptor<SoundChannel, SoundId> sound_desc_SoundId("SoundId", category_Data, &SoundChannel::getSoundId, &SoundChannel::setSoundId);
static Reflection::PropDescriptor<SoundChannel, float> sound_desc_Volume("Volume", category_Data, &SoundChannel::getVolume, &SoundChannel::setVolume);
static Reflection::PropDescriptor<SoundChannel, float> sound_desc_Pitch("Pitch", category_Data, &SoundChannel::getPitch, &SoundChannel::setPitch);
static Reflection::PropDescriptor<SoundChannel, float> sound_desc_MinDistance("MinDistance", category_Data, &SoundChannel::getMinDistance, &SoundChannel::setMinDistance);
static Reflection::PropDescriptor<SoundChannel, float> sound_desc_MaxDistance("MaxDistance", category_Data, &SoundChannel::getMaxDistance, &SoundChannel::setMaxDistance);

static Reflection::PropDescriptor<SoundChannel, double> sound_desc_SoundLength("TimeLength", category_Data, &SoundChannel::getSoundLength, NULL, Reflection::PropertyDescriptor::UI);
static Reflection::PropDescriptor<SoundChannel, double> sound_desc_SoundPosition("TimePosition", category_Data, &SoundChannel::getSoundPosition, &SoundChannel::setSoundPositionLua, Reflection::PropertyDescriptor::UI);

static Reflection::PropDescriptor<SoundChannel, bool> sound_desc_Looped("Looped", category_Behavior, &SoundChannel::getLooped, &SoundChannel::setLooped);
Reflection::BoundProp< bool> SoundChannel::sound_desc_playOnRemove("PlayOnRemove", category_Behavior, &SoundChannel::playOnRemove);

static Reflection::BoundFuncDesc<SoundChannel, void()> sound_playFunction(&SoundChannel::play, "Play", Security::None);
static Reflection::BoundFuncDesc<SoundChannel, void()> sound_resumeFunction(&SoundChannel::resume, "Resume", Security::None);
static Reflection::BoundFuncDesc<SoundChannel, void()> sound_pauseFunction(&SoundChannel::pause, "Pause", Security::None);
static Reflection::BoundFuncDesc<SoundChannel, void()> sound_stopFunction(&SoundChannel::stop, "Stop", Security::None);

static Reflection::PropDescriptor<SoundChannel, bool> sound_desc_IsPlaying("IsPlaying", category_Data, &SoundChannel::isPlaying, NULL, Reflection::PropertyDescriptor::UI);
static Reflection::PropDescriptor<SoundChannel, bool> sound_desc_isPaused("IsPaused", category_Data, &SoundChannel::isPaused, NULL, Reflection::PropertyDescriptor::UI);

static Reflection::EventDesc<SoundChannel, void(std::string, int)> sound_loopedSignal(&SoundChannel::soundLoopedSignal, "DidLoop", "soundId", "numOfTimesLooped");
static Reflection::EventDesc<SoundChannel, void(std::string)> sound_pausedSignal(&SoundChannel::soundPausedSignal, "Paused", "soundId");
static Reflection::EventDesc<SoundChannel, void(std::string)> sound_playedSignal(&SoundChannel::soundPlayedSignal, "Played", "soundId");
static Reflection::EventDesc<SoundChannel, void(std::string)> sound_stoppedSignal(&SoundChannel::soundStoppedSignal, "Stopped", "soundId");
static Reflection::EventDesc<SoundChannel, void(std::string)> sound_endedSignal(&SoundChannel::soundEndedSignal, "Ended", "soundId");

static Reflection::PropDescriptor<SoundChannel, int> sound_desc_PlayCount("PlayCount", category_Data, &SoundChannel::getPlayCount, &SoundChannel::setPlayCount, Reflection::PropertyDescriptor::REPLICATE_ONLY);
static Reflection::RemoteEventDesc<SoundChannel, void(int)> event_timePositionUpdatedFromServer(&SoundChannel::timePositionUpdatedFromServerSignal, "TimePositionUpdated", "newPositionSeconds", Security::Roblox, Reflection::RemoteEventCommon::REPLICATE_ONLY, Reflection::RemoteEventCommon::BROADCAST);
static Reflection::RemoteEventDesc<SoundChannel, void(int)> event_timePositionUpdatedFromServerScript(&SoundChannel::timePositionUpdatedFromServerScriptSignal, "TimePositionUpdatedFromScript", "newPositionSeconds", Security::Roblox, Reflection::RemoteEventCommon::REPLICATE_ONLY, Reflection::RemoteEventCommon::BROADCAST);
static Reflection::RemoteEventDesc<SoundChannel, void(int)> event_soundResumedFromServer(&SoundChannel::soundResumedFromServerSignal, "SoundResumedFromServer", "currentTimePosition", Security::Roblox, Reflection::RemoteEventCommon::REPLICATE_ONLY, Reflection::RemoteEventCommon::BROADCAST);

// DEPRECATED
static Reflection::BoundFuncDesc<SoundChannel, void()> sound_stopFunctionDep(&SoundChannel::stop, "stop", Security::None, Reflection::Descriptor::Attributes::deprecated(sound_stopFunction));
static Reflection::BoundFuncDesc<SoundChannel, void()> sound_playFunctionDeprecated(&SoundChannel::play, "play", Security::None, Reflection::Descriptor::Attributes::deprecated(sound_playFunction));
static Reflection::BoundFuncDesc<SoundChannel, void()> sound_dep_pauseFunction(&SoundChannel::pause, "pause", Security::None, Reflection::Descriptor::Attributes::deprecated(sound_pauseFunction));
static Reflection::PropDescriptor<SoundChannel, bool> sound_desc_dep_IsPlaying("isPlaying", category_Data, &SoundChannel::isPlaying, NULL, Reflection::PropertyDescriptor::Attributes::deprecated(sound_desc_IsPlaying));
REFLECTION_END();

SoundChannel::SoundChannel()
	:looped(false)
	,is3D(false)
	,playOnRemove(false)
	,alSource(0)
	,part(NULL)
	,volume(0.5)
	,pitch(1)
	,minDistance(10)
	,maxDistance(100000)
	,rollOff(Inverse)
	,soundDisabled(false)
	,playCount(-1)
	,reqPlayCount(-1)
	,soundPositionSeconds(0)
	,invalidSource(true)
	,numOfTimesLooped(0)
	,lastSoundPositionMsec(0)
	,defaultFrequency(44100)
{
	this->setName("Sound");
}

SoundChannel::~SoundChannel()
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::~SoundChannel(%p, %p)", this, alSource);
    releaseSource();
	RBXASSERT(alSource == 0);
	RBXASSERT(!sound);
}

void SoundChannel::releaseSource()
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::releaseSource(%p, %p)", this, alSource);
	if (alSource)
	{
		alSourceStop(alSource);
		alSourcei(alSource, AL_BUFFER, 0);
		alDeleteSources(1, &alSource);
		alSource = 0;
	}
	if (sound)
	{
		sound->unacquire();
        sound.reset();
	}
}

bool SoundChannel::askSetParent(const Instance* instance) const
{
	return true;
}

void SoundChannel::updateListenState(const Time::Interval& timeSinceLastStep)
{
	if (alSource && !invalidSource)
	{
		update3D(alSource);
	}

	if (controlledByAndIsServer() && (timeSinceLastStep.msec() > 0))
	{
		double position = soundPositionSeconds;
		if (isPlaying() && !isPaused())
		{
			position += (timeSinceLastStep.seconds() * getPitch());
			double soundLength = getSoundLength();

			if (!getLooped() && (position > soundLength) && sound)
			{
				position = 0;
				DataModel::scoped_write_request request(RBX::DataModel::get(this));
				stop();
			}
			else
			{
				if (getLooped() && isPlaying() && (position > soundLength))
				{
					numOfTimesLooped++;
					DataModel::scoped_write_request request(RBX::DataModel::get(this));
					soundLoopedSignal(getSoundId().toString(), numOfTimesLooped);
				}

				position = fmod(position, (soundLength ? soundLength : 1));
				DataModel::scoped_write_request request(RBX::DataModel::get(this));
				setSoundPosition(position);
			}
		}
	}
	else if (!controlledByAndIsServer() && alSource && getLooped() && isPlaying())
	{
		ALfloat currentPosSec = 0;
		alGetSourcef(alSource, AL_SEC_OFFSET, &currentPosSec);
		unsigned currentPosMs = (unsigned)(currentPosSec * 1000.0f);

		if (currentPosMs < lastSoundPositionMsec)
		{
			numOfTimesLooped++;
			DataModel::scoped_write_request request(RBX::DataModel::get(this));
			soundLoopedSignal(getSoundId().toString(), numOfTimesLooped);
		}

		lastSoundPositionMsec = currentPosMs;
	}
}

void SoundChannel::onAncestorChanged(const AncestorChanged& event)
{
	FASTLOG3(DFLog::SoundTrace, "SoundChannel::onAncestorChanged(%p, %p), event.child = %p", this, event.newParent, event.child);
	Super::onAncestorChanged(event);

	if (event.child == this)
	{
		part = Instance::fastDynamicCast<PartInstance>(event.newParent);
	}

	if (playOnRemove && !getLooped())
	{
		const Instance* oldWorkspace = ServiceProvider::find<Workspace>(event.oldParent);
		const bool wasInWorkspace = oldWorkspace && (event.oldParent == oldWorkspace || event.oldParent->isDescendantOf(oldWorkspace));

		if (wasInWorkspace)
		{
			const Instance* newWorkspace = ServiceProvider::find<Workspace>(event.newParent);
			const bool isInWorkspace = newWorkspace && (event.newParent == newWorkspace || event.newParent->isDescendantOf(newWorkspace));
			if (!isInWorkspace)
			{
				FASTLOG1(DFLog::SoundTrace, "Play on remove with SoundChannel %p", this);
				RBXASSERT(oldWorkspace);
                loadSound(oldWorkspace, true);
			}
		}
	}
}

/* SoundChannel.cpp - Part 2: Core Methods */

void SoundChannel::serverUpdatedTimePositionFromScript(unsigned int timePosition)
{
	setSoundPosition(timePosition);
}

void SoundChannel::serverUpdatedTimePosition(unsigned int timePosition)
{
	serverUpdatedTimeConnection.disconnect();
	setSoundPosition(timePosition);
}

void SoundChannel::onServiceProvider(ServiceProvider* oldProvider, ServiceProvider* newProvider)
{
	FASTLOG5(DFLog::SoundTrace, "SoundChannel::onServiceProvider(%p, %p, %p, %d, %d)", this, oldProvider, newProvider, playCount, reqPlayCount);

	if (oldProvider)
	{
		if (getLooped())
		{
			FASTLOG1(DFLog::SoundTrace, "SoundChannel::onServiceProvider(%p) calling stop on looped sound.", this);
			stop();
		}

		releaseSource();
        SoundService* soundService = ServiceProvider::create<SoundService>(oldProvider);
        if (soundService)
        {
            soundService->unregisterSoundChannel(this);
        }

		serverUpdatedTimeConnection.disconnect();
		serverScriptUpdatedTimeConnection.disconnect();
		serverResumedSoundConnection.disconnect();
	}

	Super::onServiceProvider(oldProvider, newProvider);

	if (newProvider)
	{
		SoundService* soundService = ServiceProvider::create<SoundService>(newProvider);
        soundService->registerSoundChannel(this);
        part = Instance::fastDynamicCast<PartInstance>(this->getParent());
        FASTLOG2(DFLog::SoundTrace, "SoundChannel::onServiceProvider(%p) setting part to %p", this, part);

		if (soundService && soundService->enabled())
		{
			soundDisabled = false;
			FASTLOG2(DFLog::SoundTrace, "SoundChannel::onServiceProvider(%p), playCount < reqPlayCount = %d", this, playCount < reqPlayCount);
            loadSound(this, playCount < reqPlayCount);
            playCount = reqPlayCount;
		}

		lastTimePosReplication.reset();

		if (RBX::Network::Players::clientIsPresent(newProvider))
		{
			if (isHeardGlobally())
			{
				serverUpdatedTimeConnection = timePositionUpdatedFromServerSignal.connect(
					boost::bind(&SoundChannel::serverUpdatedTimePosition, this, _1));
			}

			serverScriptUpdatedTimeConnection = timePositionUpdatedFromServerScriptSignal.connect(
				boost::bind(&SoundChannel::serverUpdatedTimePositionFromScript, this, _1));
			serverResumedSoundConnection = soundResumedFromServerSignal.connect(
				boost::bind(&SoundChannel::resume, this));
		}
	}
}

namespace {
	void onSoundLoadedForSoundChannel(shared_ptr<SoundChannel> soundChannel, const SoundId &soundId,
		const Instance *context, bool shouldPlayOnLoad, AsyncHttpQueue::RequestResult result,
		shared_ptr<const std::string> item)
	{
		switch (result)
		{
		case AsyncHttpQueue::Failed:
			FASTLOGS(FLog::Sound, "onSoundLoaded Failed to load %s", soundId.c_str());
			if (DFFlag::SoundFailedToLoadContext && context && !soundId.isNull())
			{
				RBX::StandardOut::singleton()->printf(MESSAGE_ERROR, "Sound failed to load %s : %s",
					context->getFullName().c_str(), soundId.c_str());
			}
			break;
		case AsyncHttpQueue::Waiting:
			FASTLOGS(FLog::Sound, "onSoundLoaded Waiting for %s", soundId.c_str());
			break;
		case AsyncHttpQueue::Succeeded:
			FASTLOGS(FLog::Sound, "onSoundLoaded Succeeded in loading %s", soundId.c_str());
			if (soundChannel->getSoundId() == soundId)
			{
				soundChannel->onSoundLoaded(context, shouldPlayOnLoad);
			}
			break;
		}
	}
}

void SoundChannel::onSoundLoaded(const Instance *context, bool shouldPlayOnLoad)
{
	FASTLOG3(DFLog::SoundTrace, "SoundChannel::onSoundLoaded(%p, %p, %d)", this, context, shouldPlayOnLoad);

	is3D = part != NULL;

	SoundService* soundService = ServiceProvider::create<SoundService>(context);
	if (soundService)
	{
		sound = soundService->loadSound(getSoundId(), is3D);

		raisePropertyChanged(sound_desc_SoundLength);

		if (shouldPlayOnLoad)
		{
			playLocal(context);
		}
	}
}

bool SoundChannel::isPaused() const
{
    FASTLOG2(DFLog::SoundTrace, "SoundChannel::isPaused(%p, %p)", this, alSource);

	if (!alSource)
	{
        return playCount <= 0;
	}

	ALint state;
	alGetSourcei(alSource, AL_SOURCE_STATE, &state);
	bool paused = (state == AL_PAUSED);

	FASTLOG2(DFLog::SoundTrace, "Returning SoundChannel::isPaused(%p) = %d", this, paused);
	return paused;
}

bool SoundChannel::isPlaying() const
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::isPlaying(%p, %p)", this, alSource);

	if (!alSource)
	{
		if (RBX::Network::Players::clientIsPresent(this, false))
		{
			return false;
		}
		return playCount > 0;
	}

	ALint state;
	alGetSourcei(alSource, AL_SOURCE_STATE, &state);
	bool playing = (state == AL_PLAYING);

	FASTLOG2(DFLog::SoundTrace, "Returning SoundChannel::isPlaying(%p) = %d", this, playing);
	return playing;
}

bool SoundChannel::isSoundLoaded() const
{
	return sound != NULL && sound->id == getSoundId();
}

void SoundChannel::loadSound(const Instance *context, bool shouldPlayOnLoad)
{
	FASTLOG3(DFLog::SoundTrace, "SoundChannel::loadSound(%p, %p, %d)", this, context, shouldPlayOnLoad);

	if (!SoundService::soundDisabled && !soundDisabled && RBX::GameSettings::singleton().soundEnabled)
	{
		ContentProvider* contentProvider = ServiceProvider::create<ContentProvider>(context);
		FASTLOG2(DFLog::SoundTrace, "SoundChannel::loadSound(%p), contentProvider = %p", this, contentProvider);

		if (contentProvider)
		{
			if (!isSoundLoaded())
			{
				if (contentProvider->hasContent(getSoundId()))
				{
					FASTLOGS(FLog::Sound, "Loading cached soundId = %s", getSoundId().c_str());
					onSoundLoaded(context, shouldPlayOnLoad);
				}
				else
				{
					FASTLOGS(FLog::Sound, "Fetching soundId = %s", getSoundId().c_str());
					contentProvider->preloadContentWithCallback(soundId, ContentProvider::PRIORITY_SOUND,
						boost::bind(&onSoundLoadedForSoundChannel, shared_from(this), soundId, context, shouldPlayOnLoad, _1, shared_ptr<const std::string>()),
						AsyncHttpQueue::AsyncWrite,
						FString::AssetTypeHeaderForSounds
					);
				}
			}
			else
			{
				FASTLOGS(FLog::Sound, "Already loaded soundId = %s", getSoundId().c_str());
				onSoundLoaded(context, shouldPlayOnLoad);
			}
		}
	}
}

void SoundChannel::setSoundId(SoundId value)
{
	if (DFLog::SoundTrace)
	{
		std::stringstream ss;
		ss << reinterpret_cast<void*>(this) << ", " << value.toString() << ")";
		FASTLOGS(DFLog::SoundTrace, "SoundChannel::setSoundId(%s", ss.str().c_str());
	}

	if (value != soundId)
	{
		soundId = value;
        releaseSource();
        loadSound(this, false);
		raiseChanged(sound_desc_SoundId);
	}
}

const SoundId &SoundChannel::getSoundId() const
{
	return soundId;
}

float SoundChannel::getVolume() const
{
	return volume;
}

double SoundChannel::getSoundLength() const
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::getSoundLength(%p, %p)", this, alSource);

	if (!sound || !sound->tryLoad(this))
		return 0.0;

	const AudioInfo& info = sound->getAudioInfo();
	if (info.sampleRate == 0)
		return 0.0;

	return static_cast<double>(info.totalSamples) / static_cast<double>(info.sampleRate);
}

double SoundChannel::getSoundPosition() const
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::getSoundPosition(%p, %p)", this, alSource);
	double position = 0.0;

	if (controlledByAndIsServer())
	{
		position = soundPositionSeconds;
	}
	else if (alSource)
	{
		ALfloat sec = 0;
		alGetSourcef(alSource, AL_SEC_OFFSET, &sec);
		position = static_cast<double>(sec);
	}

	double soundLength = getSoundLength();
	position = fmod(position, (soundLength ? soundLength : 1));

	if (DFLog::SoundTiming)
	{
		std::stringstream ss;
		ss << reinterpret_cast<const void*>(this) << ", " << getSoundId().toString() << ") = " << position;
		FASTLOGS(DFLog::SoundTiming, "Returning SoundChannel::getSoundPosition(%s", ss.str().c_str());
	}

	return position;
}

void SoundChannel::setSoundPositionLua(double value)
{
	if (isHeardGlobally() && !RBX::Network::Players::serverIsPresent(this))
	{
		if (RBX::Network::Players::clientIsPresent(this))
		{
			throw std::runtime_error("Sound.TimePosition was set from local script while either in Workspace or SoundService. Only use a server script to set TimePosition when a sound is in these locations.");
			return;
		}
	}

	setSoundPosition(value, true);
}

void SoundChannel::setSoundPosition(double value, bool setFromLua)
{
	FASTLOG3(DFLog::SoundTrace, "SoundChannel::setSoundPosition(%p, %p, %d)", this, alSource, (int)value);

	if (alSource)
	{
		double oldPosition = getSoundPosition();
		double soundLength = getSoundLength();
		double newPosition = fmod(value, (soundLength ? soundLength : 1.0));

		if (oldPosition != newPosition)
		{
			FASTLOG1F(FLog::Sound, "Setting sound position on source to %f", newPosition);
			alSourcef(alSource, AL_SEC_OFFSET, static_cast<ALfloat>(newPosition));
		}
	}

	if (value != soundPositionSeconds)
	{
		soundPositionSeconds = value;
		raiseChanged(sound_desc_SoundPosition);

		if (controlledByAndIsServer() && (getSoundLength() >= FInt::MinSecondLengthForLongSoundChannel))
		{
			if (setFromLua)
			{
				event_timePositionUpdatedFromServerScript.fireAndReplicateEvent(this, soundPositionSeconds);
			}
			else if (lastTimePosReplication.delta().msec() > FInt::MinMsecBetweenTimePosEventReplication)
			{
				lastTimePosReplication.reset();
				event_timePositionUpdatedFromServer.fireAndReplicateEvent(this, soundPositionSeconds);
			}
		}
	}
}

/* SoundChannel.cpp - Part 3: Volume, Pitch, Distance, Play Control */

void SoundChannel::setVolume(float value)
{
	value = G3D::clamp(value, 0.0f, 1.0f);
	if (DFLog::SoundTrace)
	{
		std::stringstream ss;
		ss << reinterpret_cast<void*>(this) << ", " << value << ")";
		FASTLOGS(DFLog::SoundTrace, "SoundChannel::setVolume(%s", ss.str().c_str());
	}

	if (volume != value)
	{
		volume = value;

		if (alSource)
		{
			alSourcef(alSource, AL_GAIN, value);
		}

		raiseChanged(sound_desc_Volume);
	}
}

float SoundChannel::getPitch() const
{
	return pitch;
}

void SoundChannel::setPitch(float value)
{
	if (value < 0.0f)
		value = 0.0f;

	if (pitch != value)
	{
		pitch = value;

		if (alSource)
		{
			alSourcef(alSource, AL_PITCH, pitch);
		}

		raiseChanged(sound_desc_Pitch);
	}
}

float SoundChannel::getMinDistance() const
{
	if (!DFFlag::MinMaxDistanceEnabled)
		return 0;
	return minDistance;
}

void SoundChannel::setMinDistance(float value)
{
	if (value < 0.0f)
		value = 0.0f;

	if (minDistance != value)
	{
		minDistance = value;
		raiseChanged(sound_desc_MinDistance);
	}
}

float SoundChannel::getMaxDistance() const
{
	if (!DFFlag::MinMaxDistanceEnabled)
		return 0;
	return maxDistance;
}

void SoundChannel::setMaxDistance(float value)
{
	if (value < 0.0f)
		value = 0.0f;

	if (maxDistance != value)
	{
		maxDistance = value;
		raiseChanged(sound_desc_MaxDistance);
	}
}

void SoundChannel::setRollOffMode(Soundscape::RollOffMode value)
{
	if (!DFFlag::RollOffModeEnabled)
		return;

	if (rollOff != value)
	{
		rollOff = value;
	}
}

bool SoundChannel::getLooped() const
{
	return looped;
}

void SoundChannel::updateLooped()
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::updateLooped(%p, %p)", this, alSource);
	if (alSource)
	{
		alSourcei(alSource, AL_LOOPING, getLooped() ? AL_TRUE : AL_FALSE);
	}
}

void SoundChannel::setLooped(bool value)
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::setLooped(%p, %d)", this, value);
	if (looped != value)
	{
		looped = value;
		updateLooped();
		raiseChanged(sound_desc_Looped);
	}
}

void SoundChannel::setPlayCount(int value)
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::setPlayCount(%p, %d)", this, value);

	switch (value)
	{
	case -1:
		if (isHeardGlobally() && RBX::Network::Players::clientIsPresent(this))
		{
			soundPositionSeconds = 0;
		}
		stop();
		break;
	case 0:
		if (isHeardGlobally() && RBX::Network::Players::clientIsPresent(this))
		{
			soundPositionSeconds = getSoundPosition();
		}
		pause();
		break;
	default:
		if (value > reqPlayCount)
		{
			reqPlayCount = playCount = value;
			this->raiseChanged(sound_desc_PlayCount);

			SoundService *soundService = ServiceProvider::create<SoundService>(this);
			if (!soundService)
			{
				--playCount;
            }
            else
            {
                FASTLOG3(DFLog::SoundTrace, "SoundChannel(%p) soundService = %p, enabled = %d",
					this, soundService, soundService->enabled());
            }

			loadSound(this, true);
		}
		break;
	}
}

void SoundChannel::update3D(ALuint source)
{
	if (is3D && part)
	{
		if (DFFlag::MinMaxDistanceEnabled)
		{
			alSourcef(source, AL_REFERENCE_DISTANCE, minDistance);
			alSourcef(source, AL_MAX_DISTANCE, maxDistance);
		}

		if (DFFlag::RollOffModeEnabled)
		{
			if (rollOff == Inverse)
			{
				alSourcei(source, AL_DISTANCE_MODEL, AL_INVERSE_DISTANCE);
			}
			else if (rollOff == Linear)
			{
				alSourcei(source, AL_DISTANCE_MODEL, AL_LINEAR_DISTANCE);
			}
		}

		Vector3 pos = part->getCoordinateFrame().translation;
		alSource3f(source, AL_POSITION, pos.x, pos.y, pos.z);

		Vector3 vel = part->getLinearVelocity();
		alSource3f(source, AL_VELOCITY, vel.x, vel.y, vel.z);
	}
}

void SoundChannel::soundEnded(weak_ptr<SoundChannel> channelWeak, std::string soundId)
{
	if (shared_ptr<SoundChannel> channel = channelWeak.lock())
	{
		channel->soundEndedSignal(soundId);
	}
}

void SoundChannel::playSound(bool isResuming)
{
	FASTLOG1(DFLog::SoundTrace, "SoundChannel::playSound(%p)", this);
	playSound(this, isResuming);
}

bool SoundChannel::isHeardGlobally() const
{
	FASTLOG1(DFLog::SoundTrace, "SoundChannel::isHeardGlobally(%p)", this);

	if (Workspace* workspace = RBX::ServiceProvider::find<Workspace>(this))
	{
		return isDescendantOf(workspace);
	}

	return false;
}

bool SoundChannel::isHeardLocally(const Instance* context) const
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::isHeardLocally(%p, %p)", this, context);
	const Network::Player* player = Network::Players::findConstLocalPlayer(context);

	if (context == this)
	{
		context = context->getParent();
	}

	const Instance* parent = context;
	while (parent)
	{
		if (Instance::fastDynamicCast<const SoundService>(parent))
			return true;

		if (Instance::fastDynamicCast<const Workspace>(parent))
			return true;

		if (Instance::fastDynamicCast<const CoreGuiService>(parent))
			return true;

		if (parent == player)
			return true;

		parent = parent->getParent();
	}

	return false;
}

void SoundChannel::playSound(const Instance* context, bool isResuming)
{
	FASTLOG4(DFLog::SoundTrace, "SoundChannel::playSound(%p, %p, %p, %d)", this, context, alSource, soundDisabled);

	if (soundDisabled)
	{
		FASTLOG(DFLog::SoundTrace, "Sound service is currently disabled.");
		return;
	}

	try
	{
		SoundService* soundService = ServiceProvider::create<SoundService>(context);

		if (!isHeardLocally(context))
		{
			FASTLOG2(DFLog::SoundTrace, "Context %p is not heard locally for %p.", context, this);
			return;
		}

		if (alSource && getLooped() && isPlaying())
		{
			update3D(alSource);
			FASTLOG1(FLog::Sound, "Playing a looped sound on %p.", this);
			alSourcePlay(alSource);
			return;
		}

		if (!soundService)
		{
			FASTLOG1(DFLog::SoundTrace, "SoundChannel::playSound(%p) soundService not found", this);
			return;
		}

		if (!soundService->enabled())
		{
			FASTLOG(FLog::Sound, "Sound service is not enabled.");
			soundDisabled = true;
			return;
		}

		RBXASSERT(sound);
		if (!sound)
			return;

		if (alSource)
		{
			update3D(alSource);

			if (isResuming)
			{
				alSourcePlay(alSource);
				return;
			}
			else
			{
				alSourcef(alSource, AL_SEC_OFFSET, 0);
				setSoundPosition(0);
				alSourcePlay(alSource);
				return;
			}
		}

		// Create new source
		sound = soundService->loadSound(getSoundId(), is3D);
		sound->acquire();

		if (!sound->tryLoad(context))
		{
			FASTLOGS(FLog::Sound, "SoundId %s return no data.", getSoundId().c_str());
			return;
		}

		if (FLog::Sound)
		{
			std::stringstream ss;
			ss << reinterpret_cast<void*>(this) << " playing soundId " << getSoundId().toString() << ", is3D = " << is3D;
			FASTLOGS(FLog::Sound, "SoundChannel %s", ss.str().c_str());
		}

		alGenSources(1, &alSource);
		if (alGetError() != AL_NO_ERROR || !alSource)
		{
			FASTLOGS(FLog::Sound, "Failed to create source for soundId = %s", getSoundId().c_str());
			return;
		}

		FASTLOG2(DFLog::SoundTrace, "SoundChannel %p has new alSource %p", this, alSource);
		invalidSource = false;

		alSourcei(alSource, AL_BUFFER, sound->getBuffer());

		updateLooped();

		const AudioInfo& info = sound->getAudioInfo();
		defaultFrequency = info.sampleRate;

		if (pitch != 1)
		{
			alSourcef(alSource, AL_PITCH, pitch);
		}

		alSourcef(alSource, AL_GAIN, volume);
		setSoundPosition(soundPositionSeconds);
		update3D(alSource);

		alSourcePlay(alSource);
	}
	catch (RBX::base_exception& e)
	{
		StandardOut::singleton()->print(MESSAGE_ERROR, e);
	}
}

void SoundChannel::playLocal(const Instance *context)
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::playLocal(%p, %p)", this, context);
	playSound(context);
}

void SoundChannel::playLocal()
{
	playLocal(this);
}

void SoundChannel::resume()
{
	if (isPaused())
	{
		playSound(true);
		playCount = reqPlayCount = std::max(reqPlayCount + 1, 1);
		if (controlledByAndIsServer())
		{
			event_soundResumedFromServer.fireAndReplicateEvent(this, getSoundPosition());
		}
	}
}

void SoundChannel::play()
{
	FASTLOG1(DFLog::SoundTrace, "SoundChannel::play(%p)", this);
    loadSound(this, true);
	playCount = reqPlayCount = std::max(reqPlayCount + 1, 1);
	this->raiseChanged(sound_desc_PlayCount);
	soundPlayedSignal(getSoundId().toString());
}

void SoundChannel::pauseLocal()
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::pauseLocal(%p, %p)", this, alSource);
	if (alSource)
	{
		ALint state;
		alGetSourcei(alSource, AL_SOURCE_STATE, &state);

		if (state == AL_PLAYING)
		{
			soundPausedSignal(getSoundId().toString());
		}

		alSourcePause(alSource);
	}
}

void SoundChannel::pause()
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::pause(%p, %p)", this, alSource);
	pauseLocal();

	if (0 != reqPlayCount)
	{
		playCount = reqPlayCount = 0;
		this->raiseChanged(sound_desc_PlayCount);
	}
}

bool SoundChannel::controlledByAndIsServer() const
{
	return SoundService::soundDisabled && RBX::Network::Players::serverIsPresent(this) && isHeardGlobally();
}

void SoundChannel::stop()
{
	FASTLOG2(DFLog::SoundTrace, "SoundChannel::stop(%p, %p)", this, alSource);

	if (alSource)
	{
		ALint state;
		alGetSourcei(alSource, AL_SOURCE_STATE, &state);

		if (state == AL_PLAYING)
		{
			soundStoppedSignal(getSoundId().toString());
		}

		alSourceStop(alSource);
		alSourcei(alSource, AL_BUFFER, 0);
		alDeleteSources(1, &alSource);
		alSource = 0;

		numOfTimesLooped = 0;
	}

	setSoundPosition(0);

	if (-1 != reqPlayCount)
	{
		playCount = reqPlayCount = -1;
		this->raiseChanged(sound_desc_PlayCount);
	}
}

} // namespace Soundscape
} // namespace RBX

// Randomized Locations for hackflags
namespace RBX
{
    namespace Security
    {
        unsigned int hackFlag2 = 0;
    };
};