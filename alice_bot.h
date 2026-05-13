#ifndef ALICE_BOT_H
#define ALICE_BOT_H

#include <ostream>

#include "dungeon.h"

class AliceBot {
private:
    InputData input;
    std::ostream& out;

public:
    AliceBot(const InputData& data, std::ostream& output)
        : input(data), out(output) {
    }

    void run() {

        out << "result 0 0 0 0 0\n";
    }
};

#endif
