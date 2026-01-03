/* Copyright 2003-2014 ROBLOX Corporation, All Rights Reserved */
/* OpenAL Soft Implementation */

#include "stdafx.h"
#include "util/Sound.h"
#include "util/SoundService.h"
#include "v8datamodel/ContentProvider.h"
#include "v8datamodel/GameSettings.h"
#include "StringConv.h"
#include "rbx/Profiler.h"

#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"
#define DR_FLAC_IMPLEMENTATION
#include "dr_flac.h"
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

#include <fstream>

DYNAMIC_FASTINTVARIABLE(MinSoundStreamSizeBytes, 512000)

LOGGROUP(Sound)
DYNAMIC_LOGGROUP(SoundTrace)

namespace RBX
{
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// SoundId Reflection Implementation
	//
	///////////////////////////////////////////////////////////////////////////////////////////////////////////
	template<>
	std::string StringConverter<Soundscape::SoundId>::convertToString(const Soundscape::SoundId& value)
	{
		return value.toString();
	}

	template<>
	bool StringConverter<Soundscape::SoundId>::convertToValue(const std::string& text, Soundscape::SoundId& value)
	{
		value = text;
		return true;
	}

	namespace Reflection {
		template<>
		const Type& Type::getSingleton<RBX::Soundscape::SoundId>()
		{
			return Type::singleton<RBX::ContentId>();
		}

		template<>
		RBX::Soundscape::SoundId& Variant::convert<RBX::Soundscape::SoundId>(void)
		{
			if (_type->isType<std::string>())
			{
				value = RBX::Soundscape::SoundId(cast<std::string>());
				_type = &Type::singleton<RBX::Soundscape::SoundId>();
			}
			return genericConvert<RBX::Soundscape::SoundId>();
		}

		template<>
		void TypedPropertyDescriptor<RBX::Soundscape::SoundId>::readValue(DescribedBase* instance, const XmlElement* element, IReferenceBinder& binder) const
		{
			if (!element->isXsiNil())
			{
				ContentId value;
				if (element->getValue(value))
					setValue(instance, value);
			}
		}

		template<>
		void TypedPropertyDescriptor<RBX::Soundscape::SoundId>::writeValue(const DescribedBase* instance, XmlElement* element) const
		{
			ContentId id(getValue(instance));
			element->setValue(id);
		}

		template<>
		int TypedPropertyDescriptor<RBX::Soundscape::SoundId>::getDataSize(const DescribedBase* instance) const
		{
			return sizeof(RBX::Soundscape::SoundId) + getValue(instance).toString().size();
		}

		template<>
		bool TypedPropertyDescriptor<RBX::Soundscape::SoundId>::hasStringValue() const {
			return true;
		}

		template<>
		std::string TypedPropertyDescriptor<RBX::Soundscape::SoundId>::getStringValue(const DescribedBase* instance) const{
			return StringConverter<RBX::Soundscape::SoundId>::convertToString(getValue(instance));
		}

		template<>
		bool TypedPropertyDescriptor<RBX::Soundscape::SoundId>::setStringValue(DescribedBase* instance, const std::string& text) const {
			RBX::Soundscape::SoundId value;
			if (StringConverter<RBX::Soundscape::SoundId>::convertToValue(text, value))
			{
				setValue(instance, value);
				return true;
			}
			else
				return false;
		}
	}// namespace Reflection

	namespace Soundscape
    {
		/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		// Sound Object Implementation
		//
		///////////////////////////////////////////////////////////////////////////////////////////////////////////

		static std::ifstream::pos_type getFilesize(const char* filename)
		{
			std::ifstream is(utf8_decode(filename).c_str(), std::ios_base::in | std::ios_base::binary);
			is.seekg(0, std::ios::end);
			return is.tellg();
		}

		static bool isFileModel(const char* filename)
		{
			std::ifstream is(utf8_decode(filename).c_str(), std::ios_base::in | std::ios_base::binary);
			char buf[7];
			is.read(buf, 7);
			return (0 == strncmp(buf, "<roblox", 7));
		}

