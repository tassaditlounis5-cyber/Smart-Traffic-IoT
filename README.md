# Smart Traffic · Carrefour intelligent à feux adaptatifs

**ESP32 · C++ · ESP-NOW · MQTT · ThingsBoard**

Un véhicule prioritaire arrive à l’est pendant que l’axe Nord–Sud est au vert. Comment lui ouvrir le passage sans donner le vert aux deux axes en même temps ?

Sur cette maquette, un deuxième ESP32 transmet la demande. Le contrôleur local termine le vert minimal, passe au jaune pendant **3 secondes**, puis maintient tous les feux au rouge pendant **1 seconde** avant d’ouvrir l’autre axe. ThingsBoard permet de suivre la décision à distance.

[Rapport PDF](docs/Rapport.pdf) · [Vidéo des feux](media/feux.mp4) · [Vue d’ensemble](media/maquette.mp4) · [Démo hors ligne](thingsboard/apercu_smart_traffic.html)

<p align="center"><img src="media/cycle.gif" width="380" alt="Changement de couleur des feux sur la maquette réelle"></p>

## De la maquette au tableau de bord

![Capture archivée de ThingsBoard affichant le vert Est–Ouest et une occupation de 50 %](media/thingsboard.png)

**Lire la capture.** Une voie est occupée sur chacun des deux axes, soit 2 sur 4. Le vert est accordé à l’axe Est–Ouest. L’axe Nord–Sud attend depuis 16 secondes. Ces valeurs décrivent un instant enregistré.

**Essayer sans matériel.** Après extraction du projet, ouvrir [apercu_smart_traffic.html](thingsboard/apercu_smart_traffic.html) dans un navigateur. Cliquer sur « Demande ambulance Est », puis sur « Simuler une coupure ». Après un peu plus de 10 secondes sans mesure, le tableau indique que l’état des feux est inconnu. Les données fictives servent à tester l’affichage. Les durées du cycle simulé sont illustratives.

## Architecture

```mermaid
flowchart TD
  A["4 capteurs de distance"] --> B["ESP32 du carrefour"]
  C["ESP32 émetteur"] -->|ESP-NOW| B
  B --> D["Automate des feux"]
  D --> E["12 LED"]
  D --> F["File de télémétrie"]
  F -->|MQTT| G["ThingsBoard"]
```

## Scénario de démonstration

1. Au démarrage sans priorité, le vert est donné à l’axe Nord–Sud après la phase tout rouge.
2. Simuler une présence à l’est et laisser l’axe Nord–Sud vide. Le changement est autorisé après au moins 6 s de vert et 3 s de voie libre.
3. Observer 3 s de jaune, puis 1 s de tout rouge avant le vert Est–Ouest.
4. Envoyer `A` depuis le moniteur série de l’émetteur. Après au moins 2 s de vert sur l’axe courant, la demande déclenche la séquence jaune puis tout rouge avant le retour au vert Nord–Sud.
5. Envoyer `O` pour revenir au mode automatique. En cas de perte des messages, la demande expire après 8 s.

Les lettres A, B, C, D désignent le nord, l’est, le sud et l’ouest. L’émetteur renouvelle la demande chaque seconde. Une priorité déjà verte maintient son axe au vert. Une perte du message d’arrêt peut retarder la fin de priorité.

## Logique adaptative

Avec une demande sur l’axe opposé et après le minimum de 6 s, une seule des conditions suivantes suffit pour quitter le vert.

- L’axe courant est vide depuis 3 s.
- Le vert dure depuis 20 s.
- L’autre axe attend depuis 25 s.

En l’absence de demande opposée, le vert peut dépasser 20 s. Une priorité renouvelée peut prolonger l’attente au-delà de 25 s. La [logique de décision](src/feux.cpp) est indépendante du matériel.

## Préparation avec PlatformIO

Le profil proposé est ESP32 Dev Module (`esp32dev`, Arduino). Vérifier le modèle des deux cartes et le [câblage de la maquette](src/materiel.cpp) avant utilisation.

1. Ouvrir ce dossier dans PlatformIO. Les deux environnements partagent le [format de message](include/protocole.h) de la V12.
2. Copier `include/secrets.example.h` vers `include/secrets.h` sur le poste de développement. Ce fichier est exclu de Git. Sans configuration, les feux automatiques restent actifs et la priorité et la supervision sont désactivées.
3. Définir un nouveau `CODE_DEMO` non nul commun aux deux cartes. Pour la télémétrie, renseigner le Wi-Fi et le jeton d’un appareil de démonstration. Le point d’accès doit utiliser le même canal que les cartes (5 par défaut).
4. Compiler les deux programmes. Pour le téléversement, brancher une seule carte à la fois et sélectionner l’environnement correspondant. Moniteur série à 115200 bauds.

