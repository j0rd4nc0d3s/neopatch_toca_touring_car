# Fase 3 · Prueba de carrera en Windows

Guarda una copia de dinput.dll y toca_fix.ini fuera del directorio del juego.
Copia la DLL de prueba junto a tourcars.exe 1.1a. Los INI del ZIP suponen
el modo sin disco y la pantalla panorámica que ya funcionan en este equipo.
Si usas otra configuración, conserva tu INI y cambia únicamente Log, Race60FPS y DrawDistance.

Usa el mismo circuito, coche, cámara, clima, resolución y configuración de dgVoodoo2.
Desactiva los trucos y comprueba que no haya un límite externo inferior a 60 FPS.
Para cada pasada copia el INI correspondiente como toca_fix.ini, arranca el juego,
corre al menos 30 segundos y cierra. Guarda toca_portio.log con el nombre de la pasada
antes de arrancar la siguiente. El juego sobrescribe el registro.

| Pasada | Race60FPS | DrawDistance | Objetivo |
| --- | --- | --- | --- |
| A | 0 | 0 | Referencia a 30 FPS |
| B | 1 | 0 | Comprobar cadencia y velocidad |
| C | 0 | 1 | Comparar el horizonte con A |

En A y B mantén el acelerador desde la salida en la misma recta. Compara velocidad
y posición al mismo tiempo del cronómetro, semáforo, rivales, audio y repeticiones.
Comprueba el contador de FPS si ya lo tienes disponible. Una segunda prueba con
pausa y reanudación permite comprobar que el tiempo se recupera. Si el coche
o el reloj se aceleran, vuelve a A. En A y C captura el mismo punto de la pista
con referencias lejanas y comprueba la niebla y el retrovisor.

Devuelve los tres registros y las dos capturas con los ajustes utilizados.
El ZIP no instala nada. Para deshacer la prueba restaura la DLL y el INI anteriores.
