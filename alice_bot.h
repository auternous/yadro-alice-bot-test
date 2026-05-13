#ifndef ALICE_BOT_H
#define ALICE_BOT_H

#include <algorithm>
#include <array>
#include <ostream>
#include <queue>
#include <vector>

#include "dungeon.h"

class AliceBot {
private:
    Dungeon dungeon;
    std::ostream& out;

    int currentRoom = 0;
    int food = 0;

    std::vector<bool> visited;
    std::vector<std::array<bool, RESOURCE_COUNT>> collected;
    std::vector<int> collectCountInRoom;

    std::array<int, RESOURCE_COUNT> collectedTotal{};
    int totalValue = 0;

    std::array<int, RESOURCE_COUNT> values{};

public:
    AliceBot(const InputData& input, std::ostream& output)
        : dungeon(input.dungeon), out(output) {
        food = input.food;

        values = BASE_VALUES;

        // По условию задания ценность целевого ресурса в подземелье увеличивается вдвое.
        // Например, если во входных данных указано "6 gems", то gems является целевым
        // ресурсом, и его ценность считается не 23, а 46.
        // Поэтому итоговая ценность в примере считается так:
        // gold: 4 * 11 = 44
        // gems: 3 * 46 = 138
        // total: 44 + 138 = 182
        //
        // В PDF-примере указан результат 93, но это значение не совпадает с таблицей
        values[input.targetResource] *= 2;

        int roomCount = dungeon.n + 1;

        visited.assign(roomCount, false);
        collected.assign(roomCount, {false, false, false, false});
        collectCountInRoom.assign(roomCount, 0);
        collectedTotal = {0, 0, 0, 0};

        currentRoom = 0;
        visited[0] = true;
    }

    void run() {
        explorationPhase();
        printResult();
    }

private:
    void explorationPhase() {
        int explorationLimit = food / 2;
        int spent = 0;

        while (spent < explorationLimit) {
            int nextRoom = chooseNextRoomForExploration();

            if (nextRoom == -1 || food <= 0) {
                break;
            }

            goTo(nextRoom, true);
            spent++;

            collectBestResourceInExploration(spent, explorationLimit);
        }
    }

    void returnPhase() {
        while (currentRoom != 0) {
            std::vector<int> path = shortestPathToStart();

            if (path.size() < 2) {
                break;
            }

            int distanceToStart = static_cast<int>(path.size()) - 1;

            collectExtraResourcesOnReturn(distanceToStart);

            int nextRoom = path[1];

            if (food <= 0) {
                break;
            }

            goTo(nextRoom, nextRoom != 0);
        }
    }

    int chooseNextRoomForExploration() {
        for (int neighbor : dungeon.rooms[currentRoom].neighbors) {
            if (!visited[neighbor]) {
                return neighbor;
            }
        }

        return firstStepToNearestUnvisitedRoom();
    }

    int firstStepToNearestUnvisitedRoom() {
        int roomCount = dungeon.n + 1;

        std::vector<int> distance(roomCount, -1);
        std::vector<int> parent(roomCount, -1);
        std::queue<int> q;

        distance[currentRoom] = 0;
        q.push(currentRoom);

        int bestTarget = -1;
        int bestDistance = -1;

        while (!q.empty()) {
            int room = q.front();
            q.pop();

            for (int neighbor : dungeon.rooms[room].neighbors) {
                if (!visited[neighbor]) {
                    int candidateDistance = distance[room] + 1;

                    if (
                        bestTarget == -1 ||
                        candidateDistance < bestDistance ||
                        (candidateDistance == bestDistance && neighbor < bestTarget)
                    ) {
                        bestTarget = neighbor;
                        bestDistance = candidateDistance;
                        parent[neighbor] = room;
                    }
                } else if (distance[neighbor] == -1) {
                    distance[neighbor] = distance[room] + 1;
                    parent[neighbor] = room;
                    q.push(neighbor);
                }
            }
        }

        if (bestTarget == -1) {
            return -1;
        }

        std::vector<int> path;
        int room = bestTarget;

        while (room != -1) {
            path.push_back(room);

            if (room == currentRoom) {
                break;
            }

            room = parent[room];
        }

        std::reverse(path.begin(), path.end());

        if (path.size() < 2) {
            return -1;
        }

        return path[1];
    }

