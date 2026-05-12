#include <fstream>
#include <string>

int main(int argc, char* argv[]) {
    std::string inputFile = "in.txt";

    if (argc >= 2) {
        inputFile = argv[1];
    }

    std::ifstream fin(inputFile);
    std::ofstream fout("result.txt");

    if (!fout.is_open()) {
        return 1;
    }

    if (!fin.is_open()) {
        fout << inputFile << '\n';
        return 0;
    }

    fout << "result 0 0 0 0 0\n";

    return 0;
}
