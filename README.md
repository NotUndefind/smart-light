# Smart Light

Petite lampe sur batterie, pilotée par un **ESP32-C3 SuperMini** sous **ESPHome** :

- un **potentiomètre** règle l'intensité, avec une courbe adaptée à l'œil ;
- **Home Assistant** pilote la couleur et la luminosité ;
- **la dernière action gagne** : si Home Assistant change la lampe, le potentiomètre reprend la main dès qu'on le tourne franchement ;
- **blanc chaud** par défaut ;
- **mises à jour par Wi-Fi** une fois le premier flash fait.

<p align="center">
  <img src="docs/photos/lampe-allumee.png" width="32%" alt="Lampe allumée">
  <img src="docs/photos/lampe-eteinte.png" width="32%" alt="Lampe éteinte">
  <img src="docs/photos/port-usb-c.png" width="32%" alt="Port USB-C de charge">
</p>

## Matériel

| Composant | Qté | Rôle |
|---|---|---|
| ESP32-C3 SuperMini | 1 | Pilotage, Wi-Fi, mises à jour OTA |
| Anneau WS2812 8 LED (Ø32 / Ø18 mm) | 1 | Lumière |
| Résistance 330 Ω | 1 | Protection de la ligne de données (DIN) |
| Potentiomètre WH148 10 kΩ + écrou | 1 | Variateur |
| Batterie LiPo 503450 1000 mAh 3,7 V | 1 | Alimentation |
| Module TP4056 USB-C (avec protection, sorties OUT+/OUT−) | 1 | Charge et protection de la batterie |
| Aimants néodyme 5 × 2 mm | – | Fermeture du boîtier |
| *Recommandé :* petit interrupteur à glissière | 1 | Couper l'alimentation (voir [Autonomie](#autonomie)) |

## Boîtier (impression 3D)

Les fichiers sont dans [`hardware/`](hardware/) :

| Fichier | Pièce | Dimensions (mm) |
|---|---|---|
| `coque-rotative.stl` | Coque cannelée, diffuse la lumière ; on la tourne pour régler l'intensité | 90 × 90 × 73 |
| `socle.stl` | Socle : électronique, batterie, port USB-C de charge | 90 × 90 × 37 |
| `fond-aimante.stl` | Fond, fermé par les aimants 5 × 2 mm | 84 × 87 × 8 |

Imprimer en blanc (PLA ou PETG) : une matière claire et des parois fines laissent passer la lumière.

## Câblage

```mermaid
flowchart LR
    BAT["LiPo 3,7 V"] -- "+ → B+ / − → B−" --> TP["TP4056"]
    TP -- "OUT+" --> SW["Interrupteur<br/>(recommandé)"]
    SW --> V5["ESP32 5V"]
    SW --> VCC["Anneau VCC"]
    TP -- "OUT−" --> GND["GND commun<br/>ESP32 · anneau · potar"]
    G2["ESP32 GPIO2"] -- "330 Ω" --> DIN["Anneau DIN"]
    V33["ESP32 3V3"] --> P1["Potar patte de côté"]
    P2["Potar patte du milieu"] --> G3["ESP32 GPIO3"]
```

| De | Vers |
|---|---|
| LiPo + / LiPo − | TP4056 B+ / B− |
| TP4056 OUT+ | (interrupteur) → 5V de l'ESP32 et VCC de l'anneau |
| TP4056 OUT− | GND de l'ESP32, GND de l'anneau, une patte de côté du potar |
| ESP32 GPIO2 | résistance 330 Ω → DIN de l'anneau |
| ESP32 GPIO3 | patte du milieu du potar |
| ESP32 3V3 | l'autre patte de côté du potar |

La batterie se charge par la prise USB-C du **TP4056**.

