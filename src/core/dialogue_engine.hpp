#ifndef DIALOGUE_ENGINE_HPP
#define DIALOGUE_ENGINE_HPP

#include <vector>
#include <string>

namespace ff1 {

class DialogueEngine {
public:
    DialogueEngine() = default;
    ~DialogueEngine() = default;

    void start_dialogue(const std::string& text);
    bool advance_dialogue();
    void close_dialogue();

    bool is_active() const { return active_; }
    std::string get_current_page_text() const;
    bool has_next_page() const;
    int get_current_page() const { return current_page_; }
    int get_total_pages() const { return static_cast<int>(pages_.size()); }

private:
    bool active_ = false;
    int current_page_ = 0;
    std::vector<std::string> pages_;
};

} // namespace ff1

#endif // DIALOGUE_ENGINE_HPP
