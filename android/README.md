# Projet Dev for Android

Projet Dev, l'application complète (menus, réglages, hub, bibliothèque,
lecture en streaming) portée sur Android.

## Comment c'est construit

- Le code partagé `source/*.c` et `include/*.h` est compilé tel quel, avec
  `__ANDROID__`.
- L'interface réutilise `source/vita/screens.c` : le même écran unique que la
  PS Vita, pensé pour les doigts (tactile, liste complète, grille de réglages).
- `source/android/ui.c` dessine toute l'interface dans une image 960x544
  (rendu logiciel), copiée dans le `SurfaceView` par `source/android/render.c`.
  Le texte utilise une police TrueType embarquée, les images les mêmes PNG que
  les autres consoles.
- `source/android/` fournit la plateforme : touches et manette (`input.c`),
  son via OpenSL ES (`audio.c`), clavier système par la boîte de dialogue Java
  (`keyboard.c`), système (`system.c`), mise à jour (`package.c`), raccourcis
  (`shortcut.c`), et le point d'entrée JNI (`entry.c`) qui lance le `main()`
  partagé sur son propre thread.
- `MainActivity.java` donne le `SurfaceView`, transmet les événements
  tactiles, les touches, la manette, et affiche le clavier.

## État actuel

- Fonctionne : l'application complète démarre, tous les menus et réglages
  s'affichent et se pilotent au doigt ou à la manette, le stockage est dans le
  dossier privé de l'application.
- En attente : libcurl et libopus ne sont pas encore compilés pour Android.
  `android/stubs/` fournit des remplaçants temporaires : les requêtes réseau
  échouent avec un message clair et le son du flux reste muet. La vidéo décodée
  n'est pas encore dessinée dans l'image de l'interface.

## Construire

Le workflow `.github/workflows/android.yml` télécharge `stb_truetype.h` et une
police, génère `android/app/src/main/cpp/generated/assets.S`
(`android/tools/embed_assets.py`), compile avec Gradle/NDK 26.1.10909125 et
publie `ProjetDev-Android-prototype.apk` dans la release `android-prototype`.