> [!WARNING]
> **Ne branche pas l'USB-C de l'ESP32 quand la batterie est connectée.** La broche 5V de la SuperMini est reliée à l'USB. Selon la version de la carte, le 5V de l'USB peut remonter vers la sortie du TP4056 et la batterie. Pour le premier flash en USB, **débranche la batterie** (ou ouvre l'interrupteur). Ensuite, tout se fait par Wi-Fi.

### Bon à savoir

- **OUT+ ne donne pas 5V** mais la tension de la batterie (3,0 à 4,2 V). L'ESP32 fonctionne jusqu'à environ 3,4 V. S'il redémarre en boucle, il faut recharger.
- Le TP4056 charge à 1 A par défaut. Pour une batterie de 1000 mAh, remplacer sa résistance de réglage (1,2 kΩ) par une de 2 kΩ donne environ 580 mA, plus doux pour la batterie (optionnel).

### Autonomie

| Situation | Consommation approx. | Autonomie (1000 mAh) |
|---|---|---|
| Lampe éteinte, Wi-Fi connecté | 30 à 80 mA | ~12 à 30 h |
| Lampe à fond en blanc chaud | ~350 mA | ~3 h |

L'ESP32 reste connecté pour que Home Assistant puisse allumer la lampe, donc la batterie se vide même lampe éteinte. **Un interrupteur sur OUT+** permet de couper complètement l'alimentation.

## Installation

### 1. Outils

```bash
brew install esphome          # macOS ; sinon : pip install esphome
```

### 2. Secrets

```bash
cp esphome/secrets.example.yaml esphome/secrets.yaml
openssl rand -base64 32       # à coller dans api_key
```

Remplis le nom et le mot de passe de ton Wi-Fi. `secrets.yaml` n'est pas versionné.

### 3. Premier flash en USB (batterie débranchée)

```bash
esphome run esphome/smart-light.yaml
```

Choisis le port série de la carte. Si le flash plante (certaines SuperMini n'aiment pas le « stub » d'esptool), flashe l'image complète sans stub :

```bash
esphome compile esphome/smart-light.yaml
esptool --chip esp32c3 --no-stub -b 115200 write_flash 0x0 \
  esphome/.esphome/build/smart-light/build/firmware.factory.bin
```

### 4. Ajout à Home Assistant

Home Assistant détecte la lampe tout seul : **Paramètres → Appareils et services → Smart Light découvert**. Donne-lui la clé `api_key` de ton `secrets.yaml`.

Pour régler la couleur, allume la lampe puis clique sur son nom. La roue des couleurs apparaît dans la fenêtre de détails.

### 5. Mises à jour suivantes (Wi-Fi)

```bash
esphome run esphome/smart-light.yaml    # compile, envoie par Wi-Fi, affiche les logs
esphome logs esphome/smart-light.yaml   # logs seuls
```

La page `http://smart-light.local` permet aussi d'envoyer n'importe quel firmware `.bin` depuis un navigateur.

## Fonctionnement

| Action | Résultat |
|---|---|
| Tourner le potentiomètre | Règle la luminosité (zone morte en bas, courbe quadratique) |
| Potentiomètre à fond d'un côté ou de l'autre | Éteint / pleine puissance, toujours pris en compte |
| Changer couleur ou luminosité dans HA | HA prend la main ; le bruit du potentiomètre est ignoré |
| Tourner franchement le potentiomètre ensuite | Le potentiomètre reprend la main |
| Démarrage | Blanc chaud, luminosité selon la position du potentiomètre |

## Structure du projet

```
esphome/smart-light.yaml          firmware ESPHome (assemblage)
esphome/secrets.example.yaml      modèle des identifiants
lib/dimmer/dimmer.h               logique pure : courbe du potar, arbitrage potar / HA
test/test_dimmer/                 tests unitaires de dimmer.h
platformio.ini                    sert uniquement à lancer les tests
hardware/                         fichiers STL du boîtier
docs/photos/                      photos
```

`dimmer.h` ne dépend ni d'Arduino ni d'ESPHome : le YAML l'inclut tel quel, et il est testé sur l'ordinateur.

```bash
pio test -e native    # nécessite PlatformIO
```

## Pistes d'amélioration

- Mesurer la tension de la batterie (pont diviseur vers une entrée analogique) pour afficher son niveau dans Home Assistant.
- Mettre l'ESP32 en veille quand le potentiomètre est à 0 pour gagner en autonomie. Inconvénient : Home Assistant ne pourrait plus allumer la lampe.

## Licence

[MIT](LICENSE)
