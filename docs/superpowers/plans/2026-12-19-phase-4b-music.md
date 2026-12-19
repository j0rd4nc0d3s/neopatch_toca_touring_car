# Fase 4B · Plan pendiente de aprobación

[Diseño](../specs/2026-12-19-phase-4b-music-design.md). Sin cambios de ejecución hasta aprobación.

1. **M0, referencia.** Confirmar en 1.1a las convenciones de llamada y retornos de las
   siete importaciones y el contexto de 0x449c60. TDD de trazas y validación del grupo.
   Preparar una única prueba reversible para Windows que capture llamadas y resultados
   sin cambiar la selección. Sin CD, open puede fallar y ocultar decisiones posteriores.
   Registrar esa limitación. No atribuir a una simulación el valor de una prueba con CD.
2. **M1, extracción local.** Pruebas con imágenes sintéticas pequeñas, pregap, truncado,
   solapamiento, tipo erróneo, directorio existente, falta de espacio y reintento.
   Probar el lector contra la imagen privada del Mac y cotejar muestras, tamaño, duración
   y hashes. Escribir en temporal y publicar solo el conjunto verificado. Evitar reconversión.
3. **M2, reproducción.** TDD nativo de TOC, conversión racional sector/ms, formato WAV,
   selección por intervalo, volumen, cola, fin, parada, reapertura y delegación.
   Integrar el grupo IAT y waveOut solo después de contrastar M0. Probar fallo en cada
   entrada y comprobar restauración completa. Ninguna regla de circuito en la DLL.
4. **M3, validación.** Ejecutar scripts/test-host.sh, build.sh con EXTRA_CFLAGS=-Werror,
   verify-patches.py con el EXE original, check-no-binaries.sh y git diff --check.
   Reutilizar Wine preparado para portio_test.exe con INI y --plain. ZIP local único
   con referencia A, local B, LEEME en español, restauración y registros automáticos.
   Verificar en Windows menú durante más de 197 s, pistas 3–6, carrera más larga que la
   pista, pausa, reanudación, volumen, repetición, abandono y regreso al menú.
5. **Cierre.** Tras validación, revisar instalación, desinstalación y documentación
   bilingüe. Revisión independiente antes de proponer integración. Sin push ni PR.
