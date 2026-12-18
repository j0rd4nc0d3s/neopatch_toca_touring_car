# Fase 3 · Prueba 5 en Windows

Guarda una copia de dinput.dll y toca_fix.ini fuera del directorio del juego.
Copia la DLL de prueba junto a tourcars.exe 1.1a. Los INI del ZIP suponen
el modo sin disco y la pantalla panorámica que ya funcionan en este equipo.
Si usas otra configuración, conserva tu INI y cambia únicamente Log, Race60FPS, DrawDistance, OpponentDetail, OpponentGrid y RainTiming.

Usa el mismo circuito, coche, cámara, clima, resolución y configuración de dgVoodoo2.
Desactiva los trucos y comprueba que no haya un límite externo inferior a 60 FPS.
Para cada pasada copia el INI correspondiente como toca_fix.ini, arranca el juego,
corre al menos 30 segundos y cierra. Guarda toca_portio.log con el nombre de la pasada
antes de arrancar la siguiente. El juego sobrescribe el registro.

Usa calidad gráfica alta (High), un jugador, parrilla completa y lluvia normal.
Mantén el filtrado de dgVoodoo2 igual en todas las pasadas. Las cuatro usan
DrawDistance=3 y OpponentDetail=1. Usa la DLL nueva también para H y G.

| Pasada | FPS | OpponentGrid | RainTiming | Objetivo |
| --- | --- | --- | --- | --- |
| H | 60 | 0 | 0 | Referencia de la prueba 4 |
| I | 60 | 1 | 0 | Más rivales detallados simultáneamente |
| J | 60 | 1 | 1 | Misma parrilla y caída de lluvia ajustada |
| G | 30 | 0 | 0 | Referencia de lluvia original |

1. H e I. Sal desde atrás y compara los coches en la salida y la primera
   curva. Busca cambios bruscos de modelo, parpadeos, piezas ausentes o tirones.
   Los límites suben de 4 y 5 a 16 por nivel. La distancia aún decide el modelo.
2. I y J. Mira la lluvia con el coche parado unos diez segundos en el mismo
   lugar y con la misma cámara. Compara con G para valorar el ritmo a 30 FPS.
   Indica si las gotas cambian de velocidad, longitud o visibilidad.
3. Guarda los registros como toca_portio_H.log, toca_portio_I.log,
   toca_portio_J.log y toca_portio_G.log antes de cada nuevo arranque.
   Anota circuito, cámara y cualquier anomalía. Si falla J, vuelve a I.
   Si falla I, vuelve a H. Para deshacer la prueba restaura la DLL y el INI.

Se mantienen la física, las cámaras, la niebla y la distancia de H.
El registro incluye posiciones del coche seguido y datos de hasta 120 ventanas.
