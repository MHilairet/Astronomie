# DIY StarFi WiFi Adapter for iOptron GEM45G

## 🌍 Language / Langue

- 🇫🇷 [Version française](#-version-française)
- 🇬🇧 [English version](#-english-version)

---

# 🇫🇷 Version française

[⬆️ Retour au sommaire / Back to top](#-language--langue)

---

## 1. Description

Ce projet consiste en la réalisation d'une carte électronique compacte basée sur un module **Wemos D1 Mini R2 (ESP8266)**, alimenté à partir d'une tension continue d'environ 12 V fournie par la monture, via un convertisseur DC/DC 12 V vers 5 V.

La carte dispose de deux interfaces UART (RX/TX). La première est reliée au connecteur iPort de la monture iOptron via un connecteur JST-PH 2.0 à 4 broches. La seconde est accessible via le port USB de l'ESP8266.

**Paramètres de communication :**

| Interface | Débit | Type |
|---|---:|---|
| Carte ↔ Monture | 9600 bauds | UART logiciel |
| Carte ↔ PC | 115200 bauds | UART matériel via USB |

## 2. Caractéristiques principales

### 2.1 Alimentation

- Entrée : 12 VDC nominal.
- Convertisseur DC/DC : TPS54202.
- Tension de sortie : 5 VDC.
- Alimentation du Wemos D1 Mini R2.

### 2.2 Interface UART vers la monture

Connecteur JST-PH 2.0 à 4 broches :

| Broche | Signal |
|---|---|
| 1 | GND |
| 2 | RX ESP8266 |
| 3 | TX ESP8266 |
| 4 | +12 V |

**Protection des lignes RX et TX :**

- Résistances série de 220 Ω.
- Diode TVS PESD3V3S1BA pour la protection contre les décharges électrostatiques (ESD).

## 3. Schéma électronique

![Electronic schematic](SCH_Schematic.png)

## 4. Liste des composants (BOM)

| Désignation | Quantité | Référence |
|---|---:|---|
| U1 | 1 | S4B-PH-K-S(LF)(SN) |
| U2 | 1 | Wemos D1 Mini R2 |
| U4 | 1 | TPS54202DDCR |
| C1, C6 | 2 | 10 µF |
| C2, C3 | 2 | 100 nF |
| C4 | 1 | 100 pF |
| C5 | 1 | 22 µF |
| PESD3V3S1BA | 1 | PESD3V3S1BA |
| D3 | 1 | SS14 |
| L1 | 1 | 10 µH |
| R1, R2 | 2 | 220 Ω |
| R3 | 1 | 110 kΩ |
| R4 | 1 | 15 kΩ |

## 5. Conception du PCB

### Vue 2D

![PCB 2D](2D_PCB.png)

### Vues 3D

![PCB 3D Front](3D_PCB_1.png)

![PCB 3D Back](3D_PCB_2.png)

### Routage du PCB

![PCB Layout](PCB_1.png)

## 6. Photos du prototype

![DIY StarFi WiFi Board](1000086925.jpg)

## 7. Dimensions du PCB

| Paramètre | Dimension |
|---|---:|
| Largeur | 48,77 mm |
| Profondeur | 28,70 mm |

## 8. Boîtier

Dimensions du boîtier : à venir.

| Paramètre | Dimension |
|---|---|
| Largeur | À définir |
| Profondeur | À définir |
| Hauteur | À définir |

## 9. Fichiers du projet

| Fichier | Description |
|---|---|
| `StarFi_USB_5.ino` | Firmware ESP8266 |
| `SCH_Schematic.png` | Schéma électronique |
| `2D_PCB.png` | Vue 2D du PCB |
| `3D_PCB_1.png` | Vue 3D du PCB |
| `3D_PCB_2.png` | Vue 3D complémentaire |
| `PCB_1.png` | Routage du PCB |

Code OpenSCAD du boîtier : à venir.

## 10. Fonctionnement

La carte permet de connecter simultanément la monture :

- À un PC via USB.
- À un smartphone ou une tablette via WiFi.

Les deux interfaces peuvent ainsi être utilisées simultanément pour piloter la monture.

## 11. Remerciements

Un grand merci à **Michele Bergo** ([GitHub](https://github.com/michelebergo)) pour son aide précieuse dans la conception de l'alimentation et du PCB.

---

# 🇬🇧 English Version


[⬆️ Back to language selection](#-language--langue)


## 1. Description

This project involves the design and construction of a compact electronic board based on a **Wemos D1 Mini R2 (ESP8266)** module, powered by an approximately 12 V DC supply provided by the mount through a 12 V to 5 V DC/DC converter.

The board provides two UART (RX/TX) interfaces. The first is connected to the iOptron mount's iPort connector through a 4-pin JST-PH 2.0 connector. The second is accessible through the ESP8266 USB port.

**Communication settings:**

| Interface | Baud rate | Type |
|---|---:|---|
| Board ↔ Mount | 9600 baud | Software UART |
| Board ↔ PC | 115200 baud | Hardware UART via USB |

## 2. Main Features

### 2.1 Power Supply

- Input voltage: 12 VDC nominal.
- DC/DC converter: TPS54202.
- Output voltage: 5 VDC.
- Power supply for the Wemos D1 Mini R2.

### 2.2 UART Interface to the Mount

4-pin JST-PH 2.0 connector:

| Pin | Signal |
|---|---|
| 1 | GND |
| 2 | ESP8266 RX |
| 3 | ESP8266 TX |
| 4 | +12 V |

**RX and TX line protection:**

- 220 Ω series resistors.
- PESD3V3S1BA TVS diode for electrostatic discharge (ESD) protection.

## 3. Electronic Schematic

![Electronic schematic](SCH_Schematic.png)

## 4. Bill of Materials (BOM)

| Reference | Quantity | Part Number |
|---|---:|---|
| U1 | 1 | S4B-PH-K-S(LF)(SN) |
| U2 | 1 | Wemos D1 Mini R2 |
| U4 | 1 | TPS54202DDCR |
| C1, C6 | 2 | 10 µF |
| C2, C3 | 2 | 100 nF |
| C4 | 1 | 100 pF |
| C5 | 1 | 22 µF |
| PESD3V3S1BA | 1 | PESD3V3S1BA |
| D3 | 1 | SS14 |
| L1 | 1 | 10 µH |
| R1, R2 | 2 | 220 Ω |
| R3 | 1 | 110 kΩ |
| R4 | 1 | 15 kΩ |

## 5. PCB Design

### 2D View

![PCB 2D](2D_PCB.png)

### 3D Views

![PCB 3D Front](3D_PCB_1.png)

![PCB 3D Back](3D_PCB_2.png)

### PCB Layout

![PCB Layout](PCB_1.png)

## 6. Prototype Photos

![DIY StarFi WiFi Board](1000086925.jpg)

## 7. PCB Dimensions

| Parameter | Dimension |
|---|---:|
| Width | 48.77 mm |
| Depth | 28.70 mm |

## 8. Enclosure

Enclosure dimensions: coming soon.

| Parameter | Dimension |
|---|---|
| Width | To be defined |
| Depth | To be defined |
| Height | To be defined |

## 9. Project Files

| File | Description |
|---|---|
| `StarFi_USB_5.ino` | ESP8266 firmware |
| `SCH_Schematic.png` | Electronic schematic |
| `2D_PCB.png` | PCB 2D view |
| `3D_PCB_1.png` | PCB 3D view |
| `3D_PCB_2.png` | Additional PCB 3D view |
| `PCB_1.png` | PCB layout |

OpenSCAD enclosure design: coming soon.

## 10. Operation

The board allows the mount to be connected simultaneously:

- To a PC via USB.
- To a smartphone or tablet via WiFi.

Both interfaces can be used simultaneously to control the mount.

## 11. Acknowledgements

Special thanks to **Michele Bergo** ([GitHub](https://github.com/michelebergo)) for his valuable help with the power supply and PCB design.
