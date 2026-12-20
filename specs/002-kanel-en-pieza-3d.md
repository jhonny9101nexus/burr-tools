# 002 — Känel grabado en la pieza 3D

Estado: hecha en su versión plana (2026-12-20), revisada en pantalla. Falta contrastar con
una pieza impresa asimétrica (por ejemplo Känel 2): extremo de la muesca y sentido de
lectura.

## Objetivo

Mostrar el número Känel grabado en la cara de un extremo de cada barra, en la vista 3D de
la solución, como en los STL hechos con OpenSCAD. Una casilla «Mostrar Känel» lo oculta.

## Situación actual

- El número solo se ve en listas y en la ventana de Estado, no sobre la pieza.
- La vista 3D usa OpenGL clásico (`voxelframe.cpp`) y ya sabe exportar a imagen y a
  formatos vectoriales (gl2ps).
- El número se calcula con `kanelClassify()`. Devuelve el número **canónico**: el menor de
  los de las 8 rotaciones de la barra (ver «Decisiones», 1b). No dice hoy en qué extremo
  empieza la lectura.

## Comportamiento propuesto

- En la solución que se está viendo, cada barra clasificable muestra su número Känel en la
  cara de **un** extremo: el del inicio de la lectura Känel.
- La casilla «Mostrar Känel» activa o desactiva el dibujo.
- Las barras que no se clasifican no llevan número.

## Decisiones

1. **Un solo extremo** de cada barra, no los dos.
1b. **El extremo donde empieza la lectura Känel**, para que coincida con las piezas
   impresas. *El SCAD de puzzlecad pone el sello en el extremo de u = 2, igual que `kanel.cpp`; falta
   contrastarlo con la pieza impresa.*
2. **Casilla «Mostrar Känel»** en la pestaña Resolución, junto a la tabla Känel. Viene
   desmarcada al abrir y se recuerda entre sesiones.
3. **Dibujado encima de la cara**, con desplazamiento de polígono para evitar el
   parpadeo. El grabado hundido de verdad queda para una versión posterior.
4. **Tamaño fijo**, de unos 70 % de la cara de 2×2. **Color adaptado a la pieza**: claro
   sobre las oscuras y oscuro sobre las claras, para que se lea en las maderas y en los
   dos temas.
4b. **Rayita solo bajo el 6** (decisión del 2026-12-20; antes iba también bajo el 9, y se
   quitó al verla en pantalla): una barra corta debajo de cada 6 basta para que no se
   confunda con un 9 al verse al revés (911 visto desde el otro lado parece 116, pero un 6
   de verdad lleva su barra). El número va centrado por la tinta de sus dígitos, no por sus celdas.
5. **Exportación:** entra en la imagen exportada y no entra en la vectorial (gl2ps trata
   el texto distinto de la geometría; se probaría aparte).
6. **Animación de desensamblaje:** el número sigue a la pieza, dibujado con la misma
   transformación.
7. **Sentido del número en la cara** (renderizado el 2026-12-19 con OpenSCAD y puzzlecad
   2.3.1, `burr_set([24])`, vista de frente a la cara `x-` con los ejes visibles): vista la
   cara del extremo desde fuera, con la barra apoyada como en el SCAD, **«arriba» del
   número es +z** y **la línea se lee hacia −y** (en esa vista +y queda a la izquierda).
   Es decir, de la fila y = 1 hacia la fila y = 0, con las capas z = 0 abajo y z = 1 arriba,
   los mismos índices de `bitTable`. El número queda centrado en la cara y solo está en
   el extremo `x-` (el de u = 2); la cara `x+` va lisa. Pendiente solo de contrastar con
   una pieza impresa.
8. **Cara tapada por otra pieza:** no se hace ningún chequeo; el buffer de profundidad lo
   oculta, como a la pieza misma.

### Criterio de aceptación final

La función no se da por terminada hasta que se revise una pieza impresa asimétrica (por
ejemplo una Känel 2) contra lo que dibuja BurrTools para esa misma pieza:

- **1b:** el número está en el extremo de u = 2 (el de la muesca, en la Känel 2).
- **7:** el número se lee en el mismo sentido que en la pieza impresa (decisión 7).

Si la pieza impresa difiere, se corrige la convención en un solo sitio: la elección de
extremo y de giro de la función que calcula la orientación de la etiqueta. Las pruebas
automáticas y la revisión en pantalla no sustituyen este criterio.

### Qué define hoy el inicio de la lectura (revisado el 2026-12-19)

- El mapa de bits (`bitTable` en `src/lib/kanel.cpp`) numera las 4 celdas interiores de
  cada fila como u = 2, 3, 4, 5, con pesos crecientes: en la fila z=1, y=0 valen 1, 2, 4,
  8. Es decir, la lectura va de u = 2 hacia u = 5. **El inicio es el extremo del lado
  u = 2.** Eso ya está fijado en el código (es el contrato con las piezas impresas).
- Lo que **no** está fijado es qué extremo físico de la barra colocada es u = 2.
  `kanelClassify()` prueba las 8 rotaciones de la barra, incluida la que cambia un extremo
  por el otro, y se queda con el número menor. Devuelve el número, pero no qué rotación lo
  dio. Hay que añadirlo: junto al número, qué extremo (coordenada menor o mayor del eje
  largo) es u = 2, y cómo está girada la barra alrededor de su eje.
