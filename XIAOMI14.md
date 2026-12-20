# MobiInfer X14

Fork personnel de la version 0.5.9 pour Xiaomi 14. Le paquet Android com.pintorus.mobiinfer.xiaomi14 peut cohabiter avec l'original. Les mises à jour intégrées sont désactivées. Le téléchargement des modèles nécessite Internet.

## Premier essai

Choisir Qwen4-35B-A3B Q2_K dans le gestionnaire. Le GGUF standard pèse 23,79 Go. Prévoir au moins 35 Go libres pour le téléchargement et les caches. La sélection automatique utilise Vulkan puis le CPU si nécessaire. Le profil écarte Hexagon et les fonctions réservées au NPU.

Sans réglage manuel, Qwen4 demande le plafond calculé à partir de la RAM physique rapportée par Android. À partir de 11 000 Mo et en dessous de 14 000 Mo, cela donne 262 144 tokens. Entre 9 000 et 11 000 Mo exclus à droite, cela donne 65 536 tokens. Le moteur peut encore limiter la fenêtre selon les métadonnées du modèle.

Au-delà de 128K, la gestion du cache KV sur stockage est expérimentale. Si le chargement échoue ou que le téléphone ralentit, choisir 128K, 64K ou 32K dans les réglages du modèle. La fenêtre inclut la réponse et les instructions. Le plafond configuré ne garantit ni la vitesse ni la capacité à traiter une entrée de cette longueur.

## Compilation

Depuis Linux avec JDK 21, SDK Android 36.1 et ANDROID_HOME défini, lancer `./build-x14.sh`. Le script vérifie le SHA-256 de la publication amont et en extrait les bibliothèques ARM64. Gradle recompile la partie Android. Sans configuration de signature, signer le fichier app-release-unsigned.apk avec une clé personnelle. Conserver cette clé pour les mises à jour. Les modèles et clés ne sont pas inclus dans le dépôt.
