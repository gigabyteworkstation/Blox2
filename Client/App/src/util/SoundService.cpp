/* Copyright 2003-2014 ROBLOX Corporation, All Rights Reserved */
/* OpenAL Soft Implementation */

#include "stdafx.h"
#include "util/SoundService.h"
#include "util/SoundChannel.h"
#include "v8datamodel/ContentProvider.h"
#include "v8datamodel/DataModel.h"
#include "v8datamodel/Workspace.h"
#include "v8datamodel/PartInstance.h"
#include "v8datamodel/Camera.h"
#include "util/standardout.h"
#include "v8datamodel/GameSettings.h"
#include "v8datamodel/DebugSettings.h"
#include "v8datamodel/PlayerGui.h"
#include "v8datamodel/GameBasicSettings.h"
#include "network/Players.h"
#include "FastLog.h"
#include "rbx/RbxDbgInfo.h"

FASTINTVARIABLE(OpenALMaxSources, 100);

using namespace RBX;
using namespace RBX::Soundscape;

LOGVARIABLE(Sound, 0)
DYNAMIC_LOGVARIABLE(SoundTiming, 0)
DYNAMIC_LOGVARIABLE(SoundTrace, 0)

namespace RBX
{
namespace Soundscape
{
const char* const sSoundService = "SoundService";
const char* const sSoundChannel = "Sound";

bool SoundService::soundDisabled = false;

} // namespace Soundscape

namespace Reflection
{
template<>
EnumDesc<ReverbType>::EnumDesc()
	:EnumDescriptor("ReverbType")
{
	addPair(NoReverb, "NoReverb");
	addPair(GenericReverb, "GenericReverb");
	addPair(PaddedCell, "PaddedCell");
	addPair(Room, "Room");
	addPair(Bathroom, "Bathroom");
	addPair(LivingRoom, "LivingRoom");
	addPair(StoneRoom, "StoneRoom");
	addPair(Auditorium, "Auditorium");
	addPair(ConcertHall, "ConcertHall");
	addPair(Cave, "Cave");
	addPair(Arena, "Arena");
	addPair(Hangar, "Hangar");
	addPair(CarpettedHallway, "CarpettedHallway");
	addPair(Hallway, "Hallway");
	addPair(StoneCorridor, "StoneCorridor");
	addPair(Alley, "Alley");
	addPair(Forest, "Forest");
	addPair(City, "City");
	addPair(Mountains, "Mountains");
	addPair(Quarry, "Quarry");
	addPair(Plain, "Plain");
	addPair(ParkingLot, "ParkingLot");
	addPair(SewerPipe, "SewerPipe");
	addPair(UnderWater, "UnderWater");
}

template<>
EnumDesc<ListenerType>::EnumDesc()
	:EnumDescriptor("ListenerType")
{
	addPair(CameraListener, "Camera");
	addPair(CFrame, "CFrame");
	addPair(ObjectPosition, "ObjectPosition");
	addPair(ObjectCFrame, "ObjectCFrame");
}

template<>
RBX::Soundscape::ListenerType& Variant::convert<RBX::Soundscape::ListenerType>(void)
{
	return genericConvert<RBX::Soundscape::ListenerType>();
}
} //namespace Reflection

template<>
bool StringConverter<RBX::Soundscape::ListenerType>::convertToValue(const std::string& text, RBX::Soundscape::ListenerType& value)
{
	return Reflection::EnumDesc<RBX::Soundscape::ListenerType>::singleton().convertToValue(text.c_str(),value);
}
} //namespace RBX

static const Time::Interval gcTime(5);
static const float decay = 0.7f;

