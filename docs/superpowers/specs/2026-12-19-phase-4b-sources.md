# Fase 4B · Fuentes de música para el instalador

Ampliación propuesta tras M2. La reproducción local queda validada en menú y
Silverstone para la NRG de referencia. El objetivo es que el usuario elija el
origen una vez y luego pueda jugar sin disco. La fuente de datos del juego puede
ser distinta de la fuente de audio. No modificar la configuración de vídeo.

## Selección y detección

- Reutilizar las cinco pistas existentes si el manifiesto y los WAV son válidos.
  Ofrecer CD original, imagen, carpeta de WAV o continuar sin música local.
  Mostrar unidad, tipo y pistas antes de extraer. Nunca elegir por orden de letra.
- CD físico o unidad virtual con audio. Enumerar unidades ópticas, consultar la
  TOC y distinguir sin medio, solo datos, disco ajeno y lector sin extracción digital.
  La unidad física tiene prioridad de validación. Usar un auxiliar Win32 del
  instalador, separado de dinput.dll. Abrir en lectura, sin expulsar ni desmontar.
- NRG. Mantener el caso verificado. Admitir otras NER5 con CUEX/DAOX solo tras
  validar estructuras, orden de muestras, identidad y límites. No basta la extensión.
- BIN/CUE. Seleccionar el CUE. Empezar por BINARY con sectores de 2352 bytes
  y pista de datos MODE1/2352 o MODE2/2352. Contemplar archivo único y archivos
  por pista. Resolver FILE relativo dentro de la carpeta, sin rutas externas.
  Distinguir INDEX 00, INDEX 01 y PREGAP virtual. No sumar dos veces las pausas.
  Rechazar explícitamente variantes sin pruebas y BIN sin mapa fiable.
- ISO de datos. Sirve para instalar archivos pero no reconstruye pistas de audio
  ausentes. Si hay CUE y archivos de audio asociados, ofrecer el conjunto cuando
  el lector lo admita. Permitir aportar otro origen o completar la instalación
  sin música. Para otros formatos, probar la unidad montada si expone CD-DA.
- WAV de una extracción propia. Pedir pistas 02–06 PCM 44100 Hz estéreo 16 bits.
  Validar chunks, tamaños y alineación. Reempaquetar sin alterar muestras si hay
  metadatos. No deducir identidad solo del nombre de archivo.

## Identidad, integridad y reproducción

Primera entrega limitada a la edición comprobada. Comparar la estructura mixta
y las longitudes de las cinco pistas con las de M2, además de evidencias de
identidad del juego. Usar huellas PCM de referencia para reconocer coincidencias
exactas. Los desplazamientos de lectura de CD pueden producir hashes distintos.
Registrar discrepancias y requerir verificación antes de admitir otra variante.
No rellenar silencios, recortar, normalizar ni reasignar canciones para forzar
una coincidencia. El número de pistas por sí solo no identifica el disco.

Cada lector produce sectores y metadatos para un escritor WAV común. Conservar
INDEX 01 y final exclusivo, hashes de audio, formato, versión y origen sin rutas
personales. Proteger pistas existentes y publicar el conjunto solo tras la
verificación completa. Mantener instalable el juego si se cancela la extracción.

Para la edición compatible usar la tabla de M2 sin cambiar la DLL. Otras
duraciones requieren sustituir las constantes de src/music_pcm.h por una tabla
validada y contrastar los tiempos del juego antes de declararlas compatibles.
Mantener SHA-256 de 1.1a y las siete comprobaciones IAT.

## Lectura física

Consultar [IOCTL_CDROM_READ_TOC_EX](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntddcdrm/ni-ntddcdrm-ioctl_cdrom_read_toc_ex)
en formato TOC con direcciones LBA. Validar controles de datos/audio y lead-out.
Usar [RAW_READ_INFO](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntddcdrm/ns-ntddcdrm-__raw_read_info)
en modo CDDA. DiskOffset se calcula como LBA × 2048 aunque se reciban 2352
bytes de audio por sector. Leer en bloques acotados, verificar longitud y comparar
relecturas solapadas. Reintentos limitados ante discrepancias, reducir bloque y
abortar si persisten. Detectar cambios de medio y comprobar TOC al finalizar.
No prometer extracción perfecta en discos dañados. Contrastar el orden de bytes
y posibles desplazamientos con la referencia antes de publicar WAV.
