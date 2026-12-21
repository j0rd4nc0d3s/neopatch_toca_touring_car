# TOCA Touring Car Championship (1997) - arreglo para Windows 10/11

**Hace que TOCA Touring Car Championship (Codemasters, 1997, PC) arranque en Windows 10 y 11 en lugar de cerrarse con el error `0xC0000096`.**

Esta herramienta trabaja sobre **tu propia copia del juego**. Pregunta antes de cada paso y guarda una copia de seguridad de cualquier fichero que reemplace (puedes decir que no).

[Read in English](README.md)

---

## Nota legal

- **No se incluye ni se distribuye ningún fichero del juego.** Necesitas tu propia copia del juego (el CD original o una ISO de él). Los ficheros se copian de *tu* disco a *tu* carpeta del juego en *tu* PC.
- **El parche 1.1a del juego no está incluido.** Lo aportas tú (`patchefg.exe` o `patchsi.exe`, según tu disco).
- **dgVoodoo no está incluido.** Es un paso manual, con su propia licencia, y lo necesitan las mejoras gráficas (16:9) y los vídeos de inicio: <https://github.com/dege-diosg/dgVoodoo2>.
- Es un proyecto aficionado no oficial, sin relación con la desarrolladora ni la editora del juego. "TOCA Touring Car Championship" y "Codemasters" pertenecen a sus propietarios. La licencia MIT de este repositorio cubre solo los ficheros que contiene; no da ningún derecho sobre el juego.

## ¿Cuál es el problema?

Windows 95/98 dejaba que los programas hablaran directamente con la tarjeta gráfica mediante las instrucciones del procesador `IN` y `OUT`. El juego lo hace para fijar su paleta de colores. Windows 10/11 lo prohíbe y cierra el juego con el error `0xC0000096`. Los wrappers gráficos como dgVoodoo no pueden ayudar, porque el fallo ocurre antes de usar DirectDraw.

## ¿Qué hace esta herramienta?

