#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <cstdint>
#include <cstring>
#include <memory>
#include <algorithm>

namespace awer {
namespace fs = std::filesystem;

#pragma pack(push, 1)
struct Header {
    char magic[4] = {'A', 'W', 'E', 'R'};
    uint16_t version = 1;
    uint16_t tps = 240;
    int64_t levelId = 0;
    uint64_t actionCount = 0;
    uint64_t reserved = 0;
};

struct Action {
    int32_t frame = 0;
    uint8_t button = 1; // 1 = Jump, 2 = Left, 3 = Right
    uint8_t down = 0;   // 1 = Press, 0 = Release
    uint8_t player2 = 0;
    uint8_t padding = 0;
};
#pragma pack(pop)

struct MacroData {
    std::string formatName = "Awer Native";
    int64_t levelId = 0;
    uint16_t tps = 240;
    std::vector<Action> actions;
};

// Удобный инструмент для чтения бинарных форматов (как в Rust std::io::Read)
class BinaryReader {
    std::ifstream m_in;
public:
    explicit BinaryReader(const fs::path& path) : m_in(path, std::ios::binary) {}
    bool ok() const { return m_in.good(); }
    void skip(size_t bytes) { m_in.seekg(bytes, std::ios::cur); }

    template <typename T>
    bool read(T& out) {
        m_in.read(reinterpret_cast<char*>(&out), sizeof(T));
        return m_in.good();
    }

    std::string readString(size_t len) {
        std::string s(len, '\0');
        m_in.read(s.data(), len);
        return m_in.good() ? s : "";
    }
};

// Базовый интерфейс для всех парсеров и конвертеров
class IMacroParser {
public:
    virtual ~IMacroParser() = default;
    virtual std::string name() const = 0;
    virtual std::string extension() const = 0; // например ".awer", ".txt", ".gdr"
    virtual bool canExport() const { return false; }
    virtual bool parse(const fs::path& path, MacroData& out) const = 0;
    virtual bool serialize(const fs::path& path, const MacroData& data) const { return false; }
};

// Глобальный реестр всех конвертеров
class ParserRegistry {
    std::vector<std::unique_ptr<IMacroParser>> m_parsers;
public:
    static ParserRegistry& get() {
        static ParserRegistry instance;
        return instance;
    }

    void add(std::unique_ptr<IMacroParser> parser) {
        m_parsers.push_back(std::move(parser));
    }

    const std::vector<std::unique_ptr<IMacroParser>>& all() const {
        return m_parsers;
    }

    const IMacroParser* findByExtension(std::string ext) const {
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        for (const auto& p : m_parsers) {
            std::string pe = p->extension();
            std::transform(pe.begin(), pe.end(), pe.begin(), ::tolower);
            if (pe == ext) return p.get();
        }
        return nullptr;
    }
};

template <typename T>
struct ParserRegistrar {
    ParserRegistrar() {
        ParserRegistry::get().add(std::make_unique<T>());
    }
};

#define REGISTER_AWER_PARSER(ParserClass) \
    static inline awer::ParserRegistrar<ParserClass> _reg_##ParserClass{}

} // namespace awer
