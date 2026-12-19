// ==========================================
//  StatusEffect.cpp
// ==========================================

#include "StatusEffect.h"
#include <utility>

StatusEffect::StatusEffect(std::string statusId, std::string statusName)
    : id(std::move(statusId)), name(std::move(statusName)) {}
