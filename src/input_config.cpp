#include "input_config.h"
#include <fstream>
#include <cctype>

static const std::pair<CommandType, const char*> kCommandNames[] = {
    {CommandType::MOVE,       "move"},
    {CommandType::CAST,       "cast"},
    {CommandType::USE_ITEM,   "use"},
    {CommandType::SHOW_ITEMS, "items"},
    {CommandType::HIGHLIGHT,  "highlight"},
    {CommandType::SAVE,       "save"},
    {CommandType::LOAD,       "load"},
    {CommandType::HELP,       "help"},
    {CommandType::EXIT,       "exit"},
};

const char* commandTypeName(CommandType type) {
    for (auto& [t, n] : kCommandNames) if (t == type) return n;
    return "?";
}

bool parseCommandType(const std::string& name, CommandType& out) {
    for (auto& [t, n] : kCommandNames) if (name == n) { out = t; return true; }
    return false;
}

std::map<CommandType, char> InputConfig::defaultMapping() {
    return {
        {CommandType::MOVE,       'w'},
        {CommandType::CAST,       'c'},
        {CommandType::USE_ITEM,   'u'},
        {CommandType::SHOW_ITEMS, 'i'},
        {CommandType::HIGHLIGHT,  't'},
        {CommandType::SAVE,       's'},
        {CommandType::LOAD,       'l'},
        {CommandType::HELP,       '?'},
        {CommandType::EXIT,       'q'},
    };
}

void InputConfig::setDefaults() {
    map_ = defaultMapping();
    reverse_.clear();
    for (auto& [type, key] : map_) reverse_[key] = type;
}

static void trim(std::string& s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(0, 1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())))  s.pop_back();
}

bool InputConfig::loadFromFile(const std::string& path, std::string& error) {
    std::ifstream in(path);
    if (!in) {
        setDefaults();
        error = "Cannot open '" + path + "', using default controls";
        return false;
    }

    std::map<CommandType, char> temp;
    std::map<char, CommandType> rev;

    std::string line; int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        auto hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        trim(line);
        if (line.empty()) continue;

        auto eq = line.find('=');
        if (eq == std::string::npos) {
            setDefaults(); error = "Line " + std::to_string(lineNo) + ": missing '='; using defaults";
            return false;
        }
        std::string name = line.substr(0, eq), keyStr = line.substr(eq + 1);
        trim(name); trim(keyStr);

        CommandType type;
        if (!parseCommandType(name, type)) {
            setDefaults(); error = "Unknown command '" + name + "'; using defaults"; return false;
        }
        if (keyStr.size() != 1) {
            setDefaults(); error = "Key for '" + name + "' must be single char; using defaults"; return false;
        }
        char key = keyStr[0];
        if (temp.count(type)) {
            setDefaults(); error = "Command '" + name + "' defined multiple times; using defaults"; return false;
        }
        if (rev.count(key)) {
            setDefaults(); error = "Key '" + keyStr + "' assigned to multiple commands; using defaults"; return false;
        }
        temp[type] = key;
        rev[key] = type;
    }

    for (auto& [type, _] : defaultMapping()) {
        if (!temp.count(type)) {
            setDefaults();
            error = std::string("Command '") + commandTypeName(type) + "' not mapped; using defaults";
            return false;
        }
    }

    map_ = temp; reverse_ = rev; error.clear();
    return true;
}

char InputConfig::getKey(CommandType type) {
    auto it = map_.find(type);
    return it == map_.end() ? 0 : it->second;
}
CommandType InputConfig::getCommand(char key) {
    auto it = reverse_.find(key);
    return it == reverse_.end() ? CommandType::INVALID : it->second;
}