Reflection::BoundProp<float> SoundService::prop_dopplerscale("DopplerScale", category_Data, &SoundService::dopplerscale, &SoundService::on3DSettingChanged);
Reflection::BoundProp<float> SoundService::prop_distancefactor("DistanceFactor", category_Data, &SoundService::distancefactor, &SoundService::on3DSettingChanged);
Reflection::BoundProp<float> SoundService::prop_rolloffscale("RolloffScale", category_Data, &SoundService::rolloffscale, &SoundService::on3DSettingChanged);
Reflection::EnumPropDescriptor<SoundService, ReverbType> SoundService::prop_AmbientReverb("AmbientReverb", category_Data, &SoundService::getAmbientReverb, &SoundService::setAmbientReverb);
Reflection::BoundFuncDesc<SoundService, void(SoundType)> func_playSound(&SoundService::playSound, "PlayStockSound", "sound", Security::RobloxScript);
Reflection::BoundFuncDesc<SoundService, void(ListenerType, shared_ptr<const RBX::Reflection::Tuple>)> func_setListener(&SoundService::setListener, "SetListener", "listenerType", "listener", Security::None);
Reflection::BoundFuncDesc<SoundService, shared_ptr<const RBX::Reflection::Tuple>()> func_getListener(&SoundService::getListener, "GetListener", Security::None);

SoundService::SoundService()
	:alDevice(NULL)
	,alContext(NULL)
	,dopplerscale(1.0f)
	,distancefactor(10.0f)
	,rolloffscale(1.0f)
	,ambientReverb(NoReverb)
	,currentListenerType(CameraListener)
    ,masterChannelFadeTimeMsec(0)
	,masterChannelFadeStatus(FADE_STATUS_NONE)
	,initialized(false)
    ,muted(false)
	,masterVolume(1.0f)
	,efxSupported(false)
	,efxSlot(0)
	,efxEffect(0)
{
	setName(sSoundService);
}

void SoundService::openAL()
{
	FASTLOG1(DFLog::SoundTrace, "SoundService::openAL(%p)", this);

	if (!soundDisabled && RBX::GameSettings::singleton().soundEnabled)
	{
		try
        {
            FASTLOG(FLog::Sound, "Opening OpenAL...");

			// Open default device
			alDevice = alcOpenDevice(NULL);
			if (!alDevice)
			{
				throw std::runtime_error("Failed to open OpenAL device");
			}

			// Get device name
			const ALCchar* deviceName = NULL;
			if (alcIsExtensionPresent(alDevice, "ALC_ENUMERATE_ALL_EXT"))
			{
				deviceName = alcGetString(alDevice, ALC_ALL_DEVICES_SPECIFIER);
			}
			else
			{
				deviceName = alcGetString(alDevice, ALC_DEVICE_SPECIFIER);
			}

			if (deviceName)
			{
				strncpy(RBX::RbxDbgInfo::s_instance.AudioDeviceName, deviceName, DBG_STRING_MAX);
			}

			// Create context
			alContext = alcCreateContext(alDevice, NULL);
			if (!alContext)
			{
				alcCloseDevice(alDevice);
				alDevice = NULL;
				throw std::runtime_error("Failed to create OpenAL context");
			}

			alcMakeContextCurrent(alContext);

			// Check for EFX support
			ALCboolean efxExtensionPresent = alcIsExtensionPresent(alDevice, "ALC_EXT_EFX");
			efxSupported = (efxExtensionPresent != ALC_FALSE);
			if (efxSupported)
			{
				FASTLOG(FLog::Sound, "EFX extension supported");

				// Create effect slot and effect for reverb
				LPALGENEFFECTS alGenEffects = reinterpret_cast<LPALGENEFFECTS>(alGetProcAddress("alGenEffects"));
				LPALGENAUXILIARYEFFECTSLOTS alGenAuxiliaryEffectSlots = reinterpret_cast<LPALGENAUXILIARYEFFECTSLOTS>(
					alGetProcAddress("alGenAuxiliaryEffectSlots"));


				if (alGenEffects && alGenAuxiliaryEffectSlots)
				{
					alGenAuxiliaryEffectSlots(1, &efxSlot);
					alGenEffects(1, &efxEffect);
				}
			}

			// Set distance model
			alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);

			// Set listener properties
			alListener3f(AL_POSITION, 0, 0, 0);
			alListener3f(AL_VELOCITY, 0, 0, 0);
			ALfloat listenerOri[] = { 0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f };
			alListenerfv(AL_ORIENTATION, listenerOri);

			masterVolume = RBX::GameBasicSettings::singleton().getMasterVolume();
			alListenerf(AL_GAIN, masterVolume);

			// Listen for master volume changes
			gameSettingsChangedConnection = RBX::GameBasicSettings::singleton().propertyChangedSignal.connect(
				boost::bind(&SoundService::gameSettingsChanged, this, _1));

			update3DSettings();
			if (ambientReverb != NoReverb)
				updateAmbientReverb();

			initialized = true;

			FASTLOG(FLog::Sound, "OpenAL initialization complete!");
		}
		catch (const RBX::base_exception& e)
		{
			initialized = false;
			StandardOut::singleton()->printf(MESSAGE_ERROR, "OpenAL initialization failed: %s", e.what());

			if (alContext)
			{
				alcMakeContextCurrent(NULL);
				alcDestroyContext(alContext);
				alContext = NULL;
			}

			if (alDevice)
			{
				alcCloseDevice(alDevice);
				alDevice = NULL;
			}
		}
	}
}

