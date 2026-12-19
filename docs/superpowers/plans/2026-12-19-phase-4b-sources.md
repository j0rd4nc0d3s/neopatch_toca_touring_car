# Fase 4B · Plan de ampliación pendiente de aprobación

[Diseño de fuentes](../specs/2026-12-19-phase-4b-sources.md).

1. **M3, CD físico primero.** TDD nativo con TOC sintética, varias unidades,
   sin medio, solo datos, límites inválidos, cambio de disco, errores y lecturas
   parciales. Compilar auxiliar MinGW. Entregar un único ZIP de diagnóstico
   que examine unidades y pruebe lectura de audio en Windows. Informe de TOC,
   códigos y huellas, sin audio ni datos del juego. No instalar nada.
2. **M4, extracción.** Verificar muestras físicas contra la referencia privada.
   Probar lectura completa, cancelación, reintentos, caché y recuperación.
   Reproducir menú y Silverstone tras retirar el CD. No cerrar el soporte físico
   con pruebas exclusivas en una unidad virtual.
3. **M5, imágenes y carpetas.** Pruebas sintéticas y privadas de NRG, BIN/CUE
   único y múltiple, pregaps, rutas inválidas, WAV con metadatos e ISO solo
   datos. Comparar PCM y límites con M2. Mantener explícitas las variantes
   aún no verificadas y el flujo de instalación sin música.
4. **Integración y cierre.** Selector de origen independiente del instalador de
   datos, preservación del INI y desinstalación limitada a archivos generados.
   Verificar pistas 3, 5 y 6, fin natural, volumen, pausa y retorno al menú.
   Ejecutar pruebas de host, compilación estricta, verificador del EXE, controles
   de Git, Wine con y sin INI y revisión independiente antes de la validación final.
