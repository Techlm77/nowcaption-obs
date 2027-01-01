[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption pour OBS

Des sous-titres en direct pour vos streams et vos vidéos, créés sur votre propre ordinateur par les modèles vocaux de
NowCaption. Ajoutez NowCaption à un micro, à l'audio de votre bureau, à un jeu ou à toute autre source audio dans
OBS Studio, et ce qui est dit apparaît en sous-titres sur votre stream : sur Twitch, YouTube, Kick, Facebook,
Instagram et toutes les autres plateformes où vous streamez ou publiez vos vidéos. Les sous-titres, ainsi que les
fichiers de sous-titres enregistrés à côté de vos enregistrements, sont libres d'utilisation sur vos propres chaînes.

NowCaption pour OBS fonctionne sous Windows, macOS et Linux, avec OBS Studio 31 ou plus récent.

## Ce qu'il fait

- **Des sous-titres depuis n'importe quelle source audio.** Le filtre NowCaption écoute une source audio : votre
  micro, l'appel d'un invité, l'audio du bureau, un jeu, une vidéo dans une source Média. Le son ne quitte jamais votre
  ordinateur.
- **Des sous-titres à l'écran, à votre style.** Ajoutez une source *Sous-titres NowCaption* à une scène et
  personnalisez-la : n'importe quelle police installée, taille et graisse, couleurs du texte (blanc, jaune, vert citron,
  cyan et d'autres, ou la vôtre), un contour, une ombre portée douce, un cadre de fond (couleur, opacité, marges, coins
  arrondis, ou aucun, ou ajusté au texte), l'alignement, la largeur, les lignes, l'interligne, les MAJUSCULES, des mots
  qui apparaissent en fondu à mesure qu'ils sont prononcés, des lignes qui glissent vers le haut, et la durée pendant
  laquelle les sous-titres restent affichés quand la parole s'arrête. Chaque source de sous-titres a son propre style,
  chaque scène peut donc avoir le sien. Tant que vous ne streamez pas et n'enregistrez pas, elle affiche un exemple,
  pour que vous puissiez la personnaliser en direct.
- **Ou dans une source Texte.** Vous avez déjà une source Texte (GDI+) ou Texte (FreeType 2) mise en forme comme vous
  l'aimez ? Le filtre peut y écrire les sous-titres à la place (donnez-lui une police qui contient les lettres de la
  langue : le chinois y demande une police chinoise, alors que la source Sous-titres NowCaption en trouve une
  elle-même). Pour le persan et les autres langues écrites de droite à gauche, utilisez la source Sous-titres
  NowCaption : les sources Texte d'OBS reçoivent le texte préparé pour elles, mais c'est cette source qui l'affiche
  le mieux.
- **Des sous-titres dans le stream.** Il peut aussi envoyer les sous-titres dans le stream lui-même, pour les
  plateformes qui permettent aux spectateurs d'activer les sous-titres dans leur lecteur (CC).
- **Des fichiers de sous-titres.** Chaque enregistrement reçoit à côté de lui un fichier de sous-titres `.srt`, prêt à
  être mis en ligne avec la vidéo.
- **Corrections de mots et filtre de grossièretés.** Corrigez les noms et mots que le modèle vocal entend mal, par
  exemple obstudio → OBS Studio, ou fixez l'orthographe d'un mot, comme OBS ; et, si vous le souhaitez, masquez,
  cachez ou supprimez les grossièretés.
- **30 langues.** L'anglais, ainsi que l'arabe (العربية), le bulgare (Български), le chinois (普通话), le croate
  (Hrvatski), le tchèque (Čeština), le danois (Dansk), le néerlandais (Nederlands), le finnois (Suomi), le français,
  l'allemand (Deutsch), le grec (Ελληνικά), l'hébreu (עברית), le hindi (हिन्दी), le hongrois (Magyar), l'indonésien
  (Bahasa Indonesia), l'italien (Italiano), le japonais (日本語), le lituanien (Lietuvių), le persan (فارسی), le polonais
  (Polski), le portugais (Português), le roumain (Română), le russe (Русский), le slovaque (Slovenčina), l'espagnol
  (Español), le suédois (Svenska), le turc (Türkçe), l'ukrainien (Українська) et le vietnamien (Tiếng Việt). Chaque
  langue est téléchargée une seule fois, quand vous la choisissez (environ 120 Mo ; le chinois 166 Mo), et conservée sur
  votre ordinateur.
- **Léger pour votre ordinateur.** Le modèle vocal tourne sur un seul thread du processeur, à côté de votre jeu et de
  votre encodeur ; aucune carte graphique n'est utilisée pour les sous-titres.

Prochainement : la **traduction** des sous-titres en direct. Une fois toutes les langues terminées, NowCaption
traduira les sous-titres dans une autre langue au fur et à mesure qu'ils apparaissent, en temps réel.

## Confidentialité

- **Votre son reste sur votre ordinateur.** La parole est reconnue sur votre propre ordinateur, hors ligne. L'audio
  n'est jamais mis en ligne, enregistré par le plugin ni envoyé où que ce soit.
- **Seul ce que votre public peut entendre est sous-titré :** rien tant que le son de la source est coupé ou son
  volume à zéro, que la touche push-to-talk (appuyer pour parler) n'est pas enfoncée, ou que la source est désactivée
  ou ne fait pas partie de votre stream ou de votre enregistrement.