SoundService::~SoundService()
{
	RBXASSERT(stockSounds.size() == 0);
	RBXASSERT(loadedSounds.size() == 0);
	RBXASSERT(loaded3DSounds.size() == 0);
	RBXASSERT(!alDevice);
	RBXASSERT(!soundJob);
}

static void releaseSound(const std::pair<SoundId, boost::shared_ptr<Sound> >& p)
{
	FASTLOGS(DFLog::SoundTrace, "releaseSound(%s)", p.first.c_str());
	p.second->release();
}

void SoundService::closeAL()
{
	FASTLOG1(DFLog::SoundTrace, "SoundService::closeAL(%p)", this);
	FASTLOG(FLog::Sound, "Closing OpenAL.");

	gameSettingsChangedConnection.disconnect();

	stockSounds.clear();
	this->removeAllChildren();

	std::for_each(loadedSounds.begin(), loadedSounds.end(), releaseSound);
	std::for_each(loaded3DSounds.begin(), loaded3DSounds.end(), releaseSound);

	loadedSounds.clear();
	loaded3DSounds.clear();

	// Clean up EFX
	if (efxSupported && efxEffect)
	{
		LPALDELETEEFFECTS alDeleteEffects = reinterpret_cast<LPALDELETEEFFECTS>(alGetProcAddress("alDeleteEffects"));
		LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots = reinterpret_cast<LPALDELETEAUXILIARYEFFECTSLOTS>(
			alGetProcAddress("alDeleteAuxiliaryEffectSlots"));
		if (alDeleteEffects && alDeleteAuxiliaryEffectSlots)
		{
			alDeleteEffects(1, &efxEffect);
			alDeleteAuxiliaryEffectSlots(1, &efxSlot);
		}
		efxEffect = 0;
		efxSlot = 0;
	}

	if (alContext)
	{
		alcMakeContextCurrent(NULL);
		alcDestroyContext(alContext);
		alContext = NULL;
	}

	if (alDevice)
	{
		alcCloseDevice(alDevice);
		alDevice = NULL;
	}

	initialized = false;

	FASTLOG(FLog::Sound, "OpenAL Closed.");
}

/* SoundService.cpp - Part 2: Reverb, Listener, Volume Control */

