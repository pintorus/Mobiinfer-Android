# MobiInfer X14

Fork personnel de la version 0.5.9 pour Xiaomi 14. Le paquet Android com.pintorus.mobiinfer.xiaomi14 peut cohabiter avec l'original. Les mises à jour intégrées sont désactivées. Le téléchargement des modèles nécessite Internet.

## Profil Split, version 30

Cette version utilise deux variantes de Qwen4 Q2_K. Elle requiert le GGUF standard de 23,79 Go déjà installé par la version 28 et le paquet Hexagon de 25,5 Go de la version 29. Conserver les deux dossiers, y compris celui du modèle standard que le gestionnaire peut considérer comme inutilisé.

Le préremplissage en lots de deux tokens utilise le NPU. Le dernier token d'une entrée de longueur impaire passe au CPU pour éviter le noyau DSP mono-token. Le modèle CPU utilise le GGUF standard en mémoire mappée. Le moteur copie l'état de la séquence à la transition et au retour, contrôle les tailles et les positions et échantillonne les logits du moteur actif.

Le cache RAM du préremplissage est privé à chaque instance du modèle. Il utilise 64 groupes de 20 entrées de 1 032 192 octets et limite les allocations lorsque la mémoire disponible descend sous 1 800 Mio. Les compteurs X14 dans logcat décrivent ce cache supplémentaire, distinct de la banque de travail du DSP.

Pour une compilation propre, exécuter `./build-x14.sh` avec le NDK 27.0.12077973 et le SDK Android 36.1. Le script reconstruit libllama et libmobiinfer et conserve les bibliothèques de calcul amont.

## Profil vitesse, version 29

Sur Snapdragon SM8650, le moteur sonde Hexagon et sélectionne le paquet dédié de Qwen4 Q2_K si le NPU est accessible. La première ouverture de cette version coupe la réflexion longue et règle la fenêtre sur 32 768 tokens. L'utilisateur garde la main sur ces réglages. Le paquet de 25,5 Go est distinct du GGUF standard et les deux peuvent cohabiter.

La configuration Qwen4 du v75 conserve la banque réduite du moteur MoE et ses chargements dynamiques. Le paramètre no_kv_offload garde le cache d'attention côté CPU afin de réduire la pression sur le DSP. Le plafond de 32K est une cible à tester. Les résultats du profil précédent ci-dessous ne décrivent pas cette version.

## Profil hybride précédent, version 28

Choisir Qwen4-35B-A3B Q2_K dans le gestionnaire. Le GGUF standard pèse 23,79 Go. Prévoir au moins 35 Go libres pour le téléchargement et les caches. La détection initiale conserve le catalogue GGUF standard, qui peut afficher GPU. Au chargement du fichier Qwen4-35B-A3B-Q2_K.gguf sur Hexagon v75, le moteur hybride réserve les huit dernières couches au NPU pour les opérations compatibles, avec les experts, les tables PLE, la sortie et le cache KV côté CPU. Les modèles découpés pour Hexagon ne sont pas nécessaires. Le CPU sert de repli.

Sans réglage manuel, Qwen4 demande le plafond calculé à partir de la RAM physique rapportée par Android. À partir de 11 000 Mo et en dessous de 14 000 Mo, cela donne 262 144 tokens. Entre 9 000 et 11 000 Mo exclus à droite, cela donne 65 536 tokens. Le moteur peut encore limiter la fenêtre selon les métadonnées du modèle.

Au-delà de 128K, la gestion du cache KV sur stockage est expérimentale. Si le chargement échoue ou que le téléphone ralentit, choisir 128K, 64K ou 32K dans les réglages du modèle. La fenêtre inclut la réponse et les instructions. Le plafond configuré ne garantit ni la vitesse ni la capacité à traiter une entrée de cette longueur.

## Compilation

Depuis Linux avec JDK 21, SDK Android 36.1 et ANDROID_HOME défini, lancer `./build-x14.sh`. Le script vérifie le SHA-256 de la publication amont et en extrait les bibliothèques ARM64. Le script hybrid-native.sh recompile libmobiinfer.so avec le NDK 27.0.12077973 et conserve les autres bibliothèques amont. Gradle compile la partie Android. Sans configuration de signature, signer le fichier app-release-unsigned.apk avec une clé personnelle. Conserver cette clé pour les mises à jour. Les modèles et clés ne sont pas inclus dans le dépôt.

## Mesure de la version 28 sur Xiaomi 14 (SM8650)

Fenêtre allouée de 262 144 tokens, préremplissage de 8 tokens fixes puis six appels unitaires synchronisés, sans échantillonnage. Un essai par profil, hybride en premier. La mesure ne valide pas le remplissage de toute la fenêtre. HTP0 a reçu 187,29 Mio de poids et 46,63 Mio de tampon de calcul. Le CPU a gardé le reste du modèle en mémoire mappée.

| Mode | Préremplissage (µs) | Étapes successives (µs) |
| --- | ---: | --- |
| Hybride | 4923512 | 4547848, 4407426, 4458708, 4366345, 4621269, 4833354 |
| CPU | 5809274 | 4875595, 4813770, 4986523, 4931499, 4887510, 4908286 |

Pour reproduire, régler la propriété Android debug.mobiinfer.x14 sur bench_htp ou bench_cpu via ADB, relancer le processus et filtrer logcat sur X14 bench. Vider cette propriété puis relancer pour revenir à l'utilisation normale. La valeur cpu désactive le mode hybride.
