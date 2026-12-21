# A2 · Mando Xbox mediante Xidi en TOCA 1.1a

Arquitectura elegida. Diseño y [plan](../plans/2026-12-21-xidi-a2.md) aprobados con la condición de preservar las funciones existentes.
La primera entrega será una prueba reversible. Solo el usuario valida entrada y vibración en Windows 11.

## Objetivo y límites

Conservar la respuesta original del coche y reproducir mediante los motores Xbox los efectos que
ya genera el juego. Mantener NeoPatch como dinput.dll y delegar en una sola instancia de Xidi
las llamadas DirectInput y las dos consultas WinMM del joystick. El resto de WinMM sigue su
ruta actual, incluidos MCI, waveOut y temporización. No tocar física, dificultad, asistencias,
TOURCARS.CFG, ejecutable en disco, dgVoodoo2 ni ajustes globales. Sin vibración sintética,
Hookshot, emulación de teclado ni nuevas curvas de entrada.

## Evidencia estática y preguntas abiertas

Solo [1.1a](../../re-notes-1.1a.md), PE32 de 790016 bytes, base 0x400000,
SHA-256 `8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba`.
Las direcciones son virtuales. Antes de intervenir comprobar también importaciones y bytes.

| Lugar | Observación | Implicación |
|---|---|---|
| 0x49325E, 0x493280 | DirectInputCreateA 0x0500, EnumDevices joystick conectado | Conservar versión y argumentos |
| 0x49330E–0x49337B | Device2A, GetCapabilities, máscara 0x100 | Saber si Xidi anuncia FFB |
| 0x47E98D–0x47EAB8 | Formato de 80 bytes y 44 objetos, cooperativo 0x09, autocentrado 1, deadzone 5000, Acquire | Registrar resultados sin cambiar propiedades |
| 0x47EC06, 0x47ECAA | CreateEffect ConstantForce y Sine, dos ejes | Comprobar ambos HRESULT y punteros |
| 0x47ED3A, 0x47EDBF | SetParameters con DIEP_START | Verificar reproducción, parada y cierre |
| 0x4924D3, 0x492709, 0x492FDA | joyGetPosEx, 52 bytes, máscara 0x83, sondeo de ID 0–15 | X, Y y botones, doce máscaras observadas, sin POV ni tercer eje |
| 0x4933E0 | joyGetDevCapsA con índice del recorrido | Contrastar orden WinMM y DirectInput con más de un dispositivo |

El recorrido de detección puede consultar WinMM antes de crear DirectInput. En 0x472F4B
se llama a 0x492F60 y en 0x472F60 a 0x4930D1, que contiene la creación DirectInput.
Registrar la secuencia real desde el arranque. Quedan por validar la polaridad de Y, la
navegación, los dispositivos preferidos, la reconexión y la respuesta física a cada efecto.
El soporte estático de FFB no garantiza éxito de CreateEffect ni vibración perceptible.

## Configuración propuesta

En la sección existente de toca_fix.ini añadir una sola clave opcional.

```ini
[toca-fix]
Xidi=0
```

Solo el valor 1 activa A2. Ausencia, valor inválido o 0 conservan la ruta original incluso
con la DLL presente. Log=1 controla el diagnóstico de NeoPatch por separado. Tras cambiar
opciones reiniciar el juego. Sin búsqueda de DLL configurable.

