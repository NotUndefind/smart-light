# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Projet

Lampe connectée sur batterie, **ESP32-C3 SuperMini** sous **ESPHome** : un potentiomètre (GPIO 3) règle l'intensité d'un anneau de 8 WS2812 (GPIO 2), Home Assistant pilote couleur et luminosité. Blanc chaud par défaut. Voir README.md pour le matériel et le câblage.

## Commandes

```bash
esphome config esphome/smart-light.yaml   # valider
esphome run esphome/smart-light.yaml      # compiler + flasher (Wi-Fi) + logs
esphome logs esphome/smart-light.yaml     # logs seuls
pio test -e native                        # tests unitaires de lib/dimmer (Unity)
```

## Configuration

- `esphome/secrets.yaml` (non versionné, copie de `secrets.example.yaml`) : `wifi_ssid`, `wifi_pass`, `api_key`. La clé `api_key` chiffre aussi l'OTA.
- Puissance Wi-Fi réduite (`output_power: 8.5dB`) volontairement : contournement du défaut d'antenne de la SuperMini.
- Flash USB : le stub esptool plante sur certaines cartes → `esptool --no-stub` avec `firmware.factory.bin`.

## Architecture

- `lib/dimmer/dimmer.h` — **logique pure, sans Arduino ni ESPHome** (header-only) : conversion mV → luminosité (zone morte, courbe quadratique, niveau min visible) et `PotControl` (potar vs HA, la dernière action gagne). Seul code testé (`test/test_dimmer`). Toute nouvelle logique métier va ici.
- `esphome/smart-light.yaml` — assemblage uniquement : inclut `dimmer.h` tel quel, lit l'ADC (lissage exponentiel), applique via une lambda. `gamma_correct: 1.0` car la courbe est dans `dimmer.h`.
- `platformio.ini` — ne sert qu'à l'env `native` des tests.

## Conventions

- Commentaires, messages et README en français.
- Images du dépôt : PNG compressés.
