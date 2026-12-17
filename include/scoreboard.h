#pragma once

#include "trainer.h"

namespace scoreboard {
void begin();
void update(const trainer::Trainer& session, uint32_t now);
}
