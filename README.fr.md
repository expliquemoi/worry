<p align="center">
  <img src="docs/assets/worry-blue.webp" width="100%" alt="Worry">
</p>

<p align="center">
  <a href="README.md">English</a> &nbsp; · &nbsp; <strong>Français</strong>
</p>

<p align="center">
  <strong>Jouez à des jeux du cloud, de votre Xbox ou de votre PC sur votre console portable.</strong><br>
  Homebrew libre et open source pour la famille New Nintendo 3DS, avec des versions PS Vita, PS TV et Android.
</p>

<p align="center">
  <a href="https://github.com/expliquemoi/worry/releases/latest"><img alt="Télécharger la dernière version" src="https://img.shields.io/github/v/release/expliquemoi/worry?label=Download&amp;style=for-the-badge&amp;labelColor=0B1C38&amp;color=295A9A"></a>
  <a href="https://github.com/expliquemoi/worry/releases"><img alt="Versions" src="https://img.shields.io/github/downloads/expliquemoi/worry/total?label=Downloads&amp;style=for-the-badge&amp;labelColor=0B1C38&amp;color=295A9A"></a>
</p>

<p align="center">
  <a href="#installation">Installer</a> &nbsp; · &nbsp;
  <a href="#premier-lancement">Premier lancement</a> &nbsp; · &nbsp;
  <a href="docs/CONTROLS.md">Commandes</a> &nbsp; · &nbsp;
  <a href="docs/FAQ.md">FAQ</a> &nbsp; · &nbsp;
  <a href="docs/BUILDING.md">Compiler</a>
</p>

## Qu'est-ce que Worry

Worry est un client de cloud gaming et de jeu à distance. Il tourne sur une console portable et affiche un jeu qui tourne ailleurs : sur les serveurs de NVIDIA, sur votre Xbox ou sur votre propre PC. Il utilise le décodage vidéo matériel et le rythme d'images, et il garde un petit écran inférieur rapide pour les commandes, les statistiques et un pavé tactile.

Worry s'appelait avant Projet Dev. Vos sauvegardes, vos connexions et vos réglages sont migrés automatiquement depuis les anciens noms de dossier au premier lancement.

![Worry — le cloud gaming sur votre console portable](docs/assets/worry-banner-wide.webp)

## Plateformes

| Plateforme | État | Remarques |
| :--- | :--- | :--- |
| New 3DS / New 3DS XL / New 2DS XL | Stable | Décodeur vidéo matériel, deux écrans, thèmes du menu HOME. |
| PS Vita / PS TV | Première version | Remplit l'écran ; le pavé tactile arrière sert de L2 / R2 / L3 / R3. |
| Android | Prototype | Vrai réseau HTTPS (libcurl + mbedTLS), manette tactile, rythme d'images. L'affichage vidéo et les tests sur appareil sont encore en cours. |
| macOS 10.13 High Sierra et plus (Intel) · macOS 11 et plus (Apple Silicon) | Coque d'aperçu | Fenêtre OpenGL native (GLFW) avec clavier et manette. Les écrans et le moteur de streaming de Worry ne sont pas encore branchés. |
| Windows 10 / 11 | Coque d'aperçu | Même noyau bureau que macOS : fenêtre OpenGL native et clavier/manette. Les écrans et le moteur de streaming de Worry ne sont pas encore branchés. |

La 3DS d'origine, la 3DS XL et la 2DS n'ont pas le décodeur vidéo requis et ne sont pas prises en charge.

## Trois façons de jouer

| Service | Où tourne votre jeu | Ce qu'il faut |
| :--- | :--- | :--- |
| **GeForce NOW** | Les serveurs de NVIDIA | Un compte NVIDIA ou d'un partenaire allié et un jeu pris en charge. L'offre gratuite fonctionne. |
| **Xbox** | Xbox Cloud Gaming (bêta) ou votre propre Xbox | Un compte Microsoft. La plupart des jeux du cloud demandent le Game Pass ; le jeu à distance depuis votre console fonctionne sans. |
| **Steam Link** | Votre PC Windows, Mac ou Linux | Steam lancé sur votre réseau local avec le jeu à distance activé. Vous pouvez aussi diffuser des jeux hors Steam et votre bureau. |

Chaque service garde sa propre connexion et sa propre bibliothèque.

## Retro sur 3DS

![Retro — jeux homebrew Game Boy et Game Boy Color sur 3DS](docs/assets/worry-retro.webp)

