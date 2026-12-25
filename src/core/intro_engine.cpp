#include "intro_engine.hpp"
#include "data/game_data_utils.hpp"

namespace ff1 {

// 7 rows x 10 cols matching authentic NES lut_NameInput in bank_0E.asm
static const char lut_NameInputGrid[7][10] = {
    {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'},
    {'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T'},
    {'U', 'V', 'W', 'X', 'Y', 'Z', ',', '.', ' ', ' '},
    {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'},
    {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j'},
    {'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't'},
    {'u', 'v', 'w', 'x', 'y', 'z', '-', '\'', '!', '?'}
};

static const ClassType lut_ClassTypes[6] = {
    ClassType::WARRIOR,
    ClassType::THIEF,
    ClassType::BLACK_BELT,
    ClassType::RED_MAGE,
    ClassType::WHITE_MAGE,
    ClassType::BLACK_MAGE
};

IntroEngine::IntroEngine() {
    state_ = IntroState::INTRO_STORY;
    title_cursor_ = 1;
    reset_party_creation();
}

void IntroEngine::reset_to_title() {
    state_ = IntroState::TITLE_SCREEN;
    is_startup_wizard_ = false;
    title_cursor_ = 1; // Default to NEW GAME
    reset_party_creation();
}

void IntroEngine::start_startup_wizard() {
    is_startup_wizard_ = true;
    state_ = IntroState::PRESET_SELECT;
    preset_cursor_ = 0;
}

void IntroEngine::reset_party_creation() {
    active_slot_ = 0;
    // Default starting class presets: Fighter, Thief, Wh.Mage, Bl.Mage
    slots_[0] = {0, ""};
    slots_[1] = {1, ""};
    slots_[2] = {4, ""};
    slots_[3] = {5, ""};
    kb_cursor_x_ = 0;
    kb_cursor_y_ = 0;
}

const PartyCreationSlot& IntroEngine::get_slot(size_t index) const {
    static const PartyCreationSlot s_empty_slot{};
    if (index < slots_.size()) return slots_[index];
    return s_empty_slot;
}

char IntroEngine::get_kb_char_at(uint8_t x, uint8_t y) const {
    if (x < 10 && y < 7) {
        return lut_NameInputGrid[y][x];
    }
    return ' ';
}

const char* IntroEngine::get_class_name(uint8_t class_id) {
    return data_utils::get_class_name(class_id);
}

ClassType IntroEngine::get_class_type(uint8_t class_id) {
    if (class_id < 6) return lut_ClassTypes[class_id];
    return ClassType::WARRIOR;
}

IntroAction IntroEngine::handle_input(InputKey key, bool has_save_file) {
    IntroAction action = IntroAction::NONE;

    switch (state_) {
        case IntroState::INTRO_STORY: {
            if (key == InputKey::CONFIRM || key == InputKey::START || key == InputKey::CANCEL) {
                state_ = IntroState::TITLE_SCREEN;
                action = IntroAction::SOUND_SEL;
            }
            break;
        }

        case IntroState::TITLE_SCREEN: {
            if (key == InputKey::UP || key == InputKey::DOWN) {
                title_cursor_ ^= 1;
                action = IntroAction::SOUND_SEL;
            } else if (key == InputKey::LEFT) {
                respond_rate_ = (respond_rate_ + 7) & 7; // Wrap 0..7
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::RIGHT) {
                respond_rate_ = (respond_rate_ + 1) & 7;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM || key == InputKey::START) {
                if (title_cursor_ == 0) { // CONTINUE
                    if (has_save_file) {
                        state_ = IntroState::COMPLETE;
                        action = IntroAction::CONTINUE_GAME;
                    }
                } else { // NEW GAME
                    if (qol_settings_ && qol_settings_->startup_wizard_completed) {
                        state_ = IntroState::PARTY_CREATION_CLASS;
                        reset_party_creation();
                    } else {
                        state_ = IntroState::PRESET_SELECT;
                        preset_cursor_ = 0;
                    }
                    action = IntroAction::SOUND_SEL;
                }
            }
            break;
        }

        case IntroState::PRESET_SELECT: {
            if (key == InputKey::UP) {
                preset_cursor_ = (preset_cursor_ + 3) % 4;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                preset_cursor_ = (preset_cursor_ + 1) % 4;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM || key == InputKey::START) {
                if (preset_cursor_ == 0) { // MODERN ENHANCED
                    if (qol_settings_) {
                        qol_settings_->apply_preset(GameplayPreset::MODERN_ENHANCED);
                        if (is_startup_wizard_) qol_settings_->startup_wizard_completed = true;
                    }
                    if (is_startup_wizard_) {
                        is_startup_wizard_ = false;
                        state_ = IntroState::TITLE_SCREEN;
                    } else {
                        state_ = IntroState::PARTY_CREATION_CLASS;
                        reset_party_creation();
                    }
                    action = IntroAction::SOUND_SEL;
                } else if (preset_cursor_ == 1) { // PURIST 1987 NES
                    if (qol_settings_) {
                        qol_settings_->apply_preset(GameplayPreset::PURIST_1987);
                        if (is_startup_wizard_) qol_settings_->startup_wizard_completed = true;
                    }
                    if (is_startup_wizard_) {
                        is_startup_wizard_ = false;
                        state_ = IntroState::TITLE_SCREEN;
                    } else {
                        state_ = IntroState::PARTY_CREATION_CLASS;
                        reset_party_creation();
                    }
                    action = IntroAction::SOUND_SEL;
                } else if (preset_cursor_ == 2) { // FAST-FORWARD / ACCELERATED
                    if (qol_settings_) {
                        qol_settings_->apply_preset(GameplayPreset::FAST_FORWARD);
                        if (is_startup_wizard_) qol_settings_->startup_wizard_completed = true;
                    }
                    if (is_startup_wizard_) {
                        is_startup_wizard_ = false;
                        state_ = IntroState::TITLE_SCREEN;
                    } else {
                        state_ = IntroState::PARTY_CREATION_CLASS;
                        reset_party_creation();
                    }
                    action = IntroAction::SOUND_SEL;
                } else if (preset_cursor_ == 3) { // CUSTOM...
                    state_ = IntroState::CUSTOM_CONFIG;
                    custom_cursor_ = 0;
                    action = IntroAction::SOUND_SEL;
                }
            } else if (key == InputKey::CANCEL) {
                if (is_startup_wizard_) {
                    if (qol_settings_) {
                        qol_settings_->apply_preset(GameplayPreset::MODERN_ENHANCED);
                        qol_settings_->startup_wizard_completed = true;
                    }
                    is_startup_wizard_ = false;
                }
                state_ = IntroState::TITLE_SCREEN;
                action = IntroAction::SOUND_MOVE;
            }
            break;
        }

        case IntroState::CUSTOM_CONFIG: {
            int max_items = 6;
            if (custom_tab_ == ConfigTab::DISPLAY) max_items = 6; // 5 opts + DONE
            else if (custom_tab_ == ConfigTab::AUDIO) max_items = 6; // 5 opts + DONE
            else if (custom_tab_ == ConfigTab::GAMEPLAY) max_items = 7; // 6 opts + DONE
            else if (custom_tab_ == ConfigTab::QOL_UI) max_items = 11; // 10 opts + DONE

            int done_index = max_items - 1;

            if (key == InputKey::SELECT) {
                // Cycle Tab
                int t = (static_cast<int>(custom_tab_) + 1) % 4;
                custom_tab_ = static_cast<ConfigTab>(t);
                custom_cursor_ = 0;
                action = IntroAction::SOUND_MOVE;
                break;
            }

            if (key == InputKey::UP) {
                custom_cursor_ = (custom_cursor_ + max_items - 1) % max_items;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                custom_cursor_ = (custom_cursor_ + 1) % max_items;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::LEFT || key == InputKey::RIGHT || key == InputKey::CONFIRM) {
                if (custom_cursor_ == done_index) {
                    if (is_startup_wizard_) {
                        if (qol_settings_) qol_settings_->startup_wizard_completed = true;
                        state_ = IntroState::TITLE_SCREEN;
                        is_startup_wizard_ = false;
                        action = IntroAction::SOUND_SEL;
                    } else {
                        state_ = IntroState::PARTY_CREATION_CLASS;
                        active_slot_ = 0;
                        action = IntroAction::SOUND_SEL;
                    }
                } else if (qol_settings_) {
                    if (custom_tab_ == ConfigTab::DISPLAY) {
                        switch (custom_cursor_) {
                            case 0: {
                                int cp = static_cast<int>(qol_settings_->crt_preset);
                                if (key == InputKey::LEFT) cp = (cp + 6) % 7;
                                else cp = (cp + 1) % 7;
                                qol_settings_->crt_preset = static_cast<CRTPreset>(cp);
                                qol_settings_->crt_params = CRTPipeline::get_preset_params(qol_settings_->crt_preset);
                                break;
                            }
                            case 1: qol_settings_->widescreen_canvas_426x240 ^= true; break;
                            case 2: qol_settings_->minimap_overlay_enabled ^= true; break;
                            case 3: qol_settings_->high_contrast_ui ^= true; break;
                            case 4: qol_settings_->screen_shake_enabled ^= true; break;
                        }
                    } else if (custom_tab_ == ConfigTab::AUDIO) {
                        switch (custom_cursor_) {
                            case 0:
                                qol_settings_->audio_mode = (qol_settings_->audio_mode == AudioMode::ENHANCED_VRC6)
                                    ? AudioMode::AUTHENTIC_CHIPTUNE : AudioMode::ENHANCED_VRC6;
                                break;
                            case 1:
                                qol_settings_->authentic_channel_stealing ^= true;
                                break;
                            case 2:
                                if (key == InputKey::LEFT) qol_settings_->master_volume = (qol_settings_->master_volume >= 5) ? qol_settings_->master_volume - 5 : 0;
                                else qol_settings_->master_volume = std::min<uint8_t>(100, qol_settings_->master_volume + 5);
                                break;
                            case 3:
                                if (key == InputKey::LEFT) qol_settings_->bgm_volume = (qol_settings_->bgm_volume >= 5) ? qol_settings_->bgm_volume - 5 : 0;
                                else qol_settings_->bgm_volume = std::min<uint8_t>(100, qol_settings_->bgm_volume + 5);
                                break;
                            case 4:
                                if (key == InputKey::LEFT) qol_settings_->sfx_volume = (qol_settings_->sfx_volume >= 5) ? qol_settings_->sfx_volume - 5 : 0;
                                else qol_settings_->sfx_volume = std::min<uint8_t>(100, qol_settings_->sfx_volume + 5);
                                break;
                        }
                    } else if (custom_tab_ == ConfigTab::GAMEPLAY) {
                        if (custom_cursor_ == 0) {
                            int p = static_cast<int>(qol_settings_->active_preset);
                            if (key == InputKey::LEFT) p = (p + 3) % 4;
                            else p = (p + 1) % 4;
                            qol_settings_->apply_preset(static_cast<GameplayPreset>(p));
                        } else {
                            qol_settings_->active_preset = GameplayPreset::CUSTOM;
                            switch (custom_cursor_) {
                                case 1:
                                    qol_settings_->retarget_mode = (qol_settings_->retarget_mode == RetargetMode::SMART_RETARGET)
                                        ? RetargetMode::AUTHENTIC_NES : RetargetMode::SMART_RETARGET;
                                    break;
                                case 2: qol_settings_->turbo_fast_forward ^= true; break;
                                case 3: qol_settings_->auto_battle_repeat_turn ^= true; break;
                                case 4: qol_settings_->enable_dash_sprint ^= true; break;
                                case 5: qol_settings_->fix_nes_spell_bugs ^= true; break;
                            }
                        }
                    } else if (custom_tab_ == ConfigTab::QOL_UI) {
                        qol_settings_->active_preset = GameplayPreset::CUSTOM;
                        switch (custom_cursor_) {
                            case 0: qol_settings_->bulk_shop_purchase ^= true; break;
                            case 1: qol_settings_->quick_restock_shortcut ^= true; break;
                            case 2: qol_settings_->one_touch_party_triage ^= true; break;
                            case 3: qol_settings_->show_active_buff_auras ^= true; break;
                            case 4: qol_settings_->inline_spell_mp_counters ^= true; break;
                            case 5: qol_settings_->shop_equip_preview ^= true; break;
                            case 6: qol_settings_->spike_tile_subtle_cues ^= true; break;
                            case 7: qol_settings_->dungeon_exit_prompt ^= true; break;
                            case 8: {
                                int s = static_cast<int>(qol_settings_->controller_prompt_style);
                                if (key == InputKey::LEFT) s = (s + 2) % 3;
                                else s = (s + 1) % 3;
                                qol_settings_->controller_prompt_style = static_cast<ControllerPromptStyle>(s);
                                break;
                            }
                            case 9: {
                                int q = static_cast<int>(qol_settings_->quicksave_mode);
                                if (key == InputKey::LEFT) q = (q + 2) % 3;
                                else q = (q + 1) % 3;
                                qol_settings_->quicksave_mode = static_cast<QuicksaveMode>(q);
                                break;
                            }
                        }
                    }
                    action = IntroAction::SOUND_SEL;
                }
            } else if (key == InputKey::START) {
                if (is_startup_wizard_) {
                    if (qol_settings_) qol_settings_->startup_wizard_completed = true;
                    state_ = IntroState::TITLE_SCREEN;
                    is_startup_wizard_ = false;
                } else {
                    state_ = IntroState::PARTY_CREATION_CLASS;
                    active_slot_ = 0;
                }
                action = IntroAction::SOUND_SEL;
            } else if (key == InputKey::CANCEL) {
                state_ = IntroState::PRESET_SELECT;
                action = IntroAction::SOUND_MOVE;
            }
            break;
        }

        case IntroState::PARTY_CREATION_CLASS: {
            if (key == InputKey::UP || key == InputKey::LEFT) {
                slots_[active_slot_].class_id = (slots_[active_slot_].class_id + 5) % 6;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN || key == InputKey::RIGHT) {
                slots_[active_slot_].class_id = (slots_[active_slot_].class_id + 1) % 6;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM || key == InputKey::START) {
                state_ = IntroState::PARTY_CREATION_NAME;
                slots_[active_slot_].name.clear();
                kb_cursor_x_ = 0;
                kb_cursor_y_ = 0;
                action = IntroAction::SOUND_SEL;
            } else if (key == InputKey::CANCEL) {
                if (active_slot_ > 0) {
                    active_slot_--;
                    action = IntroAction::SOUND_MOVE;
                } else {
                    if (qol_settings_ && qol_settings_->startup_wizard_completed) {
                        state_ = IntroState::TITLE_SCREEN;
                    } else {
                        state_ = IntroState::PRESET_SELECT;
                    }
                    action = IntroAction::SOUND_MOVE;
                }
            }
            break;
        }

        case IntroState::PARTY_CREATION_NAME: {
            if (key == InputKey::UP) {
                kb_cursor_y_ = (kb_cursor_y_ + 6) % 7;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                kb_cursor_y_ = (kb_cursor_y_ + 1) % 7;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::LEFT) {
                kb_cursor_x_ = (kb_cursor_x_ + 9) % 10;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::RIGHT) {
                kb_cursor_x_ = (kb_cursor_x_ + 1) % 10;
                action = IntroAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                char ch = get_kb_char_at(kb_cursor_x_, kb_cursor_y_);
                if (slots_[active_slot_].name.length() < 4) {
                    slots_[active_slot_].name.push_back(ch);
                    action = IntroAction::SOUND_SEL;
                }
                
                // If 4 letters have been entered, advance
                if (slots_[active_slot_].name.length() >= 4) {
                    if (active_slot_ < 3) {
                        active_slot_++;
                        state_ = IntroState::PARTY_CREATION_CLASS;
                    } else {
                        state_ = IntroState::COMPLETE;
                        action = IntroAction::START_NEW_GAME;
                    }
                }
            } else if (key == InputKey::START) {
                // Pressing START pads name with spaces if non-empty, or uses default
                if (slots_[active_slot_].name.empty()) {
                    slots_[active_slot_].name = get_class_name(slots_[active_slot_].class_id);
                    if (slots_[active_slot_].name.length() > 4) {
                        slots_[active_slot_].name = slots_[active_slot_].name.substr(0, 4);
                    }
                }
                while (slots_[active_slot_].name.length() < 4) {
                    slots_[active_slot_].name.push_back(' ');
                }
                if (active_slot_ < 3) {
                    active_slot_++;
                    state_ = IntroState::PARTY_CREATION_CLASS;
                    action = IntroAction::SOUND_SEL;
                } else {
                    state_ = IntroState::COMPLETE;
                    action = IntroAction::START_NEW_GAME;
                }
            } else if (key == InputKey::CANCEL) {
                if (!slots_[active_slot_].name.empty()) {
                    slots_[active_slot_].name.pop_back();
                    action = IntroAction::SOUND_MOVE;
                } else {
                    state_ = IntroState::PARTY_CREATION_CLASS;
                    action = IntroAction::SOUND_MOVE;
                }
            }
            break;
        }

        case IntroState::COMPLETE:
            break;
    }

    return action;
}

IntroAction IntroEngine::type_char(char ch) {
    if (state_ != IntroState::PARTY_CREATION_NAME) return IntroAction::NONE;
    if (slots_[active_slot_].name.length() >= 4) return IntroAction::NONE;

    // Search for character in the authentic on-screen 7x10 grid
    for (uint8_t r = 0; r < 7; ++r) {
        for (uint8_t c = 0; c < 10; ++c) {
            if (lut_NameInputGrid[r][c] == ch) {
                kb_cursor_x_ = c;
                kb_cursor_y_ = r;
                slots_[active_slot_].name.push_back(ch);
                
                if (slots_[active_slot_].name.length() >= 4) {
                    if (active_slot_ < 3) {
                        active_slot_++;
                        state_ = IntroState::PARTY_CREATION_CLASS;
                    } else {
                        state_ = IntroState::COMPLETE;
                        return IntroAction::START_NEW_GAME;
                    }
                }
                return IntroAction::SOUND_SEL;
            }
        }
    }
    return IntroAction::NONE;
}

GameSaveData IntroEngine::finalize_party() const {
    std::array<ClassType, 4> classes;
    std::array<std::string, 4> names;

    for (int i = 0; i < 4; ++i) {
        classes[i] = get_class_type(slots_[i].class_id);
        std::string n = slots_[i].name;
        while (!n.empty() && n.back() == ' ') n.pop_back();
        if (n.empty()) n = get_class_name(slots_[i].class_id);
        if (n.length() > 4) n = n.substr(0, 4);
        names[i] = n;
    }

    return create_new_game_party(classes, names);
}

GameSaveData IntroEngine::create_new_game_party(
    const std::array<ClassType, 4>& classes,
    const std::array<std::string, 4>& names
) {
    GameSaveData save;
    save.gold = 500; // Starting GP in NES FF1
    save.vehicle = static_cast<uint8_t>(VehicleType::WALK);
    save.cur_map = 0; // Overworld
    save.in_overworld = true;
    save.player_x = 153; // Authentic NES starting position south of Conelia
    save.player_y = 163;
    save.valid = true;

    for (int i = 0; i < 4; ++i) {
        PartyCharacter& hero = save.party[i];
        hero.name = names[i].empty() ? ("HERO" + std::to_string(i + 1)) : names[i];
        hero.char_class = classes[i];
        hero.level = 1;
        hero.exp = 0;
        hero.weapons = {0xFF, 0xFF, 0xFF, 0xFF};
        hero.armors  = {0xFF, 0xFF, 0xFF, 0xFF};
        for (auto& lvl : hero.spells) lvl = {0xFF, 0xFF, 0xFF};

        // Base NES starting stats per class from Disassembly
        switch (classes[i]) {
            case ClassType::WARRIOR:
                hero.stats = {35, 35, {0}, {0}, 10, 8, 1, 10, 5, 10, 48, 0, 10, 3, 3};
                break;
            case ClassType::THIEF:
                hero.stats = {30, 30, {0}, {0}, 5, 10, 5, 5, 15, 5, 50, 0, 5, 3, 3};
                break;
            case ClassType::BLACK_BELT:
                hero.stats = {33, 33, {0}, {0}, 5, 5, 5, 20, 5, 5, 45, 2, 2, 3, 3};
                break;
            case ClassType::RED_MAGE:
                hero.stats = {30, 30, {0}, {0}, 8, 7, 7, 6, 6, 7, 47, 0, 8, 3, 3};
                hero.stats.max_mp[0] = 2;
                hero.stats.mp[0] = 2;
                break;
            case ClassType::WHITE_MAGE:
                hero.stats = {28, 28, {0}, {0}, 5, 5, 15, 5, 5, 5, 45, 0, 5, 3, 3};
                hero.stats.max_mp[0] = 2;
                hero.stats.mp[0] = 2;
                break;
            case ClassType::BLACK_MAGE:
                hero.stats = {25, 25, {0}, {0}, 1, 7, 20, 1, 10, 5, 47, 0, 1, 3, 3};
                hero.stats.max_mp[0] = 2;
                hero.stats.mp[0] = 2;
                break;
            default:
                hero.stats = {30, 30, {0}, {0}, 5, 5, 5, 5, 5, 5, 45, 0, 5, 3, 3};
                break;
        }
    }

    return save;
}

} // namespace ff1