    std::vector<int> shortestPathToStart() {
        int roomCount = dungeon.n + 1;

        std::vector<int> distance(roomCount, -1);
        std::vector<int> parent(roomCount, -1);
        std::queue<int> q;

        distance[currentRoom] = 0;
        q.push(currentRoom);

        while (!q.empty()) {
            int room = q.front();
            q.pop();

            if (room == 0) {
                break;
            }

            for (int neighbor : dungeon.rooms[room].neighbors) {
                if (!visited[neighbor] || distance[neighbor] != -1) {
                    continue;
                }

                distance[neighbor] = distance[room] + 1;
                parent[neighbor] = room;
                q.push(neighbor);
            }
        }

        std::vector<int> path;

        if (distance[0] == -1) {
            return path;
        }

        int room = 0;

        while (room != -1) {
            path.push_back(room);

            if (room == currentRoom) {
                break;
            }

            room = parent[room];
        }

        std::reverse(path.begin(), path.end());
        return path;
    }

    int bestResourceInRoom(int room) const {
        int best = -1;

        for (int i = 0; i < RESOURCE_COUNT; ++i) {
            if (collected[room][i]) {
                continue;
            }

            if (dungeon.rooms[room].resources[i] <= 0) {
                continue;
            }

            if (best == -1 || values[i] > values[best]) {
                best = i;
            }
        }

        return best;
    }

    int collectCost(int room) const {
        if (collectCountInRoom[room] == 0) {
            return 0;
        }

        return 1;
    }

    void collectBestResourceInExploration(int& spent, int explorationLimit) {
        int resource = bestResourceInRoom(currentRoom);

        if (resource == -1) {
            return;
        }

        int cost = collectCost(currentRoom);

        if (food < cost || spent + cost > explorationLimit) {
            return;
        }

        collectResource(currentRoom, resource, cost);
        spent += cost;
    }

    void collectExtraResourcesOnReturn(int distanceToStart) {
        while (true) {
            int resource = bestResourceInRoom(currentRoom);

            if (resource == -1) {
                break;
            }

            int cost = collectCost(currentRoom);
            int extraFood = food - distanceToStart;

            if (cost > 0 && extraFood <= 0) {
                break;
            }

            if (cost == 0 && food < distanceToStart) {
                break;
            }

            if (food < cost) {
                break;
            }

            collectResource(currentRoom, resource, cost);
        }
    }

    void goTo(int room, bool needState) {
        food--;
        currentRoom = room;
        visited[room] = true;

        out << "go " << room << '\n';

        if (needState) {
            printState(room);
        }
    }

    void collectResource(int room, int resource, int cost) {
        food -= cost;

        collected[room][resource] = true;
        collectCountInRoom[room]++;

        collectedTotal[resource] += dungeon.rooms[room].resources[resource];
        totalValue += dungeon.rooms[room].resources[resource] * values[resource];

        out << "collect " << RESOURCE_NAMES[resource] << '\n';
        printState(room);
    }

    void printState(int room) {
        out << "state " << room;

        for (int i = 0; i < RESOURCE_COUNT; ++i) {
            out << ' ';

            if (collected[room][i]) {
                out << '_';
            } else {
                out << dungeon.rooms[room].resources[i];
            }
        }

        out << '\n';
    }

    void printResult() {
        out << "result";

        for (int i = 0; i < RESOURCE_COUNT; ++i) {
            out << ' ' << collectedTotal[i];
        }

        out << ' ' << totalValue << '\n';
    }
};

#endif
