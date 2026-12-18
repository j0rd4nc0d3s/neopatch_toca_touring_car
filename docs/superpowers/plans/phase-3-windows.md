# Fase 3 · Prueba 4 en Windows

Guarda una copia de dinput.dll y toca_fix.ini fuera del directorio del juego.
Copia la DLL de prueba junto a tourcars.exe 1.1a. Los INI del ZIP suponen
el modo sin disco y la pantalla panorámica que ya funcionan en este equipo.
Si usas otra configuración, conserva tu INI y cambia únicamente Log, Race60FPS, DrawDistance y OpponentDetail.

Usa el mismo circuito, coche, cámara, clima, resolución y configuración de dgVoodoo2.
Desactiva los trucos y comprueba que no haya un límite externo inferior a 60 FPS.
Para cada pasada copia el INI correspondiente como toca_fix.ini, arranca el juego,
corre al menos 30 segundos y cierra. Guarda toca_portio.log con el nombre de la pasada
antes de arrancar la siguiente. El juego sobrescribe el registro.

Usa calidad gráfica alta (High). Empieza por H. Para esta prueba bastan H, F y G
con la nueva DLL. Las carpetas A a E quedan como referencias opcionales.

| Pasada | Race60FPS | DrawDistance | OpponentDetail | Objetivo |
| --- | --- | --- | --- | --- |
| H | 1 | 3 | 1 | 60 FPS con detalle ampliado |
| F | 1 | 3 | 0 | 60 FPS con detalle original |
| G | 0 | 3 | 1 | 30 FPS con detalle ampliado |
| E | 0 | 3 | 0 | 30 FPS con detalle original |
| D | 1 | 1 | 0 | 60 FPS con distancia ×2,5 |
| C | 0 | 1 | 0 | 30 FPS con distancia ×2,5 |
| B | 1 | 0 | 0 | 60 FPS con distancia original |
| A | 0 | 0 | 0 | 30 FPS con distancia original |

H y F · Sigue a un rival en una recta con pocos coches cerca. Deja que se aleje
y compara cuándo pierde detalle. Si puedes, guarda capturas con la misma separación.
En un grupo grande siguen vigentes los límites originales de coches por modelo.

H y G · En lluvia, entra en la misma curva con la misma marcha y velocidad.
Suelta el acelerador en la misma referencia e intenta salirte por el mismo sitio.
Anota la curva y el segundo aproximado de la salida dentro de los primeros 90 s.
Indica si cambia el giro, la distancia recorrida o el tiempo hasta detenerte.
Si ves el avión, compara cuánto tarda en pasar entre dos referencias fijas
desde el coche parado. Indica el circuito.

Guarda toca_portio_H.log, toca_portio_F.log y toca_portio_G.log antes de cada
nuevo arranque. El registro incluye coordenadas del coche seguido, hasta 1200
muestras y 120 ventanas de carrera. No mide los mandos ni el agarre de los neumáticos.
Para deshacer la prueba restaura la DLL y el INI anteriores.
