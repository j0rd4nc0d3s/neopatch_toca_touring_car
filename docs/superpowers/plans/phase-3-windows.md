# Fase 3 · Prueba 3 en Windows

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
| D | 1 | 1 | Comprobar banderas y limpiaparabrisas a 60 FPS y ×2,5 |
| E | 0 | 3 | Comparar ×3 con C a 30 FPS |
| F | 1 | 3 | Comparar ×3 con D a 60 FPS |

Empieza por D con lluvia y cámara interior. Compara con C en la misma recta.
Cuenta los barridos del limpiaparabrisas en diez segundos y comprueba las banderas.
Si notas físicas aceleradas, indica en qué momento y si afecta al coche, a los rivales
o al cronómetro. Usa la misma marcha y el mismo punto de salida en ambas pasadas.

Después prueba F frente a D para aislar la distancia. Comprueba los objetos lejanos,
la niebla, el retrovisor y los posibles tirones. E permite hacer la misma comparación
con C a 30 FPS. A y B siguen disponibles como referencia con distancia original.

Guarda los registros de las pasadas realizadas y, si puedes, capturas desde el mismo
punto con ×2,5 y ×3. El ZIP no instala nada. Para deshacer la prueba restaura la DLL
y el INI anteriores.
