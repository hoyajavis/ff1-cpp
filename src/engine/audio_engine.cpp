#include "audio_engine.hpp"
#include "audio_synth.hpp"
#include <iostream>

namespace ff1 {

AudioEngine::AudioEngine()
    : synth_(std::make_unique<AudioSynth>()) {}

AudioEngine::~AudioEngine() {
    shutdown();
}

bool AudioEngine::init() {
    if (initialized_) return true;

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) {
        std::cerr << "AudioEngine: SDL_InitSubSystem failed: " << SDL_GetError() << std::endl;
    }

    SDL_AudioSpec desired;
    SDL_zero(desired);
    desired.freq = 44100;
    desired.format = AUDIO_S16SYS;
    desired.channels = 2;
    desired.samples = 1024;
    desired.callback = audio_callback;
    desired.userdata = this;

    SDL_AudioSpec obtained;
    audio_device_ = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
    if (audio_device_ == 0) {
        std::cerr << "AudioEngine: SDL_OpenAudioDevice failed: " << SDL_GetError() << " (falling back to silent mode)" << std::endl;
    } else {
        SDL_PauseAudioDevice(audio_device_, 0); // Start audio streaming
        std::cout << "AudioEngine: Opened SDL Audio Device (" << obtained.freq << " Hz, " << (int)obtained.channels << " channels)" << std::endl;
    }

    initialized_ = true;
    return true;
}

void AudioEngine::shutdown() {
    if (audio_device_ != 0) {
        SDL_CloseAudioDevice(audio_device_);
        audio_device_ = 0;
    }
    initialized_ = false;
}

void AudioEngine::load_score_data(const std::vector<uint8_t>& score_data) {
    if (synth_) {
        synth_->set_score_data(score_data);
    }
}

void AudioEngine::play_music(MusicTrack track) {
    if (!initialized_) return;
    if (current_track_ == track && synth_ && synth_->is_track_playing()) return;

    current_track_ = track;
    uint8_t rom_track = 0;
    std::string track_name = "NONE";

    switch (track) {
        case MusicTrack::PRELUDE:
            rom_track = 1;
            track_name = "Prelude (Crystal Theme)";
            break;
        case MusicTrack::BRIDGE_SCENE:
            rom_track = 2;
            track_name = "Bridge Scene";
            break;
        case MusicTrack::EPILOGUE:
            rom_track = 3;
            track_name = "Ending Epilogue";
            break;
        case MusicTrack::OVERWORLD:
            rom_track = 4;
            track_name = "Main Theme (Overworld)";
            break;
        case MusicTrack::SHIP:
            rom_track = 5;
            track_name = "Sailing Ship";
            break;
        case MusicTrack::AIRSHIP:
            rom_track = 6;
            track_name = "Airship Theme";
            break;
        case MusicTrack::TOWN:
            rom_track = 7;
            track_name = "Town Theme";
            break;
        case MusicTrack::CASTLE:
            rom_track = 8;
            track_name = "Conelia Castle Theme";
            break;
        case MusicTrack::DUNGEON:
            rom_track = 9;
            track_name = "Dungeon Theme (Temple of Fiends / Earth Cave)";
            break;
        case MusicTrack::MATOYA:
            rom_track = 10;
            track_name = "Matoya's Cave";
            break;
        case MusicTrack::VOLCANO:
            rom_track = 11;
            track_name = "Mt. Gurgu (Fire Volcano)";
            break;
        case MusicTrack::SEA_SHRINE:
            rom_track = 12;
            track_name = "Sunken Shrine (Sea Shrine)";
            break;
        case MusicTrack::FLOATING_CASTLE:
            rom_track = 13;
            track_name = "Mirage Tower / Flying Fortress";
            break;
        case MusicTrack::CHURCH:
            rom_track = 14;
            track_name = "Sanctuary / Clinic";
            break;
        case MusicTrack::SHOP:
            rom_track = 15;
            track_name = "Shop Theme";
            break;
        case MusicTrack::BATTLE:
            rom_track = 16;
            track_name = "Battle Theme";
            break;
        case MusicTrack::MENU:
            rom_track = 17;
            track_name = "Main Menu";
            break;
        case MusicTrack::GAME_OVER:
            rom_track = 18;
            track_name = "Game Over Theme";
            break;
        case MusicTrack::FANFARE:
            rom_track = 19;
            track_name = "Victory Fanfare";
            break;
        case MusicTrack::EVENT_FANFARE:
            rom_track = 20;
            track_name = "Special Event Fanfare";
            break;
        default:
            rom_track = 0;
            break;
    }

    if (rom_track != 0 && synth_) {
        synth_->play_track(rom_track);
        std::cout << "AudioEngine BGM: Now playing [" << track_name << "]" << std::endl;
    } else if (synth_) {
        synth_->stop_track();
    }
}