Usar Xidi v5.0.0 Win32 del usuario junto al EXE. La copia local de Xidi.32.dll tiene SHA-256
`771c991cfbf7d02dc58eb1a83ca39a68b1a029446cfef1f8875150de6aca38a8`.
Sirve para reproducir el ensayo y no acredita la procedencia del paquete.
Perfil de ensayo Xidi.ini basado en
[Colin](https://github.com/j0rd4nc0d3s/neopatch_colin_mcrae_rally/blob/main/xidi/Xidi.ini).

```ini
[Mapper]
Type = Custom

[CustomMapper]
Template = StandardGamepad
StickLeftY = Null
TriggerRT = Axis(Y, -)
TriggerLT = Axis(Y, +)
```

Probar primero el reparto de motores de la plantilla. Comparar después con
`ForceFeedback.LeftMotor = Disabled` y `ForceFeedback.RightMotor = SingleAxis(X, -)`
en CustomMapper. Mantener la opción que mejor conserve los efectos sin vibración residual.
Y combinado puede cancelar aportaciones simultáneas. Verificar reposo, extremos y ambos
gatillos juntos. No prometer freno y acelerador independientes. Documentar botones y menús
solo tras probarlos. Para diagnóstico añadir [Log] con Enabled=yes y Level=1 en Xidi.ini.

## Selección del proveedor

1. Reutilizar la comprobación de build en src/portio.c. Incluir Xidi en la decisión de
   calcular el hash aunque estén desactivados todos los demás parches. Si falla, conservar
   el forwarder actual. El fallo de A2 no debe desactivar otros parches válidos.
2. Durante el arranque preparar solo las entradas WINMM.dll de la IAT del EXE para
   joyGetDevCapsA (0x6364D0) y joyGetPosEx (0x6364D4). Verificar nombres, límites,
   destinos originales y llamadas FF 15 D0 64 63 00 o FF 15 D4 64 63 00 según corresponda.
   Rechazar conflictos con redirecciones ajenas. Guardar originales antes de escribir.
   Validar el grupo entero y revertir escrituras parciales y protecciones ante fallo.
   Mantener wrappers en paso directo si falla la restauración y registrar el error.
   Empezar con sistema para las tres entradas. Solo pasar a pendiente cuando ambas
   escrituras estén verificadas. Cualquier fallo fija sistema también para DirectInput.
   No alterar IAT de bibliotecas ni el hook genérico de archivos.
3. Fuera de DllMain, la primera entrada en cualquiera de las tres funciones elige
   proveedor una sola vez. Verificar en diagnóstico que las llamadas provienen de código
   normal del juego tras la carga. No cargar Xidi ni esperar a otros hilos bajo loader lock.
   Construir ruta absoluta Unicode junto al EXE, rechazar truncamiento, limitar búsqueda
   de dependencias al directorio de la DLL y System32. No cambiar el directorio de trabajo.
4. Resolver los tres símbolos de [Xidi.def v5.0.0](https://github.com/samuelgr/Xidi/blob/v5.0.0/Xidi.def)
   en una tabla privada con ABI WINAPI x86. Usar dinput_DirectInputCreateA,
   winmm_joyGetDevCapsA y winmm_joyGetPosEx. Respetar UINT_PTR para el ID de caps,
   tamaños, argumentos, memoria de salida y retornos. Mantener el módulo vivo mientras
   existan interfaces. No usar dinput.dll, dinput8.dll ni winmm.dll locales de Xidi.
5. Publicar una única tabla inmutable para ambas API. Estados posibles desactivado,
   pendiente, inicializando, sistema y Xidi. Serializar la primera selección sin mantener
   el bloqueo del log durante la carga. Si hay reentrada del inicializador, cancelar la
   selección de Xidi y usar originales, sin esperar al propio hilo. Probar concurrencia
   y evitar esperas circulares. Ante DLL ausente, arquitectura incorrecta, dependencia
   o símbolo faltante, fijar sistema hasta reinicio. Usar el forwarder de sistema existente
   y los originales WinMM sin repetir intentos por fotograma.
6. Una vez entregado un resultado de Xidi, propagar errores normales de dispositivo,
   desconexión o efectos. Cambiar de proveedor a mitad de partida invalidaría índices y
   objetos COM. Si falla la compatibilidad, cerrar y volver a Xidi=0. No reasignar mandos
   por conjetura. Si el orden diverge, bloquear publicación y estudiar la correspondencia.

La carga directa usa exportaciones específicas de v5.0.0. Validar en Windows la inicialización
y la lectura de Xidi.ini. Si falla, detener A2 y presentar evidencias antes de cambiar de arquitectura.

## Diagnóstico y aceptación

En el caso A, instrumentar las llamadas WinMM del EXE en modo observación con Xidi=0
sin activar la selección de proveedor ni cargar Xidi. Estas sondas solo existen en la
compilación diagnóstica con Log=1.

Compilación de ensayo con trazas opcionales en toca_portio.log. Con Log=1 registrar una vez
build, proveedor, ruta, motivo de retorno al sistema y orden de entrada. Registrar ID, nombre,
GUID, capacidades, cambios de botones, mínimos, centro, máximos y cambios de error. Limitar
muestras continuas a 5 por segundo por dispositivo. Separar llamadas de detección de uso real.
Capturar resultados COM en los puntos de llamada verificados de 1.1a solo en la variante
diagnóstica, preservando registros, flags, pila, referencias y retornos. Registrar creación,
parámetros, inicio, parada y liberación, agregando repeticiones. No instalar trazas COM en
la versión normal. Comparar con una ejecución sin instrumentación.

Aceptar si los dos gatillos y dirección responden, los efectos se crean y se sienten en el
mando correcto, cesan al salir, y teclado, controles clásicos, música y rendimiento conservan
la referencia. Describir limitaciones de menú y reconexión observadas. Cualquier bloqueo,
motor persistente, cruce de dispositivos o regresión exige investigación antes de publicar.

## Instalación y retirada

Instalador opcional y desmarcado. Permitir seleccionar la copia Win32 v5.0.0 del usuario,
validar arquitectura y exportaciones sin ejecutar la DLL, mostrar destino y respetar DryRun.
Detectar proxies conflictivos, conservar INI y archivos preexistentes, pedir confirmación
antes de sustituir y ofrecer copia de seguridad. Activar la clave al final de una instalación
correcta. Cancelar o fallar deja la configuración anterior intacta. Registrar qué se añadió.
Para revertir, cerrar el juego, desactivar Xidi, restaurar copias y retirar solo archivos
añadidos por esta opción. Conservar dinput.dll de NeoPatch. Sin descargas ni redistribución
de Xidi. Cualquier futura distribución requiere revisar BSD-3, ThirdParty y pedir autorización.