		static bool isMemModel(const std::string* data)
		{
			if (data->size() > 7)
			{
				return (0 == strncmp(data->c_str(), "<roblox", 7));
			}
			return false;
		}

		Sound::Sound(SoundId id, bool is3D)
			: alBuffer(0)
			, refCount(0)
			, isStreaming(false)
			, id(id)
			, is3D(is3D)
		{
		}

		Sound::~Sound()
		{
			release();
		}

		bool Sound::loadFromFile(const std::string& fileName)
		{
			std::string ext;
			size_t dotPos = fileName.find_last_of('.');
			if (dotPos != std::string::npos)
				ext = fileName.substr(dotPos);

			std::vector<short> pcmData;
			unsigned int channels = 0;
			unsigned int sampleRate = 0;

			// Try WAV
			if (ext == ".wav" || ext == ".WAV")
			{
				drwav wav;
				if (drwav_init_file(&wav, fileName.c_str(), NULL))
				{
					channels = wav.channels;
					sampleRate = wav.sampleRate;
					audioInfo.totalSamples = wav.totalPCMFrameCount;
					pcmData.resize(wav.totalPCMFrameCount * channels);
					drwav_read_pcm_frames_s16(&wav, wav.totalPCMFrameCount, pcmData.data());
					drwav_uninit(&wav);
				}
			}
			// Try MP3
			else if (ext == ".mp3" || ext == ".MP3")
			{
				drmp3_config config;
				drmp3_uint64 frameCount;

				short* pSampleData = drmp3_open_file_and_read_pcm_frames_s16(
					fileName.c_str(), &config, &frameCount, NULL);

				if (pSampleData)
				{
					channels = config.channels;
					sampleRate = config.sampleRate;
					audioInfo.totalSamples = frameCount;
					pcmData.assign(pSampleData, pSampleData + (frameCount * channels));
					drmp3_free(pSampleData, NULL);
				}
			}
			// Try OGG
			else if (ext == ".ogg" || ext == ".OGG")
			{
				int ch, sr;
				short* output;
				int samples = stb_vorbis_decode_filename(fileName.c_str(), &ch, &sr, &output);
				if (samples > 0)
				{
					channels = ch;
					sampleRate = sr;
					audioInfo.totalSamples = samples;
					pcmData.assign(output, output + (samples * channels));
					free(output);
				}
			}
			// Try FLAC
			else if (ext == ".flac" || ext == ".FLAC")
			{
				unsigned int ch, sr;
				drflac_uint64 frameCount;
				short* pSampleData = drflac_open_file_and_read_pcm_frames_s16(
					fileName.c_str(), &ch, &sr, &frameCount, NULL);

				if (pSampleData)
				{
					channels = ch;
					sampleRate = sr;
					audioInfo.totalSamples = frameCount;
					pcmData.assign(pSampleData, pSampleData + (frameCount * channels));
					drflac_free(pSampleData, NULL);
				}
			}

			if (pcmData.empty() || channels == 0)
				return false;

			// Determine OpenAL format
			audioInfo.channels = channels;
			audioInfo.sampleRate = sampleRate;
			audioInfo.format = (channels == 1) ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;

			// Upload to OpenAL
			alGenBuffers(1, &alBuffer);
			alBufferData(alBuffer, audioInfo.format, pcmData.data(),
				pcmData.size() * sizeof(short), sampleRate);

			ALenum error = alGetError();
			if (error != AL_NO_ERROR)
			{
				if (alBuffer)
				{
					alDeleteBuffers(1, &alBuffer);
					alBuffer = 0;
				}
				return false;
			}

			return true;
		}

