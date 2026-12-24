#ifndef AUDIO_ENGINE_HPP
#define AUDIO_ENGINE_HPP

#include <string>
#include <vector>
#include <cstdint>
#include <memory>
#include <atomic>
#include <SDL.h>

namespace ff1 {

class AudioSynth;

enum class MusicTrack {
    NONE = 0,
    PRELUDE         = 1,  // Track 1  ($41) Prelude / Crystal Theme
    BRIDGE_SCENE    = 2,  // Track 2  ($42) Bridge Scene
    EPILOGUE        = 3,  // Track 3  ($43) Epilogue / Ending Theme
    OVERWORLD       = 4,  // Track 4  ($44) Main Theme (Overworld)
    SHIP            = 5,  // Track 5  ($45) Sailing Ship Theme
    AIRSHIP         = 6,  // Track 6  ($46) Airship Theme
    TOWN            = 7,  // Track 7  ($47) Town Theme
    CASTLE          = 8,  // Track 8  ($48) Conelia Castle Theme
    DUNGEON         = 9,  // Track 9  ($49) Dungeon Theme (Temple of Fiends)
    MATOYA          = 10, // Track 10 ($4A) Matoya's Cave
    VOLCANO         = 11, // Track 11 ($4B) Mt. Gurgu / Fire Volcano
    SEA_SHRINE      = 12, // Track 12 ($4C) Sunken Shrine / Sea Shrine
    FLOATING_CASTLE = 13, // Track 13 ($4D) Mirage Tower / Flying Fortress
    CHURCH          = 14, // Track 14 ($4E) Sanctuary / Clinic Theme
    SHOP            = 15, // Track 15 ($4F) Shop Theme
    BATTLE          = 16, // Track 16 ($50) Battle Theme
    MENU            = 17, // Track 17 ($51) Main Menu Theme
    GAME_OVER       = 18, // Track 18 ($52) Game Over / Dead Theme
    FANFARE         = 19, // Track 19 ($53) Victory Fanfare
    EVENT_FANFARE   = 20  // Track 20 ($54) Special Event Fanfare
};

enum class SoundEffect {
    CURSOR_MOVE,
    SELECT,
    ERROR_BUZZ,
    DIALOGUE_OPEN,
    DIALOGUE_CLOSE,
    DAMAGE_STEP,
    MINIGAME_SLIDE,
    PLAYER_ATTACK,
    ENEMY_ATTACK,
    ATTACK,
    ATTACK_HIT,
    HIT,
    CRITICAL_HIT,
    MAGIC,
    MAGIC_CAST,
    SPELL_CAST,
    FLEE,
    DOOR_OPEN,
    CHEST_OPEN,
    WARP_TELEPORT,
    BATTLE_SWOOSH,
    LEVEL_UP,
    FANFARE,
    CHEST_JINGLE,
    SAVE_JINGLE,
    HEAL_JINGLE
};

enum class AudioMode : uint8_t {
    AUTHENTIC_CHIPTUNE = 0, // 2A03 authentic chiptune
    ENHANCED_VRC6      = 1  // Expanded VRC6 multi-channel audio
};

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;
    AudioEngine(AudioEngine&&) = delete;
    AudioEngine& operator=(AudioEngine&&) = delete;

    bool init();
    void shutdown();
    void load_score_data(const std::vector<uint8_t>& score_data);

    void play_music(MusicTrack track);
    void stop_music();
    void fade_out_music(int frames = 24);
    void fade_in_music(int frames = 16);
    bool is_music_fading() const;
    float get_music_fade_multiplier() const;
    void play_sfx(SoundEffect sfx, float pan = 0.0f);

    MusicTrack get_current_track() const { return current_track_; }
    AudioMode get_audio_mode() const { return audio_mode_.load(std::memory_order_relaxed); }
    void set_audio_mode(AudioMode mode);

    // Audio Architecture & Channel Stealing Toggle
    void set_channel_stealing(bool enable);
    bool is_channel_stealing_enabled() const;

    // Volume Controls (US-7.2)
    void set_master_volume(uint8_t vol) { master_volume_.store(vol, std::memory_order_relaxed); }
    void set_bgm_volume(uint8_t vol) { bgm_volume_.store(vol, std::memory_order_relaxed); }
    void set_sfx_volume(uint8_t vol) { sfx_volume_.store(vol, std::memory_order_relaxed); }

    void set_vehicle_ambient(uint8_t vehicle_type);

    uint8_t get_master_volume() const { return master_volume_.load(std::memory_order_relaxed); }
    uint8_t get_bgm_volume() const { return bgm_volume_.load(std::memory_order_relaxed); }
    uint8_t get_sfx_volume() const { return sfx_volume_.load(std::memory_order_relaxed); }

    // Oscilloscope Telemetry
    void get_oscilloscope_samples(float* out_buffer, size_t count) const;
    AudioSynth* get_synth() { return synth_.get(); }
    const AudioSynth* get_synth() const { return synth_.get(); }

private:
    bool initialized_ = false;
    SDL_AudioDeviceID audio_device_ = 0;
    std::unique_ptr<AudioSynth> synth_;

    MusicTrack current_track_ = MusicTrack::NONE;
    std::atomic<AudioMode> audio_mode_{AudioMode::ENHANCED_VRC6};
    std::atomic<uint8_t> master_volume_{100};
    std::atomic<uint8_t> bgm_volume_{100};
    std::atomic<uint8_t> sfx_volume_{100};

    static void audio_callback(void* userdata, uint8_t* stream, int len);
};

} // namespace ff1

#endif // AUDIO_ENGINE_HPP
