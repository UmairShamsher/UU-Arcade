#ifndef ACHIEVEMENTS_H
#define ACHIEVEMENTS_H

// ---------------------------------------------------------------------
//  Player level and XP, worked out from the points in a PlayerNode.
// ---------------------------------------------------------------------

#include "PlayerList.h"

inline int playerLevel(PlayerNode *p) { return 1 + PlayerList::points(p) / 100; }
inline int levelProgress(PlayerNode *p) { return PlayerList::points(p) % 100; }   // 0..99

#endif
