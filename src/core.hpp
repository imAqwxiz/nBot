#pragma once
#include "../shared/nbm.hpp"
#include <filesystem>

namespace nbot {

enum class Mode { Idle, Recording, Playing };

class Engine {
public:
    static Engine& get();
    void setDirectory(std::filesystem::path dir);
    bool record(const std::string& name);
    bool play(const std::string& name);
    void stop();  // saves if recording
    bool save();
    std::vector<std::string> list() const;
    bool inspect(const std::string& name, nbm::Macro& out);

    // game hooks
    void onInput(std::uint32_t frame, int button, bool player1, bool down);
    void onReset(std::uint32_t frame);
    bool next(std::uint32_t frame, nbm::Event& out);

    Mode mode() const { return m_mode; }
    std::uint32_t frame() const { return m_frame; }
    std::size_t inputs() const { return m_macro.events.size(); }
    std::string const& status() const { return m_status; }
    void setLevel(int id) { m_macro.levelId = id; }

private:
    std::filesystem::path path(const std::string& name) const;
    std::filesystem::path m_dir;
    std::string m_name, m_status;
    nbm::Macro m_macro;
    Mode m_mode = Mode::Idle;
    std::size_t m_index = 0;
    std::uint32_t m_frame = 0;
};

std::string cleanName(const std::string& name);

}
