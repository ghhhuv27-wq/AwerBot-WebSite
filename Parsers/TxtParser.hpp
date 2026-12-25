#pragma once
#include "ParserAPI.hpp"
#include <sstream>

namespace awer {

// Пример конвертера текстового формата (.txt):
// Каждая строка: <frame> <down: 1/0> [button: 1..3] [player2: 1/0]
class TxtMacroParser : public IMacroParser {
public:
    std::string name() const override { return "Plain Text (.txt)"; }
    std::string extension() const override { return ".txt"; }
    bool canExport() const override { return true; }

    bool parse(const fs::path& path, MacroData& out) const override {
        std::ifstream in(path);
        if (!in) return false;

        out.formatName = name();
        out.tps = 240;
        out.actions.clear();

        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ss(line);
            int32_t frame = 0;
            int down = 0;
            int button = 1;
            int player2 = 0;

            if (ss >> frame >> down) {
                ss >> button >> player2;
                Action act;
                act.frame = frame;
                act.down = (down != 0) ? 1 : 0;
                act.button = static_cast<uint8_t>(std::clamp(button, 1, 3));
                act.player2 = (player2 != 0) ? 1 : 0;
                out.actions.push_back(act);
            }
        }
        return !out.actions.empty();
    }

    bool serialize(const fs::path& path, const MacroData& data) const override {
        std::ofstream out(path, std::ios::trunc);
        if (!out) return false;
        out << "# AwerBot Plain Text Macro (240 TPS)\n";
        out << "# Format: frame down button player2\n";
        for (const auto& act : data.actions) {
            out << act.frame << " "
                << static_cast<int>(act.down) << " "
                << static_cast<int>(act.button) << " "
                << static_cast<int>(act.player2) << "\n";
        }
        return out.good();
    }
};

REGISTER_AWER_PARSER(TxtMacroParser);

} // namespace awer
