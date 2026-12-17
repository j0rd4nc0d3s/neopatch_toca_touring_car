# Fase 3 · Diseño pendiente de aprobación

La fase empieza tras cerrar el panorámico y aprobar el diseño y el plan. Tres opciones independientes en
`[toca-fix]`, desactivadas por defecto. Cada una tendrá su propio grupo de parches en memoria para el SHA-256
de 1.1a. Validar todos los bytes del grupo antes de escribir. Usar el proxy y las rutinas existentes de
generación de stubs RW → RX. Conservar la compatibilidad con 4:3, 16:9 y dgVoodoo2.

## Race60FPS

Objetivo de 60 imágenes distintas por segundo en carrera. Mantener el ritmo del menú, el tiempo de juego,
la física, los rivales y las repeticiones. La secuencia 0x44a511/0x44a516 llama a 0x412ab0 y a 0x469f9b.
También se llama a esta última desde 0x46370b. La comparación con [0x52ec90] en 0x469fec es una pista.
Hay que medir qué representa cada valor y cuándo se calcula el paso temporal.

Si la simulación ya acumula tiempo real, ajustar solo la espera en carrera y verificar los sistemas que
cuentan cuadros. Comparar trayectorias y velocidad a igualdad de tiempo e inputs. Si cambia la integración
física, conservar la cadencia original de simulación y estudiar si el motor permite presentar estados
intermedios. Si requiere interpolación nueva, volver a diseño para aprobación. Duplicar imágenes no cumple
el objetivo. No imponer un dt constante ni alterar el reloj global.

## DrawDistance

Con valor 1, multiplicar por 2,5 la distancia visible original de la carrera. Identificar qué controla la
selección de objetos, el recorte lejano y la niebla. Separar las cámaras de carrera de los demás llamadores
de 0x48f609. Aplicar el factor una vez sobre los valores originales. Conservar el plano cercano y el campo
de visión. Verificar límites de las listas de objetos y pérdida de precisión de profundidad.

## CheatsMenu

Propuesta de entrada en el menú del juego con sus controles y textos localizados. Mostrar solo trucos
cuya activación y desactivación se hayan verificado en 1.1a. Mantener las selecciones en memoria durante
la sesión, sin escribir partidas ni configuración del juego. Acordar la lista a partir del inventario
verificado antes de implementar. Comprobar navegación, retorno y reinicio con la opción desactivada.