// Reverb presets mapped from FMOD to EFX
static struct ReverbPreset
{
	float density;
	float diffusion;
	float gain;
	float gainHF;
	float decayTime;
	float decayHFRatio;
	float reflectionsGain;
	float reflectionsDelay;
	float lateReverbGain;
	float lateReverbDelay;
	float roomRolloffFactor;
} reverbPresets[UnderWater + 1] = {
	// NoReverb
	{0.0f, 0.0f, 0.32f, 0.89f, 0.1f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
	// GenericReverb
	{1.0f, 1.0f, 0.32f, 0.89f, 1.49f, 0.83f, 0.05f, 0.007f, 1.26f, 0.011f, 0.0f},
	// PaddedCell
	{0.17f, 1.0f, 0.32f, 0.10f, 0.17f, 0.10f, 0.25f, 0.001f, 1.27f, 0.002f, 0.0f},
	// Room
	{0.43f, 1.0f, 0.32f, 0.59f, 0.40f, 0.83f, 0.15f, 0.002f, 1.06f, 0.003f, 0.0f},
	// Bathroom
	{0.17f, 1.0f, 0.32f, 0.25f, 1.49f, 0.54f, 0.65f, 0.007f, 3.27f, 0.011f, 0.0f},
	// LivingRoom
	{0.98f, 1.0f, 0.32f, 0.00f, 0.50f, 0.10f, 0.20f, 0.003f, 0.28f, 0.004f, 0.0f},
	// StoneRoom
	{1.0f, 1.0f, 0.32f, 0.71f, 2.31f, 0.64f, 0.44f, 0.012f, 1.10f, 0.017f, 0.0f},
	// Auditorium
	{1.0f, 1.0f, 0.32f, 0.58f, 4.32f, 0.59f, 0.40f, 0.020f, 0.72f, 0.030f, 0.0f},
	// ConcertHall
	{1.0f, 1.0f, 0.32f, 0.56f, 3.92f, 0.70f, 0.24f, 0.020f, 1.00f, 0.029f, 0.0f},
	// Cave
	{1.0f, 1.0f, 0.32f, 1.0f, 2.91f, 1.30f, 0.50f, 0.015f, 1.25f, 0.022f, 0.0f},
	// Arena
	{1.0f, 1.0f, 0.32f, 0.45f, 7.24f, 0.33f, 0.26f, 0.020f, 1.02f, 0.030f, 0.0f},
	// Hangar
	{1.0f, 1.0f, 0.32f, 0.32f, 10.05f, 0.23f, 0.50f, 0.020f, 1.26f, 0.030f, 0.0f},
	// CarpettedHallway
	{0.43f, 1.0f, 0.32f, 0.01f, 0.30f, 0.10f, 0.12f, 0.002f, 0.14f, 0.030f, 0.0f},
	// Hallway
	{0.36f, 1.0f, 0.32f, 0.71f, 1.49f, 0.59f, 0.25f, 0.007f, 1.66f, 0.011f, 0.0f},
	// StoneCorridor
	{1.0f, 1.0f, 0.32f, 0.76f, 2.70f, 0.79f, 0.25f, 0.013f, 1.58f, 0.020f, 0.0f},
	// Alley
	{1.0f, 0.30f, 0.32f, 0.73f, 1.49f, 0.86f, 0.25f, 0.007f, 1.27f, 0.011f, 0.0f},
	// Forest
	{1.0f, 0.30f, 0.32f, 0.02f, 1.49f, 0.54f, 0.05f, 0.162f, 0.90f, 0.088f, 0.0f},
	// City
	{1.0f, 0.50f, 0.32f, 0.40f, 1.49f, 0.67f, 0.07f, 0.007f, 1.72f, 0.011f, 0.0f},
	// Mountains
	{1.0f, 0.27f, 0.32f, 0.06f, 1.49f, 0.21f, 0.04f, 0.300f, 1.91f, 0.100f, 0.0f},
	// Quarry
	{1.0f, 1.0f, 0.32f, 0.32f, 1.49f, 0.83f, 0.00f, 0.061f, 1.78f, 0.025f, 0.0f},
	// Plain
	{1.0f, 0.21f, 0.32f, 0.10f, 1.49f, 0.50f, 0.06f, 0.179f, 0.12f, 0.100f, 0.0f},
	// ParkingLot
	{1.0f, 1.0f, 0.32f, 1.0f, 1.65f, 1.50f, 0.21f, 0.008f, 0.28f, 0.012f, 0.0f},
	// SewerPipe
	{0.31f, 0.80f, 0.32f, 0.32f, 2.81f, 0.14f, 1.64f, 0.014f, 1.66f, 0.021f, 0.0f},
	// UnderWater
	{0.36f, 1.0f, 0.32f, 0.01f, 1.49f, 0.10f, 0.60f, 0.007f, 2.84f, 0.011f, 0.0f}
};

void SoundService::updateAmbientReverb()
{
	FASTLOG1(DFLog::SoundTrace, "SoundService::updateAmbientReverb(%p)", this);

	if (!initialized || !efxSupported || !efxEffect)
		return;

	LPALEFFECTI alEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
	LPALEFFECTF alEffectf = (LPALEFFECTF)alGetProcAddress("alEffectf");
	LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");

	if (!alEffecti || !alEffectf || !alAuxiliaryEffectSloti)
		return;

	ReverbPreset& preset = reverbPresets[ambientReverb];

	alEffecti(efxEffect, AL_EFFECT_TYPE, AL_EFFECT_REVERB);
	alEffectf(efxEffect, AL_REVERB_DENSITY, preset.density);
	alEffectf(efxEffect, AL_REVERB_DIFFUSION, preset.diffusion);
	alEffectf(efxEffect, AL_REVERB_GAIN, preset.gain);
	alEffectf(efxEffect, AL_REVERB_GAINHF, preset.gainHF);
	alEffectf(efxEffect, AL_REVERB_DECAY_TIME, preset.decayTime);
	alEffectf(efxEffect, AL_REVERB_DECAY_HFRATIO, preset.decayHFRatio);
	alEffectf(efxEffect, AL_REVERB_REFLECTIONS_GAIN, preset.reflectionsGain);
	alEffectf(efxEffect, AL_REVERB_REFLECTIONS_DELAY, preset.reflectionsDelay);
	alEffectf(efxEffect, AL_REVERB_LATE_REVERB_GAIN, preset.lateReverbGain);
	alEffectf(efxEffect, AL_REVERB_LATE_REVERB_DELAY, preset.lateReverbDelay);
	alEffectf(efxEffect, AL_REVERB_ROOM_ROLLOFF_FACTOR, preset.roomRolloffFactor);

	alAuxiliaryEffectSloti(efxSlot, AL_EFFECTSLOT_EFFECT, efxEffect);
}

void SoundService::update3DSettings()
{
	FASTLOG1(DFLog::SoundTrace, "SoundService::update3DSettings(%p)", this);
	if (initialized)
	{
		alDopplerFactor(dopplerscale);
		alSpeedOfSound(343.3f * distancefactor);
		// Note: rolloffscale is handled per-source in OpenAL
	}
}

void SoundService::setAmbientReverb(const ReverbType& value)
{
	FASTLOG1(DFLog::SoundTrace, "SoundService::setAmbientReverb(%p)", this);
	if (value != ambientReverb)
	{
		ambientReverb = value;
		raisePropertyChanged(prop_AmbientReverb);
		updateAmbientReverb();
	}
}

void SoundService::setListener(ListenerType listenerType, shared_ptr<const RBX::Reflection::Tuple> value)
{
	if (!((value && value->values.size() > 0) || listenerType == CameraListener))
	{
		throw RBX::runtime_error("SoundService:SetListener called with an incorrect argument.");
		return;
	}

	if (listenerType == CFrame)
	{
		Reflection::ValueArray valueArray = value->values;
		Reflection::ValueArray::iterator tupleIter = valueArray.begin();
		if (tupleIter->isType<CoordinateFrame>())
		{
			currentListenerValues.listenCFrame = tupleIter->cast<CoordinateFrame>();
		}
		else
		{
			throw RBX::runtime_error("SoundService:SetListener value given is not a valid CFrame when given Enum.ListenerType.CFrame");
			return;
		}
	}
	else if (listenerType == ObjectPosition || listenerType == ObjectCFrame)
	{
		Reflection::ValueArray valueArray = value->values;
		Reflection::ValueArray::iterator tupleIter = valueArray.begin();
		if (tupleIter->isType<shared_ptr<Instance> >())
		{
			shared_ptr<Instance> instance = tupleIter->cast<shared_ptr<Instance> >();
			if (shared_ptr<IHasLocation> location = shared_dynamic_cast<IHasLocation>(instance))
			{
				currentListenerValues.listenObject = location;
			}
			else
			{
				throw RBX::runtime_error("SoundService:SetListener value given does not have a location");
				return;
			}
		}
		else
		{
			throw RBX::runtime_error("SoundService:SetListener value given is not a valid instance");
			return;
		}
	}
	currentListenerType = listenerType;
}

shared_ptr<const RBX::Reflection::Tuple> SoundService::getListener()
{
	shared_ptr<RBX::Reflection::Tuple> result(new RBX::Reflection::Tuple(2));
	result->values[0] = currentListenerType;
	if (currentListenerType == CFrame)
	{
		result->values[1] = currentListenerValues.listenCFrame;
	}
	else if (currentListenerType == ObjectPosition || currentListenerType == ObjectCFrame)
	{
		result->values[1] = shared_dynamic_cast<Instance>(currentListenerValues.listenObject);
	}
	return result;
}

void SoundService::playSound(SoundType soundType)
{
	FASTLOG1(DFLog::SoundTrace, "SoundService::playSound(%p)", this);
	StockSounds::iterator iter = stockSounds.find(soundType);
	if (iter != stockSounds.end())
	{
		if (DFLog::SoundTrace)
		{
			std::stringstream ss;
			ss << reinterpret_cast<void*>(iter->second.get()) << ") with soundId = "
			   << iter->second->getSoundId().toString() << ", isLoaded = " << iter->second->isSoundLoaded();
			FASTLOGS(DFLog::SoundTrace, "SoundService::playSound(%s", ss.str().c_str());
		}
		iter->second->play();
	}
}

void SoundService::onServiceProvider(ServiceProvider* oldProvider, ServiceProvider* newProvider)
{
	FASTLOG3(DFLog::SoundTrace, "SoundService::onServiceProvider(%p, %p, %p)", this, oldProvider, newProvider);
	TaskScheduler::singleton().removeBlocking(soundJob);
	soundJob.reset();

	if (statsItem) {
		statsItem->setParent(NULL);
		statsItem.reset();
	}

	if (oldProvider)
		closeAL();

	Super::onServiceProvider(oldProvider, newProvider);

	if (newProvider)
	{
		if (!soundDisabled)
		{
			openAL();

			soundJob = shared_ptr<SoundJob>(new SoundJob(this));
			TaskScheduler::singleton().add(soundJob);
		}
	}

	Stats::StatsService* stats = ServiceProvider::create<Stats::StatsService>(newProvider);
	if (stats) {
		statsItem = SoundServiceStatsItem::create(this);
		statsItem->setParent(stats);
	}
}

CoordinateFrame SoundService::getListenCFrame(Camera* camera)
{
	CoordinateFrame cf = camera->getCameraCoordinateFrame();
	if (currentListenerType == CFrame)
	{
		cf = currentListenerValues.listenCFrame;
	}
	else if (currentListenerType == ObjectPosition)
	{
		cf.translation = currentListenerValues.listenObject->getLocation().translation;
	}
	else if (currentListenerType == ObjectCFrame)
	{
		cf = currentListenerValues.listenObject->getLocation();
	}
	return cf;
}

void SoundService::step(const Time::Interval& timeSinceLastStep)
{
	if (enabled())
	{
		Workspace* workspace = ServiceProvider::find<Workspace>(this);
		if (workspace != NULL)
		{
			Camera* camera = workspace->getCamera();
			if (camera != NULL)
			{
				CoordinateFrame cf = getListenCFrame(camera);

				Vector3 pos = cf.translation;
				alListener3f(AL_POSITION, pos.x, pos.y, pos.z);

				Vector3 forward = -cf.lookVector();
				Vector3 up = cf.upVector();
				ALfloat listenerOri[] = { forward.x, forward.y, forward.z, up.x, up.y, up.z };
				alListenerfv(AL_ORIENTATION, listenerOri);

				RBX::PVInstance* pv = dynamic_cast<PVInstance*>(camera->getCameraSubject());
				RBX::PartInstance* part = pv ? pv->getPrimaryPart() : NULL;
				if (part)
				{
					Vector3 vel = part->getVelocity().linear;
					alListener3f(AL_VELOCITY, vel.x, vel.y, vel.z);
				}
				else
				{
					alListener3f(AL_VELOCITY, 0, 0, 0);
				}
			}
		}

		garbageCollectSounds();
	}

	updateMasterVolume(timeSinceLastStep);
	updateSoundChannels(timeSinceLastStep);

	if (enabled())
	{
		alcProcessContext(alContext);
	}
}

/* SoundService.cpp - Part 3: Volume, Stats, Sound Management */

void SoundService::updateMasterVolume(const Time::Interval& timeSinceLastStep)
{
	if (masterChannelFadeStatus == FADE_STATUS_NONE)
		return;

	const bool muting = (masterChannelFadeStatus == FADE_STATUS_OUT);
	const float storedMasterVolume = muting ? getMasterVolume() : RBX::GameBasicSettings::singleton().getMasterVolume();

	float volumeStep = 0.0f;
	if (masterChannelFadeTimeMsec <= 0.0f)
	{
		volumeStep = getMasterVolume() * (muting ? -1.0f : 1.0f);
	}
	else
	{
		volumeStep = ((masterChannelFadeTimeMsec / timeSinceLastStep.msec() * storedMasterVolume) / masterChannelFadeTimeMsec) * (muting ? -1.0f : 1.0f);
	}

	if (!muting)
	{
		muteAllChannels(false);
	}

	if (muting ? (getMasterVolume() > 0.0f) : (getMasterVolume() < storedMasterVolume))
	{
		float newMasterVolume = getMasterVolume() + volumeStep;
		if (fabs(newMasterVolume) <= 0.01f)
			newMasterVolume = 0.0f;
		else if (newMasterVolume >= 0.99f)
			newMasterVolume = 1.0f;

		setMasterVolume(newMasterVolume);
	}

	if (getMasterVolume() <= 0.0f && muting)
	{
		muteAllChannels(true);
		masterChannelFadeStatus = FADE_STATUS_NONE;
	}
	else if (!muting && getMasterVolume() >= storedMasterVolume)
	{
		setMasterVolume(storedMasterVolume);
		masterChannelFadeStatus = FADE_STATUS_NONE;
	}
}

void SoundService::updateSoundChannels(const Time::Interval& timeSinceLastStep)
{
	FASTLOG1(DFLog::SoundTiming, "Number of channels = %d", soundChannels.size());
	for (SoundChannels::iterator it = soundChannels.begin(); soundChannels.end() != it; ++it)
	{
		SoundChannel *soundChannel = *it;
		soundChannel->updateListenState(timeSinceLastStep);
	}
}

void SoundService::getCpuStats(CpuStats& stats) const
{
	// OpenAL doesn't provide CPU usage stats like FMOD
	// We can approximate or leave at 0
	stats.dsp = 0;
	stats.stream = 0;
	stats.geometry = 0;
	stats.update = 0;
	stats.total = 0;
}

void SoundService::getSoundStats(const LoadedSounds& sounds, unsigned int& numSounds, unsigned int& numUnusedSounds)
{
	for (LoadedSounds::const_iterator iter = sounds.begin(); iter != sounds.end(); ++iter)
	{
		++numSounds;
		if (!iter->second->isReferenced())
			++numUnusedSounds;
	}
}

void SoundService::getSoundStats(unsigned int& numSounds, unsigned int& numUnusedSounds) const
{
	numSounds = numUnusedSounds = 0;
	getSoundStats(loadedSounds, numSounds, numUnusedSounds);
	getSoundStats(loaded3DSounds, numSounds, numUnusedSounds);
}

void SoundService::getChannelsPlaying(int& value) const
{
	FASTLOG1(DFLog::SoundTrace, "SoundService::getChannelsPlaying(%p)", this);
	value = 0;

	// Count playing sources
	for (SoundChannels::const_iterator it = soundChannels.begin(); it != soundChannels.end(); ++it)
	{
		if ((*it)->isPlaying())
			++value;
	}
}

bool SoundService::isMuted()
{
	return muted;
}

void SoundService::muteAllChannels(bool mute)
{
	FASTLOG1(DFLog::SoundTrace, "SoundService::muteAllChannels(%p)", this);

	muted = mute;

	if (initialized)
	{
		// When muting, we set listener gain to 0
		// When unmuting, restore to master volume
		alListenerf(AL_GAIN, mute ? 0.0f : masterVolume);
	}
}

void SoundService::gameSettingsChanged(const Reflection::PropertyDescriptor* propertyDescriptor)
{
	if (propertyDescriptor == &RBX::GameBasicSettings::singleton().prop_masterVolume)
	{
		setMasterVolume(RBX::GameBasicSettings::singleton().getMasterVolume());
	}
}

void SoundService::setMasterVolume(float value)
{
	masterVolume = G3D::clamp(value, 0.0f, 1.0f);

	if (initialized && !muted)
	{
		alListenerf(AL_GAIN, masterVolume);
	}
}

float SoundService::getMasterVolume()
{
	return masterVolume;
}

void SoundService::setMasterVolumeFadeIn(float timeToFadeMsec)
{
	masterChannelFadeTimeMsec = G3D::clamp(timeToFadeMsec, 0.0f, 100000.0f);
	masterChannelFadeStatus = FADE_STATUS_IN;
}

void SoundService::setMasterVolumeFadeOut(float timeToFadeMsec)
{
	masterChannelFadeTimeMsec = G3D::clamp(timeToFadeMsec, 0.0f, 100000.0f);
	masterChannelFadeStatus = FADE_STATUS_OUT;
}

void SoundService::gcSounds(LoadedSounds& sounds)
{
	for (LoadedSounds::iterator iter = sounds.begin(); iter != sounds.end();)
	{
		if (!iter->second->isReferenced() && G3D::uniformRandom() >= decay)
		{
			FASTLOGS(DFLog::SoundTrace, "Garbage collecting soundId = %s", iter->second->id.c_str());
			iter->second->release();
			sounds.erase(iter++);
		}
		else
		{
			++iter;
		}
	}
}

void SoundService::garbageCollectSounds()
{
	if (nextGarbageCollectTime > Time::now<Time::Fast>())
		return;

	gcSounds(loadedSounds);
	gcSounds(loaded3DSounds);

	nextGarbageCollectTime = Time::now<Time::Fast>() + gcTime;
}

void SoundService::registerSoundChannel(SoundChannel *soundChannel)
{
	if (FLog::Sound)
	{
		std::stringstream ss;
		ss << "soundChannel = " << reinterpret_cast<void*>(soundChannel)
		   << ", soundId = " << soundChannel->getSoundId().c_str();
		FASTLOGS(FLog::Sound, "Registering with SoundService: %s", ss.str().c_str());
	}

	soundChannels.insert(soundChannel);
}

void SoundService::unregisterSoundChannel(SoundChannel *soundChannel)
{
	SoundChannels::iterator iter = soundChannels.find(soundChannel);
	if (soundChannels.end() != iter)
	{
		if (FLog::Sound)
		{
			SoundChannel *soundChannel = *iter;
			std::stringstream ss;
			ss << "soundChannel = " << reinterpret_cast<void*>(soundChannel)
			   << ", soundId = " << soundChannel->getSoundId().c_str();
			FASTLOGS(FLog::Sound, "Unregistering from SoundService: %s", ss.str().c_str());
		}
		soundChannels.erase(iter);
	}
}

shared_ptr<Sound> SoundService::loadSound(SoundId id, bool is3D)
{
	LoadedSounds& database(is3D ? loaded3DSounds : loadedSounds);

	LoadedSounds::iterator iter = database.find(id);
	if (iter != database.end() && !iter->second->getIsStreaming())
	{
		return iter->second;
	}

	shared_ptr<Sound> result(new Sound(id, is3D));
	database[id] = result;
	return result;
}
