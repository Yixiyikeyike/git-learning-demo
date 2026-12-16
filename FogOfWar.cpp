// ==========================================
//  FogOfWar.cpp
//  职责：实现迷雾/探索状态管理
// ==========================================

#include "FogOfWar.h"
#include <cstdlib>

FogOfWar::FogOfWar(const DungeonMap& map)
    : map(&map), revealed(static_cast<std::size_t>(map.getRoomCount()), false) {}

void FogOfWar::ensureSize() {
    const std::size_t roomCount =
        map ? static_cast<std::size_t>(map->getRoomCount()) : 0;
    if (revealed.size() < roomCount) {
        revealed.resize(roomCount, false);
    }
}

bool FogOfWar::isValidRoomId(int roomId) const {
    if (!map) return false;
    if (roomId < 0 || roomId >= map->getRoomCount()) return false;
    return map->getRoom(roomId) != nullptr;
}

bool FogOfWar::onPlayerEnterRoom(int roomId) {
    return revealRoom(roomId);
}

bool FogOfWar::revealRoom(int roomId) {
    if (!isValidRoomId(roomId)) return false;
    ensureSize();
    if (revealed[static_cast<std::size_t>(roomId)]) return false;
    revealed[static_cast<std::size_t>(roomId)] = true;
    return true;
}

int FogOfWar::revealWithinManhattanDistance(int centerRoomId, int manhattanDistance) {
    if (manhattanDistance < 0 || !map) return 0;

    const Room* center = map->getRoom(centerRoomId);
    if (!center) return 0;

    return revealWithinManhattanDistanceAt(center->x, center->y, manhattanDistance);
}

int FogOfWar::revealWithinManhattanDistanceAt(int centerX, int centerY,
                                             int manhattanDistance) {
    if (manhattanDistance < 0 || !map) return 0;

    ensureSize();
    int newlyRevealed = 0;
    const int roomCount = map->getRoomCount();
    for (int id = 0; id < roomCount; ++id) {
        const Room* room = map->getRoom(id);
        if (!room) continue;

        const int distance = std::abs(room->x - centerX) + std::abs(room->y - centerY);
        if (distance > manhattanDistance) continue;

        if (!revealed[static_cast<std::size_t>(id)]) {
            revealed[static_cast<std::size_t>(id)] = true;
            ++newlyRevealed;
        }
    }
    return newlyRevealed;
}

bool FogOfWar::isRoomRevealed(int roomId) const {
    if (roomId < 0 || roomId >= static_cast<int>(revealed.size())) return false;
    return revealed[static_cast<std::size_t>(roomId)];
}

int FogOfWar::getRevealedRoomCount() const {
    int count = 0;
    for (bool value : revealed) {
        if (value) ++count;
    }
    return count;
}

void FogOfWar::reset() {
    const int roomCount = map ? map->getRoomCount() : 0;
    revealed.assign(static_cast<std::size_t>(roomCount), false);
}
