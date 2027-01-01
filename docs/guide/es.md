[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption para OBS

Subtítulos en tiempo real para sus directos y vídeos, creados en su propio ordenador por los modelos de voz propios de
NowCaption. Añada NowCaption a un micrófono, al audio del escritorio, a un juego o a cualquier otra fuente de audio de
OBS Studio, y lo que se diga aparecerá como subtítulos en su directo: en Twitch, YouTube, Kick, Facebook, Instagram y
en cualquier otra plataforma en la que haga directos o suba vídeos. Los subtítulos, y los archivos de subtítulos que
guarda junto a sus grabaciones, son de uso libre en sus propios canales.

NowCaption para OBS funciona en Windows, macOS y Linux, con OBS Studio 31 o posterior.

## Qué hace

- **Subtítulos de cualquier fuente de audio.** El filtro NowCaption escucha una fuente de audio: su micrófono, la
  llamada de un invitado, el audio del escritorio, un juego, un vídeo en una fuente Multimedia. El sonido nunca sale
  de su ordenador.
- **Subtítulos en pantalla, a su estilo.** Añada una fuente *Subtítulos NowCaption* a una escena y personalícela:
  cualquier tipo de letra instalado, tamaño y grosor, colores de texto (blanco, amarillo, lima, cian y más, o uno
  propio), un contorno, una sombra suave, un recuadro de fondo (color, opacidad, márgenes, esquinas redondeadas, o
  ninguno, o ajustado al texto), alineación, ancho, líneas, interlineado, MAYÚSCULAS, palabras que aparecen con un
  fundido a medida que se pronuncian, líneas que se deslizan hacia arriba y cuánto tiempo permanecen los subtítulos
  después de que se deja de hablar. Cada fuente de subtítulos tiene su propio aspecto, así que cada escena puede tener
  el suyo. Mientras no esté en directo ni grabando, muestra un ejemplo para que pueda darle estilo en vivo.
- **O en una fuente de texto.** ¿Ya tiene una fuente Texto (GDI+) o Texto (FreeType 2) con el estilo que le gusta? El
  filtro puede escribir los subtítulos en ella (asígnele un tipo de letra que tenga los caracteres del idioma: el
  chino necesita ahí un tipo de letra chino, mientras que la fuente Subtítulos NowCaption encuentra uno por sí sola).
  Para el persa y otros idiomas que se escriben de derecha a izquierda, use la fuente Subtítulos NowCaption: las
  fuentes de texto de OBS reciben el texto preparado para ellas, pero esta fuente es la que mejor lo dibuja.
- **Subtítulos dentro del directo.** También puede enviar los subtítulos dentro de la propia transmisión,
  para las plataformas que permiten a los espectadores activar los subtítulos en su reproductor (CC).
- **Archivos de subtítulos.** Cada grabación recibe al lado un archivo de subtítulos `.srt`, listo para subirlo con el
  vídeo.
- **Correcciones de palabras y filtro de palabrotas.** Corrija nombres y palabras que el modelo de voz entiende
  mal, por ejemplo obstudio → OBS Studio, o fije cómo se escribe una palabra, como OBS; y, si quiere, enmascare,
  oculte o quite las palabrotas.
- **30 idiomas.** Inglés y, además, árabe (العربية), búlgaro (Български), chino (普通话), croata (Hrvatski), checo
  (Čeština), danés (Dansk), neerlandés (Nederlands), finés (Suomi), francés (Français), alemán (Deutsch), griego
  (Ελληνικά), hebreo (עברית), hindi (हिन्दी), húngaro (Magyar), indonesio (Bahasa Indonesia), italiano (Italiano),
  japonés (日本語), lituano (Lietuvių), persa (فارسی), polaco (Polski), portugués (Português), rumano (Română), ruso
  (Русский), eslovaco (Slovenčina), español (Español), sueco (Svenska), turco (Türkçe), ucraniano (Українська) y
  vietnamita (Tiếng Việt). Cada idioma se descarga una sola vez, cuando lo elige (unos 120 MB; el chino, 166 MB), y se
  guarda en su ordenador.
- **Ligero para su ordenador.** El modelo de voz usa un solo hilo de la CPU, junto a su juego y su codificador; no se
  usa la tarjeta gráfica para los subtítulos.

Próximamente: **traducción** de los subtítulos en tiempo real. Cuando todos los idiomas estén terminados, NowCaption
traducirá los subtítulos a otro idioma a medida que aparezcan, en tiempo real.

## Privacidad

- **Su sonido se queda en su ordenador.** La voz se reconoce en su propio ordenador, sin conexión. El audio nunca se
  sube a internet, ni lo graba el plugin, ni se envía a ningún sitio.
- **Solo se subtitula lo que su público puede oír:** nada mientras la fuente esté silenciada o con el volumen a cero,
  mientras no se pulse la tecla de pulsar para hablar, o mientras la fuente esté desactivada o no forme parte de su
  directo o su grabación.
- **Sin cuenta, sin rastreo.** Sin inicio de sesión, sin analíticas, sin telemetría, sin informes de fallos, sin
  comprobación de actualizaciones.
- **En línea solo cuando hace clic.** El plugin solo se conecta a internet cuando pulsa **Descargar** (el inglés u
  otro idioma) o **Buscar idiomas nuevos**. Los idiomas vienen de las versiones publicadas por el propio NowCaption en
  GitHub y Hugging Face, por HTTPS, y cada archivo se comprueba con su SHA-256 antes de usarse. Lo único que envía es
  su nombre y su versión (como `NowCaption-OBS/0.1.0`), como cualquier descarga.
- **Los subtítulos solo van adonde usted los envía:** a su escena, a una fuente de texto que elija, a un archivo
  `.srt` junto a sus propias grabaciones y, si lo activa, a los subtítulos de la transmisión, que viajan con su
  directo hasta la plataforma en la que lo hace.
- Una vez descargado un idioma, funciona sin ninguna conexión a internet.

## Cómo se usa

1. En OBS, haga clic derecho en su micrófono (o en cualquier fuente de audio) en el Mezclador de audio, elija
   **Filtros**, pulse **+** y seleccione **NowCaption**.
2. Elija el **Idioma hablado** y pulse **Descargar** la primera vez que lo use.
3. Añada una fuente **Subtítulos NowCaption** a su escena, elija la misma fuente de audio en **Subtítulos de** y
   personalice su estilo. (La fuente también puede activar NowCaption en una fuente de audio por usted.)

Opcional, en la configuración del filtro: una fuente de texto en la que escribir los subtítulos, subtítulos enviados
en la transmisión y archivos de subtítulos junto a sus grabaciones (activado de forma predeterminada).

## Instalación

Descargue el paquete para su sistema desde la página Releases e instálelo como cualquier plugin de OBS:

- **Windows:** descomprima en `C:\ProgramData\obs-studio\plugins\`. Para un OBS portátil (`obs64.exe --portable`),
  copie `nowcaption-obs\bin\64bit\*` en su carpeta `obs-plugins\64bit\` y `nowcaption-obs\data\*` en
  `data\obs-plugins\nowcaption-obs\`.
- **macOS:** abra el `.pkg` (se instala solo para su usuario, en
  `~/Library/Application Support/obs-studio/plugins`). Si macOS no lo abre porque no puede verificar al
  desarrollador, abra **Ajustes del Sistema → Privacidad y seguridad** y pulse **Abrir igualmente**. La primera vez
  que se inicie OBS, macOS también puede preguntar por la cámara virtual de OBS: es de OBS, no de NowCaption.
- **Linux** (PC de 64 bits con glibc 2.38 o posterior):
  - **Ubuntu 24.04 o posterior, Linux Mint 22, Pop!_OS 24.04 y Zorin OS 18:** instale el `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). En Ubuntu 24.04 y los sistemas basados en él, el
    OBS del propio sistema es demasiado antiguo (30.0): instale primero OBS desde el PPA oficial de OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` y `sudo apt install obs-studio`).
  - **Cualquier otra distribución con su propio OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE,
    NixOS y otras): extraiga `nowcaption-obs-*-user-folder.tar.xz` en `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS de Flathub** (Bazzite, SteamOS o cualquier distribución): extraiga el mismo paquete en la carpeta propia
    del Flatpak, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Sin soporte:** Ubuntu 22.04 y Debian 12 (el sistema es demasiado antiguo). El OBS propio de Debian 13 (30.2)
    también es demasiado antiguo: en Debian 13, use OBS de Flathub.
  - Las distribuciones probadas aparecen en el [README en inglés](../../README.md#tested-distributions).

El motor de voz (sherpa-onnx y ONNX Runtime) está integrado en el plugin, así que funciona junto a otros plugins que
traen su propio ONNX Runtime (probado junto a otro plugin de subtítulos que lo hace:
[docs/TEST-RESULTS.md](../TEST-RESULTS.md)).

El plugin no descarga nada hasta que pulsa Descargar (o Buscar idiomas nuevos). El inglés viene del repositorio de
NowCaption en Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), y los demás idiomas, de las versiones
publicadas de NowCaption en GitHub. De dónde viene la confianza: los SHA-256 del inglés están integrados en el plugin;
los SHA-256 de los demás idiomas están en la lista de idiomas, que viene con el plugin y se actualiza por HTTPS desde
las versiones publicadas de NowCaption en GitHub cuando pulsa Buscar idiomas nuevos. Cada archivo se comprueba con su
SHA-256 antes de usarse, y un archivo que no coincide no se instala. (En Windows, si un cortafuegos impide que Windows
compruebe si el certificado de un sitio web se ha revocado, la descarga continúa igualmente, como en un navegador web:
un certificado que se sabe revocado se sigue rechazando.)

---

NowCaption™ es una marca comercial de Techlm77.
