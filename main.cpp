#include <fstream>
#include <string>

#include "dungeon.h"
#include "alice_bot.h"

int main(int argc, char* argv[]) {
    std::string inputFile = "in.txt";

    if (argc >= 2) {
        inputFile = argv[1];
    }

    std::ofstream fout("result.txt");

    if (!fout.is_open()) {
        return 1;
    }

    InputData input;
    std::string badLine;

    if (!readInput(inputFile, input, badLine)) {
        fout << badLine << '\n';
        return 0;
    }

    AliceBot bot(input, fout);
    bot.run();

    return 0;
}
