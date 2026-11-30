#pragma once

enum class SoilState { Normal, Dry, Wet };

inline SoilState nextSoilState(SoilState current, float moisture,
                               float dry, float wet, float hysteresis) {
  if (moisture < dry)
    return SoilState::Dry;
  if (moisture > wet)
    return SoilState::Wet;
  if (current == SoilState::Dry && moisture < dry + hysteresis)
    return SoilState::Dry;
  if (current == SoilState::Wet && moisture > wet - hysteresis)
    return SoilState::Wet;
  return SoilState::Normal;
}

inline const char* soilStateText(SoilState state) {
  switch (state) {
  case SoilState::Dry: return "dry";
  case SoilState::Wet: return "wet";
  default: return "normal";
  }
}
