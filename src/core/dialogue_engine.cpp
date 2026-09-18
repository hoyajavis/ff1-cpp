#include "dialogue_engine.hpp"

namespace ff1 {

void DialogueEngine::start_dialogue(const std::string& text) {
    pages_.clear();
    current_page_ = 0;
    if (text.empty()) {
        active_ = false;
        return;
    }

    // Split text into lines by '\n' and word wrap if line > 26 chars
    std::vector<std::string> lines;
    std::string cur_line;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '\n') {
            lines.push_back(cur_line);
            cur_line.clear();
        } else {
            cur_line += c;
            if (cur_line.size() >= 26 && i + 1 < text.size() && text[i + 1] != '\n') {
                size_t space_pos = cur_line.find_last_of(' ');
                if (space_pos != std::string::npos && space_pos > 10) {
                    lines.push_back(cur_line.substr(0, space_pos));
                    cur_line = cur_line.substr(space_pos + 1);
                } else {
                    lines.push_back(cur_line);
                    cur_line.clear();
                }
            }
        }
    }
    if (!cur_line.empty()) {
        lines.push_back(cur_line);
    }
    if (lines.empty()) {
        lines.push_back("");
    }

    // Group into 4-line pages (authentic NES 4-line dialogue box)
    for (size_t i = 0; i < lines.size(); i += 4) {
        std::string page;
        for (size_t j = 0; j < 4 && (i + j) < lines.size(); ++j) {
            if (j > 0) page += "\n";
            page += lines[i + j];
        }
        pages_.push_back(page);
    }

    active_ = !pages_.empty();
}

bool DialogueEngine::advance_dialogue() {
    if (!active_) return false;
    current_page_++;
    if (current_page_ >= static_cast<int>(pages_.size())) {
        active_ = false;
        current_page_ = 0;
        return false;
    }
    return true;
}

void DialogueEngine::close_dialogue() {
    active_ = false;
    current_page_ = 0;
}

std::string DialogueEngine::get_current_page_text() const {
    if (!active_ || current_page_ >= static_cast<int>(pages_.size())) {
        return "";
    }
    return pages_[current_page_];
}

bool DialogueEngine::has_next_page() const {
    return active_ && (current_page_ + 1 < static_cast<int>(pages_.size()));
}

} // namespace ff1
