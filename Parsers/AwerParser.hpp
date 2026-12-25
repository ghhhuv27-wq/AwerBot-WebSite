#pragma once
#include "ParserAPI.hpp"

namespace awer {

class AwerBinaryParser : public IMacroParser {
public:
    std::string name() const override { return "Awer Native (.awer)"; }
    std::string extension() const override { return ".awer"; }
    bool canExport() const override { return true; }

    bool parse(const fs::path& path, MacroData& out) const override {
        BinaryReader reader(path);
        if (!reader.ok()) return false;

        Header header;
        if (!reader.read(header)) return false;
        if (std::memcmp(header.magic, "AWER", 4) != 0 || header.version != 1) {
            return false;
        }

        std::vector<Action> loaded(header.actionCount);
        for (uint64_t i = 0; i < header.actionCount; ++i) {
            if (!reader.read(loaded[i])) return false;
        }

        out.formatName = name();
        out.levelId = header.levelId;
        out.tps = header.tps;
        out.actions = std::move(loaded);
        return true;
    }

    bool serialize(const fs::path& path, const MacroData& data) const override {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out) return false;

        Header header;
        header.levelId = data.levelId;
        header.tps = data.tps;
        header.actionCount = data.actions.size();

        out.write(reinterpret_cast<const char*>(&header), sizeof(Header));
        if (!data.actions.empty()) {
            out.write(reinterpret_cast<const char*>(data.actions.data()), data.actions.size() * sizeof(Action));
        }
        return out.good();
    }
};

REGISTER_AWER_PARSER(AwerBinaryParser);

} // namespace awer