Le menu Retro sur 3DS lance des jeux homebrew Game Boy et Game Boy Color gratuits. Il liste les jeux de [Homebrew Hub](https://hh.gbdev.io), télécharge la ROM sur votre carte SD et la lance avec l'émulateur Peanut-GB intégré. Appuyez sur **SELECT** dans la liste pour chercher par nom. Les sauvegardes restent à côté de la ROM. Il n'y a pas encore de son, et les jeux Game Boy Color s'affichent avec les quatre nuances de vert de la Game Boy.

## Aperçus bureau (macOS et Windows)

Les versions macOS et Windows sont le premier pas du portage bureau, pas encore l'application complète.

- **Ce qui marche :** une fenêtre OpenGL native (GLFW) avec le ciel nocturne de Worry, un croissant de lune et 12 cases qui s'allument tant qu'un bouton est tenu. Le clavier et la manette sont lus avec les mêmes bits de bouton que le moteur partagé (`PLAT_KEY_*`).
- **Ce qui manque :** les menus et les écrans de Worry (GeForce NOW, Xbox, Steam Link, Retro Game Boy), le son et le streaming. Aucun écran de Worry ne s'affiche encore.

Commandes au clavier :

| Touche | Bouton Worry |
| :--- | :--- |
| X | A |
| Z | B |
| S | X |
| A | Y |
| Q | L |
| E | R |
| Entrée | START |
| Tab | SELECT |
| Flèches | Croix directionnelle |

Une manette standard (la première connectée) est mappée de la même façon.

Téléchargements : [Worry-macOS.zip](https://github.com/expliquemoi/worry/releases/download/macos-catalina/Worry-macOS.zip) (macOS 10.13 et plus sur Intel, macOS 11 et plus sur Apple Silicon ; binaire universel) · [Worry-Windows.zip](https://github.com/expliquemoi/worry/releases/download/windows-prototype/Worry-Windows.zip) (Windows 10/11).

L'application macOS n'est pas signée : clic droit puis Ouvrir la première fois. Sur Windows, choisissez « Informations complémentaires → Exécuter quand même » si SmartScreen apparaît.

## Installation

**New 3DS · New 3DS XL · New 2DS XL**

Avec [Luma3DS](https://3ds.hacks.guide/) installé, prenez `Worry.cia` pour FBI, ou mettez `Worry.3dsx` dans `sdmc:/3ds/` et ouvrez-le avec le Homebrew Launcher. Les derniers fichiers sont sur la page [Releases](https://github.com/expliquemoi/worry/releases).

Worry range ses fichiers dans `sdmc:/3ds/worry`. Utilisez une bonne connexion Wi-Fi 2,4 GHz pour un flux stable.

**PS Vita · PS TV** &nbsp; <sub>PREMIÈRE VERSION</sub>

Sur une console avec HENkaku ou Ensō, installez `Worry.vpk` depuis [Releases](https://github.com/expliquemoi/worry/releases) avec VitaShell. Worry range ses fichiers dans `ux0:data/worry`.

**Android** &nbsp; <sub>PROTOTYPE</sub>

Installez `Worry-Android.apk` depuis la version [android-prototype](https://github.com/expliquemoi/worry/releases/tag/android-prototype). Worry range ses fichiers dans le dossier privé de l'application.

## Premier lancement

Suivez la visite guidée pour choisir votre langue et la disposition des boutons. Choisissez un service sur l'accueil et appuyez sur **A** sur 3DS. Vous n'avez besoin de configurer que le service que vous utilisez.

- **GeForce NOW** — Si vous utilisez un partenaire allié, choisissez-le d'abord dans **Paramètres → Compte → Fournisseur GeForce NOW**. Sur votre téléphone ou votre ordinateur, ouvrez l'adresse affichée par Worry et entrez le code.
- **Xbox** — Entrez le code sur la page de connexion Microsoft avec votre téléphone ou votre ordinateur. Pour le jeu à distance, activez **Paramètres → Appareils et connexions → Fonctionnalités à distance** sur votre Xbox, puis appuyez sur **Y** dans la bibliothèque Xbox de Worry pour trouver votre console.
- **Steam Link** — Lancez Steam sur votre PC et entrez le code d'appairage de Worry dans la fenêtre que Steam ouvre. Si la découverte échoue, appuyez sur **X** et entrez l'adresse du PC.

Sur 3DS, appuyez sur **A** pour ouvrir un jeu et sur **A** encore pour jouer. Appuyez sur **B** pour revenir à l'accueil. Pendant un flux, maintenez **START + SELECT** pour les captures d'écran, le zoom, le gyroscope, l'audio et la déconnexion.

## Fonctionnalités

**Rendre les petits textes lisibles.** Utilisez le mode 800 pixels de l'écran du haut, enregistrez des zones de zoom pour chaque jeu ou gardez une loupe sur l'écran du bas. En Steam Link, vous pouvez afficher le jeu en miroir sur l'écran tactile et appuyer où vous voulez cliquer.

**Configurer chaque jeu une seule fois.** Enregistrez les boutons, la disposition, la sensibilité du gyroscope et le débit pour chaque jeu. Parcourez vos jaquettes en cache dans Tous, Favoris ou Récents, ou utilisez **Continuer** pour rouvrir votre dernier jeu. Worry propose aussi onze thèmes de couleur.

**Utiliser les deux écrans.** L'écran du bas ajoute un pavé tactile, un clavier et des boutons supplémentaires, dont L3 et R3. Utilisez le gyroscope pour viser et le micro intégré pour le chat vocal. Voir [Commandes](docs/CONTROLS.md) pour la disposition complète.

**Garder votre place.** GeForce NOW affiche une estimation de file d'attente et peut vous alerter avec un son et la LED de notification quand la console est fermée. Worry vérifie votre connexion, propose un débit, choisit un serveur rapide et se reconnecte si le Wi-Fi coupe.

**Rester à jour.** Sur 3DS, **Paramètres → Mises à jour** affiche les notes de version et installe les mises à jour sur place. Worry vérifie automatiquement dans les menus et contrôle les téléchargements avec le `SHA256SUMS` de la version. Votre connexion, votre bibliothèque et vos réglages sont conservés.

## Confidentialité

Connectez-vous sur la page de NVIDIA ou de Microsoft avec votre téléphone ou votre ordinateur. Worry n'a jamais besoin de votre mot de passe. Les rapports de diagnostic et les statistiques de performance sont optionnels. Voir [Confidentialité](docs/PRIVACY.md) pour les détails sur le stockage, les requêtes réseau et la durée de conservation.

**Gardez vos fichiers de connexion privés.** Ne partagez jamais `gfn-session.json`, `xcloud-login.json` ou `steam-link.json` de votre dossier de données. Ils peuvent donner accès à vos comptes ou à votre PC.

## Signaler un problème

Ouvrez **Paramètres → Système → Envoyer un rapport de diagnostic** et indiquez le code dans un [rapport de bug](https://github.com/expliquemoi/worry/issues/new) ou sur Discord. Worry garde le journal de la session précédente, vous pouvez donc le faire après un redémarrage suite à un plantage ou un blocage.

Sur 3DS, joignez `worry-diagnostic.txt` et `worry-diagnostic-previous.txt` depuis `sdmc:/3ds/worry/`. Après un plantage, joignez le dernier dump Luma depuis `sdmc:/luma/dumps/arm11/`.

## Compiler

Compilez pour 3DS avec devkitPro et `make`, ou pour Vita avec VitaSDK et `tools/build-vita.sh`. La compilation Android utilise Gradle et le NDK et tourne dans la CI.

[Guide de compilation](docs/BUILDING.md) · [Comment fonctionne Worry](docs/HOW-PROJET-DEV-NATHAN-WORKS.md) · [Notes techniques](docs/TECHNICAL.md)

## Feuille de route

Voici ce qui est prévu ou en cours. Ce n'est pas encore terminé.

- Consoles Retro : NES, SNES, Game Boy / Color / Advance, DS, N64, GameCube, Wii U, PS1 / 2 / 3, PSP, Master System, Game Gear, Genesis / Mega Drive, Saturn, Dreamcast, Neo Geo, PC Engine et Atari 2600. Game Boy et Game Boy Color sont jouables aujourd'hui sur 3DS : le menu Retro montre chaque console avec une photo, liste les jeux homebrew gratuits de [Homebrew Hub](https://hh.gbdev.io), télécharge la ROM dans `sdmc:/3ds/worry/retro/` et la lance avec l'émulateur Peanut-GB intégré. Les autres consoles restent dans la feuille de route : leurs modules (`source/wiiu.c`, `source/ps2.c`, …) sont des ébauches.
- Une recherche latérale pour trouver un jeu rapidement dans vos bibliothèques : pas encore implémentée.
- Plusieurs comptes par catégorie, avec des sauvegardes et des bibliothèques séparées : base ajoutée (création, nom et sélection de compte ; les sauvegardes et bibliothèques GeForce NOW sont rangées par compte). Le stockage par compte pour Xbox et Steam Link n'est pas encore branché.
- Android : l'affichage vidéo est branché au décodeur MediaCodec par une surface en superposition ; la manette tactile comprend L2 / R2 / L3 / R3 ; le réseau utilise un vrai HTTPS (libcurl + mbedTLS). Une vérification sur appareil reste à faire.
- Portage bureau (macOS et Windows 10/11) : commencé. Le noyau bureau dans `desktop/` compile une fenêtre OpenGL native avec clavier et manette ; les écrans, le son et le moteur de streaming de Worry ne sont pas encore portés.

## État actuel (janvier 2027)

- Version actuelle : 1.6.0 (3DS). Les versions PS Vita et Android sont plus anciennes.
- Les versions 3DS et Vita sont publiées sur la page [Releases](https://github.com/expliquemoi/worry/releases).
- Les versions Android sont publiées sous `android-prototype` et restent un prototype : le réseau est réel (libcurl + mbedTLS), la manette tactile fonctionne et la vidéo se décode maintenant à l'écran. Attendez-vous à des défauts.
- Retro (3DS) : les jeux homebrew Game Boy et Game Boy Color de Homebrew Hub sont jouables. Appuyez sur SELECT dans la liste pour chercher par nom. Il n'y a pas encore de son, et les jeux Game Boy Color s'affichent avec les quatre nuances de vert de la Game Boy. Les autres consoles ne sont pas encore diffusées.
- Aperçus bureau (macOS 10.13+ sur Intel, macOS 11+ sur Apple Silicon, Windows 10/11) : la fenêtre OpenGL et le clavier/manette fonctionnent. Aucun écran de Worry, pas de streaming ni de Retro.
- La recherche latérale n'est pas implémentée.
- Multi-comptes : la création, le nom et la sélection de compte fonctionnent ; GeForce NOW range les sauvegardes et les bibliothèques par compte. Le stockage par compte pour Xbox et Steam Link n'est pas encore branché.

## Obtenir de l'aide

- [FAQ](docs/FAQ.md) · [Commandes](docs/CONTROLS.md) · [Compiler](docs/BUILDING.md)
- Rapports de bug : [GitHub Issues](https://github.com/expliquemoi/worry/issues/new)
- Rapports de diagnostic : **Paramètres → Système → Envoyer un rapport de diagnostic** (3DS : joindre `worry-diagnostic.txt` et le dump Luma).

## Crédits

Worry s'appuie sur la famille open source OpenNOW de clients GeForce NOW, surtout OpenNOW-Switch et OpenNOW-Vita, et sur libpeer, libsrtp, usrsctp, mbedTLS, libcurl, jansson, libopus, stb_image, citro2d et libctru. Le travail sur MVD et le zoom s'inspire de Moonlight-N3DS, et son code de socket moonlight-common-c pour 3DS a montré comment obtenir le plus grand tampon de réception permis par la 3DS. L'annulation d'écho et le réglage du micro du chat vocal suivent TriCord, le client Discord pour 3DS. Steam Link a été écrit à partir de ihslib (avec l'échange de clés d'appairage de Simone Caronni), NSteamLink et SteamDatabase/Protobufs ; Xbox Cloud Gaming à partir de Greenlight de UnknownSKL, xbox-xcloud-player et xal-node. Le jeu à distance Xbox a été apporté par lucahttp, recoupé avec XStreaming et Better xCloud. Détails dans [THIRD_PARTY.md](THIRD_PARTY.md).

La voix de Worry est VOICEVOX:春日部つむぎ. Le jingle et les effets sonores du menu HOME sont originaux, faits avec `tools/audio`. La musique des menus vient de Pixabay sous la licence Pixabay Content License.

GeForce NOW et NVIDIA sont des marques de NVIDIA Corporation. Xbox et Xbox Cloud Gaming sont des marques de Microsoft Corporation. Steam et Steam Link sont des marques de Valve Corporation. Nintendo 3DS est une marque de Nintendo. Worry est un projet de fan non officiel et n'est affilié ni approuvé par aucune de ces entreprises ni par le projet OpenNOW.

## Licence

Worry est un logiciel libre sous la [GNU General Public License v3.0](LICENSE) : vous pouvez l'utiliser, l'étudier, le partager et le modifier, et tout ce que vous distribuez à partir de lui doit rester sous la GPL avec son code source disponible. Les composants tiers gardent leurs propres licences ; voir [THIRD_PARTY.md](THIRD_PARTY.md).

**Permission supplémentaire au titre de la section 7 de la GNU GPL version 3 :** si vous modifiez ce programme, ou toute œuvre couverte, en le liant ou en le combinant avec OpenSSL (ou une version modifiée de cette bibliothèque), contenant des parties sous les termes des licences OpenSSL ou SSLeay, les détenteurs des droits de ce programme vous accordent une permission supplémentaire pour transporter l'œuvre résultante. Le code source correspondant à une forme non source d'une telle combinaison doit inclure le code source des parties d'OpenSSL utilisées ainsi que celui de l'œuvre couverte. (La version PS Vita lie OpenSSL 1.1.1 par libcurl.)
