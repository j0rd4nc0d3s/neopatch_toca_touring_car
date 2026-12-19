# Fase 4B · Música original desde la copia del usuario

Propuesta pendiente de aprobación. Evidencias y límites en [las notas 1.1a](../../re-notes-1.1a.md).
La primera decisión es comprobar si el CD original ya funciona en el PC del usuario.
La reproducción local debe seguir disponible sin unidad montada cuando haya pistas válidas.

## Alternativas

| Vía | Ventaja | Coste o límite |
|---|---|---|
| CD físico o imagen mixta montada con audio visible para Miles | Control original, sirve de referencia | Depende de la unidad y del montaje. Una ISO de datos y la carpeta extraída no contienen CD-DA |
| WAV PCM y salida waveOut de Windows | Copia exacta de muestras, sin códecs externos, unos 247 MiB | Requiere cola de audio, volumen y cierre fiables |
| FLAC | Sin pérdida, menor tamaño esperado | Requiere codificar y decodificar, revisar licencias y mantener una dependencia |
| Flujos del Miles incluido | Aprovechan su infraestructura | Riesgo de mezcla mono o remuestreo según el modo de efectos |
| Leer directamente NRG durante la carrera | Evita la copia PCM | Introduce rutas, formatos y errores de lectura de imagen dentro del juego |

Referencia consultada: [tocafix](https://github.com/tijayfly/tocafix/blob/90a0640/runtime/music.cpp)
de TiJayFLY, MIT, versión para TOCA 1.0. Usa WAV, waveOut y reemplazo de importaciones
Miles con posiciones sintéticas. La propuesta usa las posiciones reales de la tabla
del disco verificada y el comportamiento observado en 1.1a. Sin copiar código ni direcciones.

## Propuesta mínima

1. Primero comprobar selección y bucles. Si la ruta original funciona, documentarla.
   Para la modalidad sin disco, preparar fuera del proceso cinco WAV PCM estéreo
   de 16 bits a 44100 Hz en NeoPatch/Music/track02.wav a track06.wav. Sin normalizar,
   fundir, editar silencios ni modificar muestras. Guardar origen, sectores, hashes y versión.
2. Primera fuente verificable: la NRG v2 DAOX local. Leer en bloques, comprobar índices,
   modo, tamaños, límites, orden y coherencia de CUEX y DAOX antes de publicar el conjunto.
   No depender de offsets fijos. Una imagen BIN/CUE requiere interpretar FILE, TRACK,
   INDEX y pregaps, y puede tener varios archivos. Un CD físico requiere consultar
   su TOC y leer sectores de audio con control de errores. Evaluar esos lectores aparte
   con muestras reales. Nunca inferir música a partir de una ISO de datos.
3. Proponer Music=0 por defecto, Music=1 para pistas locales completas. Verificar
   SHA-256 del EXE 1.1a, base y las siete entradas IAT de mss32 por nombre y destino.
   Aplicar como grupo reversible con restauración ante fallo. Sin tocar mss32.dll,
   el EXE en disco, el resto del sonido ni las opciones del jugador.
4. Delegar en Miles con la opción apagada o sin conjunto completo. Validar fuera
   de DllMain antes de crear un identificador local. No mezclar identificadores reales
   y locales. Tras un error durante reproducción, cerrar la salida local sin bloquear
   el juego. Log=1 registra motivo, pista, posición, volumen, estado y transición.
5. Conservar en el juego la decisión de pista, inicio, parada, volumen y repetición.
   Devolver tiempos en ms según los sectores, sin redondeo acumulativo. Validar
   unidades y límites contra Miles. Para waveOut usar bloques acotados, aplicar
   ganancia solo a la música, detectar el final al vaciarse la cola y liberar
   recursos al parar o cerrar. Sin bucle autónomo ni intervención en el volumen global.
   Confirmar antes la semántica de pausa y volumen. No iniciar trabajo de audio en DllMain.

## Aceptación

Los WAV coinciden con el PCM de origen. Sin recursos el juego sigue su ruta habitual.
Con pistas disponibles, los eventos y tiempos coinciden con la referencia en Windows,
sin cortes, doble reproducción, cambios en efectos o bloqueos. El instalador conserva
el INI y los originales. Sin música, imágenes ni DLL de terceros en Git ni en el ZIP.
