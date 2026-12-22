#ifndef INPUT_CONFIG_H
#define INPUT_CONFIG_H

#include "command.h"
#include <map>
#include <string>

const char* commandTypeName(CommandType type);
bool parseCommandType(const std::string& name, CommandType& out);

class InputConfig {
public:
    bool loadFromFile(const std::string& path, std::string& error);

    char getKey(CommandType type);
    CommandType getCommand(char key);

    static std::map<CommandType, char> defaultMapping();

private:
    std::map<CommandType, char> map_;
    std::map<char, CommandType> reverse_;

    void setDefaults();
};

#endif