- **Aucun compte, aucun pistage.** Aucune connexion à un compte, aucune statistique d'utilisation, aucune télémétrie,
  aucun rapport de plantage, aucune recherche de mises à jour.
- **En ligne uniquement quand vous cliquez.** Le plugin ne se connecte à Internet que lorsque vous appuyez sur
  **Télécharger** (l'anglais ou une autre langue) ou sur **Rechercher de nouvelles langues**. Les langues proviennent
  des versions publiées par NowCaption sur GitHub et Hugging Face, via HTTPS, et chaque fichier est vérifié avec son
  empreinte SHA-256 avant d'être utilisé. La seule chose qu'il envoie est son nom et sa version (par exemple
  `NowCaption-OBS/0.1.0`), comme tout téléchargement.
- **Les sous-titres ne vont que là où vous les envoyez :** votre scène, une source Texte que vous choisissez, un
  fichier `.srt` à côté de vos propres enregistrements et, si vous l'activez, les sous-titres du stream, qui
  accompagnent votre stream jusqu'à la plateforme sur laquelle vous streamez.
- Une fois une langue téléchargée, elle fonctionne sans aucune connexion Internet.

## Comment l'utiliser

1. Dans OBS, faites un clic droit sur votre micro (ou sur toute autre source audio) dans le Mélangeur audio, choisissez
   **Filtres**, appuyez sur **+** et choisissez **NowCaption**.
2. Choisissez la **Langue parlée** et appuyez sur **Télécharger** la première fois que vous l'utilisez.
3. Ajoutez une source **Sous-titres NowCaption** à votre scène, choisissez la même source audio sous
   **Sous-titres de**, puis personnalisez-la. (Elle peut aussi activer NowCaption sur une source audio à votre place.)

En option, dans les paramètres du filtre : une source Texte dans laquelle écrire les sous-titres, des sous-titres
envoyés dans le stream et des fichiers de sous-titres à côté de vos enregistrements (activés par défaut).

## Installation

Téléchargez le paquet pour votre système depuis la page Releases et installez-le comme n'importe quel plugin OBS :

- **Windows :** décompressez-le dans `C:\ProgramData\obs-studio\plugins\`. Pour un OBS portable
  (`obs64.exe --portable`), copiez `nowcaption-obs\bin\64bit\*` dans son dossier `obs-plugins\64bit\` et
  `nowcaption-obs\data\*` dans `data\obs-plugins\nowcaption-obs\`.
- **macOS :** ouvrez le `.pkg` (il s'installe pour votre utilisateur seulement, dans
  `~/Library/Application Support/obs-studio/plugins`). Si macOS refuse de l'ouvrir parce qu'il ne peut pas vérifier le
  développeur, ouvrez **Réglages Système → Confidentialité et sécurité** et appuyez sur **Ouvrir quand même**. Au
  premier démarrage d'OBS, macOS peut aussi vous poser une question sur la caméra virtuelle d'OBS : elle appartient à
  OBS, pas à NowCaption.
- **Linux** (PC 64 bits avec glibc 2.38 ou plus récent) :
  - **Ubuntu 24.04 ou plus récent, Linux Mint 22, Pop!_OS 24.04 et Zorin OS 18 :** installez le `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). Sur Ubuntu 24.04 et les systèmes basés sur
    celui-ci, l'OBS du système est trop ancien (30.0) : installez d'abord OBS depuis le PPA officiel d'OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` puis `sudo apt install obs-studio`).
  - **Toute autre distribution avec son propre OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE,
    NixOS et d'autres) : extrayez `nowcaption-obs-*-user-folder.tar.xz` dans `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS de Flathub** (Bazzite, SteamOS ou toute distribution) : extrayez plutôt le même paquet dans le dossier
    propre au Flatpak, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Non pris en charge :** Ubuntu 22.04 et Debian 12 (le système est trop ancien). L'OBS propre à Debian 13
    (30.2) est lui aussi trop ancien : sur Debian 13, utilisez OBS de Flathub.
  - Les distributions testées sont listées dans le [README en anglais](../../README.md#tested-distributions).

Le moteur vocal (sherpa-onnx et ONNX Runtime) est intégré au plugin : il fonctionne donc à côté d'autres plugins qui
apportent leur propre ONNX Runtime (testé à côté d'un autre plugin de sous-titrage qui le fait :
[TEST-RESULTS.md](../TEST-RESULTS.md)).

Le plugin ne télécharge rien tant que vous n'appuyez pas sur Télécharger (ou sur Rechercher de nouvelles langues).
L'anglais provient du dépôt Hugging Face de NowCaption (`huggingface.co/Techlm77/nowcaption-models`), les autres
langues des versions publiées par NowCaption sur GitHub. D'où vient la confiance : les empreintes SHA-256 de l'anglais
sont intégrées au plugin ; celles des autres langues figurent dans la liste des langues, fournie avec le plugin et mise
à jour via HTTPS depuis les versions publiées par NowCaption sur GitHub quand vous appuyez sur Rechercher de nouvelles
langues. Chaque fichier est vérifié avec son empreinte SHA-256 avant d'être utilisé, et un fichier qui ne correspond
pas n'est pas installé. (Sous Windows, si un pare-feu empêche Windows de vérifier si le certificat d'un site web a été
révoqué, le téléchargement se poursuit quand même, comme dans un navigateur web : un certificat dont on sait qu'il est
révoqué reste refusé.)

NowCaption™ est une marque de Techlm77.