- Si la barra es simétrica de extremo a extremo, los dos extremos leen igual y vale
  cualquiera; se tomaría el de coordenada menor.

**Ejemplos.**
- *Känel 2* (máscara 1: solo falta la celda u = 2, y = 0, z = 1). La muesca está pegada a
  un extremo. Una barra con la muesca en el extremo de coordenada menor y otra con la
  muesca en el mayor dan las dos «2», pero el número va en el extremo de la muesca, que en
  cada barra es otro. Hoy el código solo diría «2» en las dos.
- *Känel 103* (máscara 102: faltan las celdas u = 3 y u = 4 de dos filas). Es simétrica de
  extremo a extremo; da igual en cuál se ponga.

**Qué falta confirmar con tus piezas.** El código sigue el mapa de puzzlecad, pero no sé en
qué extremo graba el número tu OpenSCAD. Con una pieza impresa asimétrica (por ejemplo una
Känel 2) hay que comprobar que el número está en el extremo de la muesca. Si no es así, se
invierte la convención en un solo sitio.

## Preguntas abiertas

Ninguna nueva. Quedan solo los dos puntos de «Pendiente de confirmar».

### Piezas reflejadas (revisado el 2026-12-19)

- **Decisión:** en la cara se escribe siempre el número de la tabla (el de la forma), y el
  extremo y el giro se calculan con el voxel tal como está colocado.
- **Lo que hace el solver:** al buscar ensamblajes solo coloca las piezas con rotaciones
  (`assembler_0.cpp` y `assembler_1.cpp` recorren `getNumTransformations()`, que no
  incluye las transformaciones con espejo). Las transformaciones con espejo solo se usan
  para descartar ensamblajes repetidos (`smallerRotationExists`). Una pieza y su espejo
  son **formas distintas** en el puzzle (por ejemplo 956 y 992), cada una colocada solo
  girada. Así, en una solución encontrada por BurrTools el voxel colocado siempre tiene el
  número de su forma.
- **Caso raro:** un ensamblaje que no viene del solver (archivo editado o importado con
  `assmimportwindow`) podría traer una transformación con espejo. Entonces el voxel
  colocado da el número de la pieza espejo; se escribe igual el número de la forma, y la
  orientación sale del voxel colocado. La prueba automática recorre las 48
  transformaciones para que ese caso no falle.

## Después

- **Spec 004, grabado de verdad** (por escribir, no empezada): el número hundido en la
  cara, con paredes y fondo, como en los STL de OpenSCAD, en vez de dibujado encima con
  desplazamiento de polígono (decisión 3). Tocaría la malla de la pieza, el estilo STL y la
  exportación STL; esta spec solo deja el número visible en pantalla.
  **Requisito:** el número grabado se muestra y se oculta con la misma casilla «Mostrar
  Känel», para poder quitarlo al grabar videos o cuando se quiera.

## Riesgos del dibujo 3D

- **Texto en OpenGL clásico:** no hay texto 3D listo. Hay que dibujar los dígitos como
  polígonos o líneas propios, o usar texturas. Elegir mal pesa en rendimiento o se ve
  borroso.
- **Orientación y espejo:** la cara tiene un solo sentido de lectura. Vista desde atrás o
  desde un extremo opuesto, el número puede salir al revés o reflejado.
- **Cara oculta:** en un burr ensamblado, muchos extremos tocan otras piezas o quedan
  dentro. Hay que decidir si el número se dibuja solo cuando la cara está expuesta.
- **Profundidad:** un dibujo en el mismo plano que la cara parpadea (z-fighting); hace
  falta un desplazamiento de polígono o geometría con relieve real.
- **Transformación de la pieza:** el extremo depende de la rotación colocada (24
  rotaciones) y de qué eje es el largo. El dibujo debe seguir el mismo camino que la
  pieza, también en la animación.
- **Barras largas y copias:** con longitud 8 el extremo cambia de sitio; varias copias de
  una forma repiten el número.
- **Legibilidad:** lejos de la cámara o con el zoom bajo, un número de 3 o 4 cifras en una
  cara de 2×2 puede ser ilegible o ruido visual.
- **Contraste:** sobre maderas oscuras o claras, el color del número debe leerse; se
  cruza con el contorno de las maderas oscuras y con el tema oscuro.
- **Piezas atenuadas o translúcidas:** el número debe desvanecerse con la pieza.
- **Selección y exportación:** no debe interferir con la selección con el ratón. En la
  exportación a imagen y a vectorial hay que decidir si entra; gl2ps trata el texto
  distinto que la geometría.
- **Estilos y modos de la vista:** estilo «Aristas», anaglifo y rejilla (visibilidad 1 y 2
  de la pieza) pueden requerir reglas propias.
- **Rendimiento:** muchas piezas con relieve real aumentan la geometría por cuadro.
- **Pruebas:** casi todo es visual, así que la verificación será revisión en pantalla; hay
  que dejar anotado qué casos se probaron.
