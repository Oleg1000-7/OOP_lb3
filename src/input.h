#ifndef INPUT_H
#define INPUT_H

#include "command.h"
#include "input_config.h"

class InputSystem {
public:
    explicit InputSystem(InputConfig& config) : config_(config) {}

    InputConfig& getConfig() { return config_; }

    Command readCommand();

    int readChoice(int count);

private:
    InputConfig& config_;

    int readKey();
    Command buildCommand(CommandType type);
};

#endif