void AudioEngine::stop_music() {
    current_track_ = MusicTrack::NONE;
    if (synth_) {
        synth_->stop_track();
    }
}

void AudioEngine::fade_out_music(int frames) {
    if (synth_) {
        synth_->start_bgm_fade_out(frames);
    }
}

void AudioEngine::fade_in_music(int frames) {
    if (synth_) {
        synth_->start_bgm_fade_in(frames);
    }
}

bool AudioEngine::is_music_fading() const {
    return synth_ ? synth_->is_bgm_fading() : false;
}

float AudioEngine::get_music_fade_multiplier() const {
    return synth_ ? synth_->get_bgm_fade_multiplier() : 1.0f;
}

void AudioEngine::set_audio_mode(AudioMode mode) {
    if (audio_mode_.load(std::memory_order_relaxed) == mode) return;
    audio_mode_.store(mode, std::memory_order_relaxed);
    std::string mode_str = (mode == AudioMode::ENHANCED_VRC6) ? "Enhanced VRC6 Multi-Channel" : "Authentic 2A03 Chiptune";
    std::cout << "AudioEngine: Switched audio synthesis mode to [" << mode_str << "]" << std::endl;
}

void AudioEngine::set_channel_stealing(bool enable) {
    if (synth_) {
        synth_->set_channel_stealing(enable);
    }
}

bool AudioEngine::is_channel_stealing_enabled() const {
    if (synth_) {
        return synth_->is_channel_stealing_enabled();
    }
    return false;
}

void AudioEngine::set_vehicle_ambient(uint8_t vehicle_type) {
    if (!synth_) return;
    VehicleAmbientType vt = VehicleAmbientType::NONE;
    if (vehicle_type == 1) { // Ship
        vt = VehicleAmbientType::SHIP_WAVES;
    } else if (vehicle_type == 2) { // Airship
        vt = VehicleAmbientType::AIRSHIP_PROPELLER;
    }
    synth_->set_vehicle_ambient(vt);
}

void AudioEngine::play_sfx(SoundEffect sfx, float pan) {
    if (!initialized_ || !synth_) return;
    synth_->trigger_sfx(sfx, pan);
}

void AudioEngine::get_oscilloscope_samples(float* out_buffer, size_t count) const {
    if (synth_) {
        synth_->get_oscilloscope_samples(out_buffer, count);
    } else if (out_buffer && count > 0) {
        std::fill_n(out_buffer, count, 0.0f);
    }
}

void AudioEngine::audio_callback(void* userdata, uint8_t* stream, int len) {
    auto* self = static_cast<AudioEngine*>(userdata);
    int num_frames = len / (sizeof(int16_t) * 2);
    auto* buffer = reinterpret_cast<int16_t*>(stream);

    if (!self || !self->synth_) {
        std::fill_n(stream, len, 0);
        return;
    }

    float m_vol = static_cast<float>(self->master_volume_.load(std::memory_order_relaxed)) / 100.0f;
    float b_vol = static_cast<float>(self->bgm_volume_.load(std::memory_order_relaxed)) / 100.0f;
    float s_vol = static_cast<float>(self->sfx_volume_.load(std::memory_order_relaxed)) / 100.0f;

    self->synth_->generate_samples(buffer, num_frames, m_vol, b_vol, s_vol, self->audio_mode_.load(std::memory_order_relaxed));
}

} // namespace ff1
