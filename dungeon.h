#ifndef DUNGEON_H
#define DUNGEON_H

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

const int RESOURCE_COUNT = 4;

const std::array<std::string, RESOURCE_COUNT> RESOURCE_NAMES = {
    "iron", "gold", "gems", "exp"
};

const std::array<int, RESOURCE_COUNT> BASE_VALUES = {
    7, 11, 23, 1
};

struct Room {
    int id = -1;
    std::vector<int> neighbors;
    std::array<int, RESOURCE_COUNT> resources{};
};

struct Dungeon {
    int n = 0;
    std::vector<Room> rooms;
};

struct InputData {
    Dungeon dungeon;
    int food = 0;
    int targetResource = -1;
};

inline int resourceIndexByName(const std::string& name) {
    for (int i = 0; i < RESOURCE_COUNT; ++i) {
        if (RESOURCE_NAMES[i] == name) {
            return i;
        }
    }

    return -1;
}

inline bool isStrictInteger(const std::string& text) {
    if (text.empty()) {
        return false;
    }

    for (char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }

    return true;
}

inline bool parseInt(const std::string& text, int& value) {
    if (!isStrictInteger(text)) {
        return false;
    }

    try {
        size_t pos = 0;
        long long parsed = std::stoll(text, &pos);

        if (pos != text.size()) {
            return false;
        }

        if (parsed < 0 || parsed > 1000000) {
            return false;
        }

        value = static_cast<int>(parsed);
        return true;
    } catch (...) {
        return false;
    }
}

inline bool parseSingleNumberLine(const std::string& line, int& value) {
    std::stringstream ss(line);
    std::string token;
    std::string extra;

    if (!(ss >> token)) {
        return false;
    }

    if (ss >> extra) {
        return false;
    }

    return parseInt(token, value);
}

inline bool splitNeighbors(
    const std::string& text,
    int n,
    std::vector<int>& neighbors
) {
    if (text.empty()) {
        return false;
    }

    std::string current;
    std::set<int> used;

    for (char c : text) {
        if (c == ',') {
            if (current.empty()) {
                return false;
            }

            int value = 0;

            if (!parseInt(current, value) || value < 0 || value > n || used.count(value)) {
                return false;
            }

            neighbors.push_back(value);
            used.insert(value);
            current.clear();
        } else {
            current.push_back(c);
        }
    }

    if (current.empty()) {
        return false;
    }

    int value = 0;

    if (!parseInt(current, value) || value < 0 || value > n || used.count(value)) {
        return false;
    }

    neighbors.push_back(value);
    std::sort(neighbors.begin(), neighbors.end());

    return true;
}

inline bool parseRoomLine(const std::string& line, int n, Room& room) {
    std::stringstream ss(line);
    std::vector<std::string> tokens;
    std::string token;

    while (ss >> token) {
        tokens.push_back(token);
    }

    if (tokens.size() != 6) {
        return false;
    }

    int id = 0;

    if (!parseInt(tokens[0], id) || id < 0 || id > n) {
        return false;
    }

    std::vector<int> neighbors;

    if (!splitNeighbors(tokens[1], n, neighbors)) {
        return false;
    }

    std::array<int, RESOURCE_COUNT> resources{};

    for (int i = 0; i < RESOURCE_COUNT; ++i) {
        int amount = 0;

        if (!parseInt(tokens[i + 2], amount) || amount < 0 || amount > 255) {
            return false;
        }

        resources[i] = amount;
    }

    room.id = id;
    room.neighbors = neighbors;
    room.resources = resources;

    return true;
}

inline bool parseFinalLine(const std::string& line, int& food, int& targetResource) {
    std::stringstream ss(line);
    std::string foodToken;
    std::string resourceToken;
    std::string extra;

    if (!(ss >> foodToken >> resourceToken)) {
        return false;
    }

    if (ss >> extra) {
        return false;
    }

    int parsedFood = 0;

    if (!parseInt(foodToken, parsedFood) || parsedFood < 2 || parsedFood > 255) {
        return false;
    }

    int resource = resourceIndexByName(resourceToken);

    if (resource == -1) {
        return false;
    }

    food = parsedFood;
    targetResource = resource;

    return true;
}

inline void makeGraphUndirected(Dungeon& dungeon) {
    int roomCount = dungeon.n + 1;
    std::vector<std::set<int>> edges(roomCount);

    for (int i = 0; i < roomCount; ++i) {
        for (int neighbor : dungeon.rooms[i].neighbors) {
            edges[i].insert(neighbor);
            edges[neighbor].insert(i);
        }
    }

    for (int i = 0; i < roomCount; ++i) {
        dungeon.rooms[i].neighbors.assign(edges[i].begin(), edges[i].end());
    }
}

inline bool readInput(const std::string& filename, InputData& input, std::string& badLine) {
    std::ifstream fin(filename);

    if (!fin.is_open()) {
        badLine = filename;
        return false;
    }

    std::string line;
    int n = 0;

    if (!std::getline(fin, line)) {
        badLine = "";
        return false;
    }

    if (!parseSingleNumberLine(line, n) || n < 1 || n > 255) {
        badLine = line;
        return false;
    }

    input.dungeon.n = n;
    input.dungeon.rooms.assign(n + 1, Room());

    std::vector<bool> seen(n + 1, false);

    for (int i = 0; i < n + 1; ++i) {
        if (!std::getline(fin, line)) {
            badLine = "";
            return false;
        }

        Room room;

        if (!parseRoomLine(line, n, room)) {
            badLine = line;
            return false;
        }

        if (seen[room.id]) {
            badLine = line;
            return false;
        }

        seen[room.id] = true;
        input.dungeon.rooms[room.id] = room;
    }

    for (int id = 0; id <= n; ++id) {
        if (!seen[id]) {
            badLine = "";
            return false;
        }
    }

    makeGraphUndirected(input.dungeon);

    if (!std::getline(fin, line)) {
        badLine = "";
        return false;
    }

    if (!parseFinalLine(line, input.food, input.targetResource)) {
        badLine = line;
        return false;
    }

    std::string extraLine;

    if (std::getline(fin, extraLine) && !extraLine.empty()) {
        badLine = extraLine;
        return false;
    }

    return true;
}

#endif