```powershell
pio run -e carrefour
pio run -e emetteur
```

| Programme | Fichiers principaux |
|---|---|
| Carrefour | [Boucle](src/main.cpp) · [Feux](src/feux.cpp) · [Capteurs et LED](src/materiel.cpp) |
| Priorité | [Émetteur](src/emetteur.cpp) · [Réception](src/radio.cpp) |
| Supervision | [Wi-Fi et MQTT](src/reseau.cpp) |

## Mesures et supervision

Un capteur est interrogé toutes les 37,5 ms environ. La présence est détectée entre 2 cm inclus et 30 cm exclus. Deux lectures négatives successives effacent la présence. Une absence d’écho peut donc être interprétée comme une voie vide.

La tâche réseau reçoit la dernière mesure toutes les 2 s. Elle publie sur `v1/devices/me/telemetry`. Les noms historiques des champs sont conservés pour le tableau de bord.

| Champs | Signification |
|---|---|
| `phase`, `etat` | Axe sélectionné et couleur du cycle |
| `vehiculesNS`, `vehiculesEO` | Nombre de voies détectées occupées par axe, de 0 à 2. Plusieurs voitures sur une même voie ne sont pas distinguées. |
| `attenteNS`, `attenteEO` | Durée en secondes de la demande continue par axe |
| `priorite` | Lettre de direction ou tiret |

## Tests et limites

Les [tests C++](tests/scenarios.cpp) vérifient la logique locale sur ordinateur. Avec un compilateur g++ et un terminal PowerShell, depuis la racine du projet, lancer les commandes suivantes.

```powershell
g++ -std=c++11 -Iinclude src/feux.cpp tests/scenarios.cpp -o scenarios.exe
.\scenarios.exe
```

Les tests de réception simulée nécessitent un code de démonstration non nul. La compilation PlatformIO et les essais physiques des deux cartes restent à valider pour cette version réorganisée.

Le code de démonstration circule en clair avec les messages ESP-NOW diffusés. Il ne constitue pas une authentification fiable. Le transport MQTT de la V12 utilise le port 1883 sans TLS. Réserver ces essais à une maquette isolée avec des identifiants temporaires. Ne pas utiliser pour piloter la circulation réelle.

## Montage de la maquette

| [Vue sous tension](media/maquette.jpg) | [Câblage](media/cablage.jpg) | [Capteurs HC-SR04](media/capteurs.jpg) | [Feu tricolore](media/detail.jpg) |
|---|---|---|---|
| ![Maquette](media/maquette.jpg) | ![Plaque de prototypage](media/cablage.jpg) | ![Ultrasons](media/capteurs.jpg) | ![LED](media/detail.jpg) |

| Direction | Commande | GPIO TRIG | GPIO ECHO | GPIO rouge / jaune / vert |
|---|---|---:|---:|---|
| Nord | A | 5 | 34 | 25 / 26 / 27 |
| Est | B | 4 | 35 | 14 / 32 / 33 |
| Sud | C | 12 | 16 | 21 / 2 / 19 |
| Ouest | D | 15 | 18 | 23 / 13 / 22 |

Ce tableau reprend les affectations du programme. Avant la mise sous tension, vérifier la compatibilité des niveaux logiques des sorties ECHO avec les entrées de la carte et les contraintes de démarrage des broches utilisées.

## Ressources

- [Installer le widget ThingsBoard](thingsboard/LISEZ-MOI.txt) avec les sept clés de télémétrie. Cette version affiche un état inconnu lorsque les mesures deviennent périmées. La capture d’archive illustre une autre version de l’affichage.
- [Lire le rapport](docs/Rapport.pdf) ou [ouvrir la version Word](docs/Rapport.docx).
- Les vidéos montrent le prototype d’origine. Les tests logiciels portent sur le code réorganisé de ce dépôt.

**Portfolio de [Tassadit Lounis](https://github.com/tassaditlounis5-cyber)**  
5ᵉ année du cycle ingénieur en informatique, spécialité Réseaux informatiques · Université Mouloud Mammeri de Tizi-Ouzou  
Projet IoT réalisé en équipe · 2026–2027