| Parte | Qué hace |
|---|---|
| `dinput.dll` | Una pequeña librería que se coloca junto a `tourcars.exe`. El juego la carga (pide `dinput.dll`) y emula esas instrucciones prohibidas, así que el juego ya no se cierra. Por defecto usa DirectInput de Windows. Opcionalmente permite usar un mando Xbox con Xidi. En una versión reconocida de `tourcars.exe` (comprobada por SHA-256) puede además aplicar pequeños parches en memoria con los bytes comprobados, cada uno activado por una opción de `toca_fix.ini`. |
| `Install-TocaFix.bat` / `.ps1` | Un instalador guiado. Localiza el juego, copia los ficheros que faltan desde tu CD/ISO, ejecuta el parche 1.1a que aportas tú, instala `dinput.dll`, opcionalmente recupera la música original de tu CD o imagen, escribe `toca_fix.ini` y crea un acceso directo con el icono del juego. |
| `Extract-CD.ps1` + `cd_extract.exe` | Los usa el instalador para copiar la música de tu CD original, de una imagen NRG o BIN/CUE o de una carpeta con tus WAV. Comprueba que son las pistas de TOCA antes de escribir nada. No se incluye ninguna música. |
| `toca_fix.ini` | [Opciones y valores admitidos](#opciones-toca_fixini). Trae los valores recomendados, que el instalador propone en cada pregunta. Si falta una opción, la DLL la deja desactivada. |
| `selftest\portio_test.exe` | Un autotest que comprueba en tu PC que la emulación funciona. No necesita el juego. |

## Qué necesitas

- Windows 10 u 11.
- **El juego ya instalado**, de modo que exista `tourcars.exe` en su carpeta. (El `setup.exe` original no se ejecuta en Windows 10/11; el instalador de esta herramienta necesita que exista la carpeta del juego y se cancela si no encuentra `tourcars.exe`.)
- **Tu CD original o una ISO montada** (cualquier unidad o carpeta que contenga `DATA\` y `speech\pc\`).
- **El parche 1.1a** (`patchefg.exe` / `patchsi.exe`), aportado por ti.
- **dgVoodoo2**, necesario para las mejoras gráficas (16:9) y los vídeos de inicio, y para mejores gráficos y resolución (manual, no incluido y el instalador no lo toca).

## Paso a paso (sin conocimientos técnicos)

1. **Descarga el zip.** Abre la [página de Releases](../../releases/latest) y descarga `neopatch_toca_touring_car-vX.Y.Z.zip`.
2. **Descomprímelo.** Clic derecho sobre el zip y **Extraer todo...** (no ejecutes nada desde dentro del zip).
3. **Monta la ISO** si usas una: clic derecho sobre el `.iso` y **Montar**. Si tienes el CD físico, ponlo en la unidad.
4. **Abre el instalador.** Haz doble clic en **`Install-TocaFix.bat`**.
   - Si Windows dice *"Windows protegió su PC"*, pulsa **Más información** y luego **Ejecutar de todas formas**. El instalador es texto plano: puedes abrir `Install-TocaFix.ps1` con el Bloc de notas y leer exactamente qué hace.
   - Si el juego está en una carpeta protegida como `C:\Program Files (x86)`, haz clic derecho sobre `Install-TocaFix.bat` y elige **Ejecutar como administrador**; si no, el instalador se detiene con un mensaje.
5. **Responde a las preguntas.** El instalador muestra lo que va a hacer y pregunta antes de cada paso. Las preguntas acaban en `[S/n]` o `[s/N]`: la letra en mayúscula es la respuesta por defecto, así que basta pulsar Enter para aceptarla; escribe `s` para sí y `n` para no:
   1. *¿Dónde está el juego?* Intenta encontrar `tourcars.exe` por sí mismo y te pide confirmarlo. Si no, se abre una ventana del Explorador para elegirlo. En ningún paso hay que escribir rutas a mano.
   2. *¿Dónde está el CD?* Confirma la unidad detectada o elige en la ventana la unidad de CD o la ISO montada.
   3. *¿Qué idiomas de voces instalar?* Ofrece los que existen en tu disco.
   4. *¿Aplicar el parche 1.1a?* Si dices que sí, elige en la ventana el parche que has descargado; se abre su instalador y lo sigues.
   5. *¿Jugar sin el CD?* Mira [Jugar sin el disco](#jugar-sin-el-disco-disclessmode-opcional). *¿Recuperar la música original?* Elige 1 (CD original), 2 (imagen NRG o el `.cue` de un BIN/CUE, en una ventana) o 3 (carpeta de WAV, en una ventana). Mira [Música](#música-music-opcional). Después pregunta por cada mejora: 16:9, 60 FPS, lluvia, distancia de dibujado y detalle de los rivales. También puedes activar el mando Xbox con Xidi. Mira [Opciones](#opciones-toca_fixini).
   - En cada pregunta, Enter acepta la propuesta: el valor que ya tenga tu `toca_fix.ini` (si falta una opción, cuenta como desactivada) o, en una instalación nueva, el recomendado (mejoras gráficas activadas, distancia ×3 y mando Xbox desactivado). *Jugar sin el CD* solo se propone si la carpeta del juego está completa.
   6. *¿Crear también un acceso directo en el escritorio?* Opcional.
   - Siempre que el instalador vaya a **reemplazar** un fichero, pregunta si quieres conservar una copia `.bak` (por defecto: sí).
6. **Listo.** Arranca el juego con el acceso directo **TOCA Touring Cars** que ha creado el instalador (no con `tourcars.exe` directamente: el juego necesita sus argumentos de arranque; si no, muestra *"You cannot run the TourCars.exe program directly !"*).

¿Quieres ver antes qué pasaría? Ejecútalo desde una terminal con `-DryRun`: muestra los pasos y no cambia nada.

### Opciones del instalador (avanzado)

`Install-TocaFix.bat` pasa sus argumentos al script, para uso no interactivo:

`-Yes -GameExe <ruta> -Source <ruta> -Languages <lista|all> -PatchExe <ruta> -DllPath <ruta> -Discless yes|no -Music no|CD|Image|Wav -MusicSource <ruta> -DesktopShortcut yes|no -CdDrive G: -SkipPatch -DryRun`

Con `-Yes` las mejoras y *Jugar sin el CD* toman el valor de `toca_fix.ini` o, en una instalación nueva, el recomendado, y sin `-Music` no se extrae la música.

## Opciones (`toca_fix.ini`)

Edita `toca_fix.ini` junto a `tourcars.exe` con el juego cerrado. Usa una línea por opción en la sección `[toca-fix]`. Si falta una opción, vale `0`. El instalador pregunta por todas las opciones salvo `Log`, y conserva todo lo que no pregunta. **Las mejoras gráficas necesitan dgVoodoo2** (la 16:9 no funciona sin él); el instalador lo recuerda al terminar.

| Opción | Valores admitidos | Efecto |
| --- | --- | --- |
| `Xidi` | `0` / `1` | Mando Xbox y vibración con Xidi v5.0.0 Win32. Opcional, solo 1.1a. |
| `Log` | `0` / `1` | Desactiva o activa el diagnóstico. Cada arranque con registro sobrescribe `toca_portio.log`. |
| `DisclessMode` | `0` / `1` | Con CD o sin CD. Consulta los requisitos del acceso directo más abajo. |
| `Music` | `0` / `1` | Sin música o con la música original desde `NeoPatch\Music`. Solo con el exe 1.1a. |
| `Widescreen` | `0` / `1` | Con resolución Alta, 640×480 o 854×480. |
| `Race60FPS` | `0` / `1` | Objetivo de 30 o 60 FPS en carrera. |
| `DrawDistance` | `0`, `1`, `3` | Distancia original (×1), ×2,5 o ×3, respectivamente. |
| `OpponentDetail` | `0` / `1` | En calidad Alta, los rivales cambian de modelo a 20 y 40 unidades del juego o a 40 y 80. |
| `OpponentGrid` | `0` / `1` | En calidad Alta, los límites simultáneos de detalle alto y medio pasan de 4 y 5 a 16 por nivel. La distancia sigue decidiendo el modelo. |
| `RainTiming` | `0` / `1` | En lluvia normal, caída original o ajustada al tiempo transcurrido. Recomendado a 60 FPS. |

**El máximo de distancia es ×3.** Usa solo los códigos de la tabla. `DrawDistance=2` conserva la distancia original. Para ×2,5 escribe `DrawDistance=1`. No se admiten decimales. El alcance visible también depende del circuito y del clima. En los demás ajustes usa `0` para desactivar y `1` para activar.

### Perfil de carrera J (v1.2.0)

Con la DLL de la v1.2.0 y el ejecutable 1.1a, selecciona calidad Alta. Añade o actualiza estas cinco líneas dentro de `[toca-fix]`. Conserva tus valores de `DisclessMode` y `Widescreen`. Para jugar normalmente basta con `Log=0`.

```ini
Race60FPS=1
DrawDistance=3
OpponentDetail=1
OpponentGrid=1
RainTiming=1
```

En Windows se ha comprobado visualmente el perfil J. Si hay tirones en la salida, prueba primero `OpponentGrid=0`. Para volver al ritmo original, usa `Race60FPS=0` y `RainTiming=0`. En las pruebas de juego es disfrutable tanto a 30 como a 60 FPS; no se ha medido en condiciones controladas si el coche responde exactamente igual al derrapar en mojado, así que no se afirma que sea idéntico.

### Jugar sin el disco (`DisclessMode`, opcional)

Un ajuste opcional para PCs sin lector de CD, o para quien no quiere insertar el disco cada vez. Lo decides tú: el instalador lo pregunta (en una instalación nueva propone *Sí*, el valor recomendado) o editas `toca_fix.ini`.

- Con `DisclessMode=1` el juego lee `DATA`, `Video`, `fe` y las voces de **su propia carpeta**, así que la instalación debe estar completa: el instalador las copia antes desde tu propio CD/ISO. No instala nada que el juego no tenga ya de tu propia copia.
- **No hay ninguna protección anticopia que quitar.** El juego decide "hay CD" solo con dos cosas: sus dos primeras rutas de la línea de comandos (carpeta del juego y CD) deben ser distintas, y la ruta del CD debe ser de *tipo* CD-ROM (no busca un disco especial). Con esta opción el acceso directo pasa `"." "." 0`, `dinput.dll` responde "CD-ROM" para esa unidad ficticia `.:\`, y un parche en memoria de 5 bytes comprobado (`nocd-argcmp`) evita que el juego tome las dos rutas iguales como "sin CD". El parche solo se aplica al `tourcars.exe` 1.1a exacto para el que se escribió (se reconoce por su SHA-256); cualquier otra versión no se toca. Las unidades reales no se tocan.
- **Este proyecto solo ofrece la opción; cada usuario es responsable de cómo la usa.** Debes poseer tu copia original del juego. No la uses con una copia que no sea tuya.
- Sin la opción (`DisclessMode=0`) el acceso directo pasa la letra de la unidad de CD (por ejemplo `"." "G:" 0`) y el disco original debe estar en esa unidad.
- **Verificado con el juego real (2026-12-15):** con el exe 1.1a y sin disco en el PC, el juego arranca y están disponibles todos los modos (`toca_portio.log` muestra `patch nocd-argcmp: applied`).

### Música (`Music`, opcional)

El juego reproduce su música como pistas de audio del CD, algo que Windows 10/11 ya no hace con el código original. El instalador copia esas cinco pistas de **tu propia copia** a `NeoPatch\Music` dentro de la carpeta del juego (unos 260 MB) y activa `Music=1`. Después el juego suena sin el CD.

- Orígenes admitidos: el CD original en un lector (o una unidad virtual con pistas de audio), una imagen **NRG** o **BIN/CUE** (elige el `.cue`; no hace falta montarla) o una carpeta con los cinco WAV (44.100 Hz, 16 bits, estéreo; da igual cómo se llamen).
- Una **ISO** no sirve: solo guarda la pista de datos, sin la música. El instalador lo explica y sigue sin música.
- Antes de escribir se comprueban la longitud y unas huellas SHA-256 de cada pista. Si algo no coincide, no se instala nada y el juego funciona igual, sin música. En `NeoPatch` queda un `informe-musica-*.zip` sin audio ni rutas.
- Para repetir, borra `NeoPatch\Music` y vuelve a ejecutar el instalador. Si ya están las cinco pistas, no se vuelven a extraer.
- **Probado en Windows 11 con el exe 1.1a:** extracción desde el CD físico y desde una imagen NRG; música en los menús y en varios circuitos sin el CD. Se comprobó una instalación desde cero con el instalador 1.3.0, los valores recomendados y dgVoodoo2: mejoras gráficas, música y vídeos de inicio.

### Pantalla panorámica 16:9 (`Widescreen`, opcional)

Con `Widescreen=1` la resolución **Alta** del juego (menú de gráficos) pasa a ser **854x480 (16:9)** en vez de 640x480, y además:

- la vista 3D es **Hor+**: ves más por los lados y nada se estira (en todas las cámaras; los retrovisores mantienen su aspecto);
- el HUD de carrera se coloca para 16:9: los elementos principales de un jugador y el cuentarrevoluciones conservan su posición de 640 de ancho y se desplazan con el lado de la pantalla al que pertenecen (el lado izquierdo no se mueve, el centro +107 píxeles, el derecho +214). El resto de elementos mantiene la colocación proporcional del propio juego, igual que todo el HUD en pantalla partida de dos jugadores.

Solo funciona con el `tourcars.exe` **1.1a**; con cualquier otro exe no se cambia nada. Sus parches se aplican todos juntos o ninguno (`toca_portio.log` con `Log=1` dice cuáles).
**dgVoodoo2 es obligatorio** para esta opción: Windows no ofrece por sí solo un modo 854x480, y el preset Alta busca un modo 854x480, así que sin dgVoodoo listándolo Alta se queda sin modo usable. Los menús siguen funcionando a 640x480, y dgVoodoo los centra en pantalla. Además dgVoodoo convierte 854x480 en la resolución de tu pantalla. Primeros ajustes a probar en `dgVoodoo.conf` (opciones del propio dgVoodoo):

```ini
[DirectX]
Resolution                 = h:3840, v:2160   ; o h:2560, v:1440 / h:1920, v:1080
[DirectXExt]
ExtraEnumeratedResolutions = 854x480
```

**Probado en Windows con 1.1a y dgVoodoo2.** Se han comprobado la carrera a 854×480, los menús centrados a 640×480, el HUD de un jugador, los faros y el semáforo de salida (la caja, las luces y el brazo se desplazan 214 píxeles a la derecha para llegar al borde de la pantalla).

Con `Log=1`, cada arranque sobrescribe `toca_portio.log`. Guárdalo antes de volver a abrir el juego.

Para ver los vídeos de inicio, activa `gdi` en la sección `[GeneralExt]` de `dgVoodoo.conf`. Si ya hay otras opciones en `SystemHookFlags`, añade `gdi` separado por una coma. En el equipo de pruebas con Windows 11, ambos vídeos se reprodujeron completos a pantalla completa con sonido, sin convertir los AVI ni cambiar la DLL.

```ini
[GeneralExt]
SystemHookFlags = gdi
```

La [configuración de referencia del PC de pruebas](docs/examples/dgVoodoo.conf.example) conserva todos los ajustes usados en 4K, incluido el filtrado anisotrópico 16×. Para probarla, guarda una copia de tu configuración y copia el ejemplo junto a `tourcars.exe` con el nombre `dgVoodoo.conf`. Ajusta `Resolution` en `[DirectX]` a tu pantalla.

## Mando Xbox y vibración (opcional)

En TOCA 1.1a, NeoPatch usa los efectos de fuerza originales del juego para generar vibración mediante Xidi. Mantiene la respuesta de dirección del juego. Las pruebas en Windows 11 con un mando Xbox Series X confirmaron la cruceta y la vibración en pianos, salidas de pista e impactos.

Los impulsos de impacto de 50 ms duran 150 ms en el mando. Los golpes suaves se sienten más y los más fuertes conservan su intensidad máxima. Un roce puede no vibrar si TOCA no genera un impulso. La adaptación no cambia los daños, la física ni la vibración de las superficies.

1. Descarga y extrae [Xidi v5.0.0](https://github.com/samuelgr/Xidi/releases/tag/v5.0.0) por separado. NeoPatch incluye el perfil de controles y el instalador comprueba la huella de la DLL Win32 de esa versión.
2. En el instalador responde **sí** a la pregunta del mando y selecciona **`Win32\Xidi.32.dll`**. Si ya hay un perfil personalizado, puedes conservarlo. Para instalar a mano, copia esa DLL y el `xidi\Xidi.ini` del ZIP de NeoPatch junto a `tourcars.exe`. Añade `Xidi=1` en la sección `[toca-fix]` de `toca_fix.ini`. **Conserva el `dinput.dll` de NeoPatch.** Evita los proxies `dinput.dll`, `dinput8.dll` y `winmm.dll` de Xidi.
3. Conecta el mando antes de arrancar. En el juego elige joystick, dirección y aceleración analógicas. Prueba sensibilidad **Baja** si el giro es muy rápido.

El stick izquierdo dirige, RT acelera y LT frena. Ambos gatillos comparten eje y se compensan si se pulsan a la vez. La cruceta envía las flechas del teclado incluso durante la carrera. Los gatillos también pueden mover el cursor en los menús.

**Actualizar desde RC1, RC2 o RC3.** Sustituye la DLL de NeoPatch y usa el perfil incluido para desactivar el registro de Xidi. Conserva `Xidi=1`, pon `Log=0` y elimina la antigua línea `XidiRetryFFB`. Las correcciones de vibración se aplican automáticamente.

Si falta la DLL o falla la carga, se usan las API de Windows. Con varios dispositivos comprueba a cuál llegan los efectos. Para diagnosticar, prueba solo con el Xbox y activa temporalmente `Log=1` para consultar `toca_portio.log`. Para volver al comportamiento anterior, cierra el juego, pon `Xidi=0` y reinicia. Puedes retirar `Xidi.32.dll` y `Xidi.ini` si los añadiste para esta opción o restaurar sus copias anteriores.

## Jugar con mejores gráficos (dgVoodoo)

Es un paso manual que el instalador no hace. Descarga dgVoodoo2 de su propia página y copia `DDraw.dll`, `D3DImm.dll` y `dgVoodoo.conf` junto a `tourcars.exe`. Hazlo **después** de ejecutar el instalador. Se han probado resoluciones como 1600x1200.

## Estado y limitaciones

Verificado:

- El autotest `portio_test.exe` pasa (lecturas/escrituras de paleta, `rep outsb/insb`, `OUT` de 16 bits, sondeo del retrazado y las opciones), en ambos modos: con un `toca_fix.ini` (`Log=1`, `DisclessMode=1`) y con `--plain` (sin `.ini`). Se ejecuta en la CI con cada cambio. Sin la DLL, el mismo programa muere con `0xC0000096`.
- **Con el juego real (2026-12-15), `DisclessMode=1`, sin disco:** el juego arranca y están todos los modos disponibles (exe 1.1a, Windows 11).
- **Con el juego real (2026-12-15):** `tourcars.exe` (parcheado 1.1a) + este `dinput.dll` + dgVoodoo2 funciona en Windows 11 con imagen y sonido correctos, lanzado como `Tourcars.exe "." "G:" 0` con el CD original en la unidad `G:`.
- El instalador se probó en una carpeta limpia que solo tenía el `tourcars.exe` v1.0, con el CD original en inglés como origen: 781 ficheros copiados, idénticos a los del CD; una segunda ejecución no copia nada; reemplazar `toca_fix.ini` o el acceso directo crea copias `.bak`; el dry run no cambia nada; si falta `tourcars.exe`, se cancela.

**Aún sin probar:**

- El **paso del parche** de principio a fin (necesita la ventana gráfica del propio parche).
- **Arrancar el juego desde una instalación limpia** hecha con este instalador.

Limitaciones conocidas:

- Sin ruta de CD (`DisclessMode` desactivado y sin disco) el menú de *empezar partida* solo ofrece LAN/COMM, porque las entradas de un jugador necesitan la comprobación de "CD presente".
- El instalador solo reconoce como "sin parchear" el `tourcars.exe` v1.0 (788.480 bytes); cualquier otra versión se supone ya parcheada.

## Deshacer

Borra `dinput.dll`, `toca_fix.ini` y la carpeta `NeoPatch` de la carpeta del juego. No se modifica nada más. Si hiciste una copia `.bak` de un fichero que el instalador reemplazó, renómbrala de nuevo (activa *Ver -> Mostrar -> Extensiones de nombre de archivo* en el Explorador).

## Problemas frecuentes

| Qué ves | Qué significa / qué hacer |
|---|---|
| *"No se encuentra tourcars.exe"* | El juego no está instalado en esa carpeta. Instálalo primero y vuelve a ejecutar el instalador. |
| *"No se puede escribir en ..."* | El juego está en una carpeta protegida. Clic derecho sobre `Install-TocaFix.bat` y **Ejecutar como administrador**. |
| *"El origen ... no parece el CD de TOCA"* | La carpeta o unidad debe contener `DATA\` y `speech\pc\`. Monta la ISO o inserta el disco y vuelve a probar. |
| La ventana negra se cierra al instante | Abre `Install-TocaFix.bat` desde la carpeta descomprimida, no desde dentro del zip. |
| El juego se cierra al arrancar con `0xC0000096` | `dinput.dll` no está junto a `tourcars.exe`, o arrancas el juego desde otra copia de la carpeta. |
| Los vídeos salen negros o faltan | Comprueba que ambos AVI estén en `Video` y activa `SystemHookFlags = gdi` en `[GeneralExt]` de `dgVoodoo.conf`. |
| No hay música | Comprueba `Music=1` en `toca_fix.ini` y las cinco pistas `trackNN.wav` en `NeoPatch\Music`. Si la extracción falló, abre el `informe-musica-*.zip` de `NeoPatch`. |
| Un antivirus protesta | Una DLL que emula instrucciones del procesador puede parecer rara a un antivirus. El código fuente está en `src/portio.c` y puedes compilarla tú. |

## Comprueba tu descarga

Cada release incluye un fichero `SHA256SUMS` y una atestación de procedencia de la compilación:

```
sha256sum -c SHA256SUMS
gh attestation verify neopatch_toca_touring_car-vX.Y.Z.zip --repo j0rd4nc0d3s/neopatch_toca_touring_car
```

En Windows PowerShell: `Get-FileHash .\neopatch_toca_touring_car-vX.Y.Z.zip` y compara el resultado con `SHA256SUMS`.

## Para desarrolladores

```
src/portio.c           la DLL proxy (emulación de puertos VGA + opciones)
tests/portio_test.c    el autotest
installer/             Install-TocaFix.bat / .ps1, Extract-CD.ps1 (música) y un toca_fix.ini de ejemplo
scripts/               build-release.sh, extract-changelog.sh, check-no-binaries.sh, harden-repo.sh
build.sh               compila build/dinput.dll, build/cd_extract.exe y build/portio_test.exe
.github/               workflows de CI, release y CodeQL, CODEOWNERS, SECURITY.md, plantilla de PR, Dependabot
```

- **Compilar:** `./build.sh` (necesita `mingw-w64`, compilador `i686-w64-mingw32-gcc`). El test debe ejecutarse en Windows junto a `dinput.dll`: `portio_test.exe` y `portio_test.exe --plain`.
- **Publicar una versión:** añade la versión a `CHANGELOG.md` (en inglés y español), haz merge a `main` y empuja un tag como `v1.0.0`. El workflow comprueba el tag, compila, ejecuta los tests, empaqueta `neopatch_toca_touring_car-<tag>.zip`, escribe `SHA256SUMS`, atesta la compilación y crea la release de GitHub con las notas tomadas del changelog.
- **Pull requests:** mira [.github/PULL_REQUEST_TEMPLATE.md](.github/PULL_REQUEST_TEMPLATE.md). No subas nunca ficheros del juego, parches del juego ni dgVoodoo.

### Notas técnicas

- Causa raíz: `tourcars.exe` programa la paleta DAC de la VGA (puertos `0x3C7`/`0x3C8`/`0x3C9`; por ejemplo la rutina de lectura de paleta en la VA `0x49EA8A` falla en `0x49EA9E`) y sondea el retrazado vertical (puerto `0x3DA`, VA `0x482B96` y `0x49CFF7`). Windows NT lanza `STATUS_PRIVILEGED_INSTRUCTION`. Firma de WER: `tourcars.exe`, offset de fallo `0x0009ea9e`, excepción `0xc0000096`.
- `dinput.dll` instala un manejador vectorizado de excepciones que emula la instrucción contra un pequeño modelo del DAC VGA y del registro de estado (retrazado falso a 60 Hz) y continúa. Por defecto `DirectInputCreateA` se reenvía a `SysWOW64\dinput.dll`.
- La comprobación de "CD presente" (versión parcheada, VA `0x4687D2`): `present = (argv[0] != argv[1]) && GetDriveTypeA("<primer carácter de argv[1]>:\") == DRIVE_CDROM`. Solo mira el *tipo* de unidad, no el medio.
- Línea de arranque que usa el setup original: `"<GameDir>\Tourcars.exe" "<GameDir>" "<CDPath>" <CardHintIndex>` (exactamente tres elementos en la v1.0; la versión 1.1a admite también un cuarto, `BILINEAR_CARS`).
- Se vieron dos versiones: la del CD (marca de tiempo PE 1998-01-23) y la parcheada 1.1a (1998-01-14), del mismo tamaño, con código distinto y el mismo código VGA. La v1.0 (788.480 bytes) es lo que el instalador considera "aún sin parchear".

## Licencia

[MIT](LICENSE). Cubre solo los ficheros de este repositorio, no el juego.
