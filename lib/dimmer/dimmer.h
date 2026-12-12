// Logique pure (sans Arduino) : tension du potar -> luminosité.
#pragma once
#include <stdint.h>

namespace dimmer {

constexpr int MV_OFF = 60;    // en dessous : lampe éteinte (zone morte)
constexpr int MV_MAX = 3000;  // l'ADC du C3 sature vers ~3,1 V
constexpr uint8_t MIN_LEVEL = 2;  // plus petite luminosité visible

// Convertit une tension en mV (0..3300) en luminosité 0..255.
// Courbe quadratique : l'œil perçoit mieux les variations à faible intensité.
inline uint8_t brightnessFromMv(int mv) {
  if (mv <= MV_OFF) return 0;
  if (mv >= MV_MAX) return 255;
  float x = float(mv - MV_OFF) / float(MV_MAX - MV_OFF);  // 0..1
  int level = MIN_LEVEL + int(x * x * (255 - MIN_LEVEL) + 0.5f);
  return level > 255 ? 255 : uint8_t(level);
}

// Applique une luminosité à une composante de couleur (0..255).
inline uint8_t scale(uint8_t channel, uint8_t level) {
  return uint8_t((uint16_t(channel) * level + 127) / 255);
}

constexpr uint8_t HYSTERESIS = 1;  // bruit de l'ADC ignoré quand le potar a la main
constexpr uint8_t TAKEOVER = 8;    // mouvement net requis pour reprendre la main

// Potar vs commande extérieure (Home Assistant) : la dernière action gagne.
// update() reçoit la luminosité voulue par le potar et le niveau actuel de la
// lampe (0 si éteinte). Renvoie true si le potar doit être appliqué.
// Si le niveau actuel diffère du dernier niveau posé par le potar, c'est que
// quelqu'un d'autre l'a changé : il faut alors un mouvement net (> TAKEOVER).
struct PotControl {
  int last = -1;  // dernier niveau appliqué par le potar (-1 : jamais)

  bool update(uint8_t target, uint8_t current) {
    if (last < 0) return apply(target);
    int delta = target > last ? target - last : last - target;
    bool edge = (target == 0 || target == 255) && target != last;
    bool external = current != last;
    if (edge || delta > (external ? TAKEOVER : HYSTERESIS)) return apply(target);
    return false;
  }

 private:
  bool apply(uint8_t target) {
    last = target;
    return true;
  }
};

}  // namespace dimmer
