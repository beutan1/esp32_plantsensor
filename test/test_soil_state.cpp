#include "../include/soil_state.h"
#include <cassert>

int main() {
  const float dry = 30, wet = 70, margin = 5;
  assert(nextSoilState(SoilState::Normal, 29, dry, wet, margin) == SoilState::Dry);
  assert(nextSoilState(SoilState::Dry, 34, dry, wet, margin) == SoilState::Dry);
  assert(nextSoilState(SoilState::Dry, 35, dry, wet, margin) == SoilState::Normal);
  assert(nextSoilState(SoilState::Normal, 71, dry, wet, margin) == SoilState::Wet);
  assert(nextSoilState(SoilState::Wet, 66, dry, wet, margin) == SoilState::Wet);
  assert(nextSoilState(SoilState::Wet, 65, dry, wet, margin) == SoilState::Normal);
  assert(nextSoilState(SoilState::Dry, 71, dry, wet, margin) == SoilState::Wet);
  assert(nextSoilState(SoilState::Wet, 29, dry, wet, margin) == SoilState::Dry);
}