		bool Sound::loadFromMemory(const char* data, size_t dataSize)
		{
			std::vector<short> pcmData;
			unsigned int channels = 0;
			unsigned int sampleRate = 0;

			// Try WAV
			drwav wav;
			if (drwav_init_memory(&wav, data, dataSize, NULL))
			{
				channels = wav.channels;
				sampleRate = wav.sampleRate;
				audioInfo.totalSamples = wav.totalPCMFrameCount;
				pcmData.resize(wav.totalPCMFrameCount * channels);
				drwav_read_pcm_frames_s16(&wav, wav.totalPCMFrameCount, pcmData.data());
				drwav_uninit(&wav);
			}
			// Try MP3
			else
			{
				drmp3_config config;
				drmp3_uint64 frameCount;
				short* pSampleData = drmp3_open_memory_and_read_pcm_frames_s16(
					data, dataSize, &config, &frameCount, NULL);

				if (pSampleData)
				{
					channels = config.channels;
					sampleRate = config.sampleRate;
					audioInfo.totalSamples = frameCount;
					pcmData.assign(pSampleData, pSampleData + (frameCount * channels));
					drmp3_free(pSampleData, NULL);
				}
				// Try OGG
				else
				{
					int ch, sr;
					short* output;
					int samples = stb_vorbis_decode_memory((const unsigned char*)data, dataSize, &ch, &sr, &output);
					if (samples > 0)
					{
						channels = ch;
						sampleRate = sr;
						audioInfo.totalSamples = samples;
						pcmData.assign(output, output + (samples * channels));
						free(output);
					}
				}
			}

			if (pcmData.empty() || channels == 0)
				return false;

			audioInfo.channels = channels;
			audioInfo.sampleRate = sampleRate;
			audioInfo.format = (channels == 1) ? AL_FORMAT_MONO16 : AL_FORMAT_STEREO16;

			alGenBuffers(1, &alBuffer);
			alBufferData(alBuffer, audioInfo.format, pcmData.data(),
				pcmData.size() * sizeof(short), sampleRate);

			ALenum error = alGetError();
			if (error != AL_NO_ERROR)
			{
				if (alBuffer)
				{
					alDeleteBuffers(1, &alBuffer);
					alBuffer = 0;
				}
				return false;
			}

			return true;
		}

		bool Sound::tryLoad(const RBX::Instance* context)
		{
			FASTLOG1(DFLog::SoundTrace, "Sound::tryLoad(%p)", this);

			if (alBuffer != 0)
				return true;

            try
			{
				RBXPROFILER_SCOPE("Sound", "Sound::get");

				std::string fileName;

				{
					RBXPROFILER_SCOPE("Sound", "getFile");
					fileName = ServiceProvider::create<ContentProvider>(context)->getFile(id);
				}

				int fileSize = getFilesize(fileName.c_str());
				RBXPROFILER_LABELF("Sound", "%s (%d bytes)", id.c_str(), fileSize);

				if (!fileName.empty() && (fileSize >= DFInt::MinSoundStreamSizeBytes))
				{
					if (isFileModel(fileName.c_str()))
						throw std::runtime_error("sound format invalid");

					isStreaming = true;
					RBXPROFILER_SCOPE("Sound", "loadFromFile");

					if (!loadFromFile(fileName))
						throw std::runtime_error("failed to load sound file");
				}
				else
				{
					shared_ptr<const std::string> data =
						ServiceProvider::create<ContentProvider>(context)->requestContentString(
							id, ContentProvider::PRIORITY_SOUND);

					if (!data)
						return false;

					if (isMemModel(data.get()))
						throw std::runtime_error("sound format invalid");

					RBXPROFILER_SCOPE("Sound", "loadFromMemory");
					if (!loadFromMemory(data->c_str(), data->size()))
						throw std::runtime_error("failed to load sound from memory");
				}
			}
            catch (RBX::base_exception& e)
            {
                StandardOut::singleton()->printf(MESSAGE_ERROR,
					"Sound failed to load %s : %s because %s",
					context ? context->getFullName().c_str() : "", id.c_str(), e.what());
				return false;
            }

			return (alBuffer != 0);
		}

		void Sound::release()
		{
			FASTLOG1(DFLog::SoundTrace, "Sound::release(%p)", this);
			if (alBuffer)
			{
				alDeleteBuffers(1, &alBuffer);
				alBuffer = 0;
			}
		}

	}// namespace Soundscape
}// namespace RBX