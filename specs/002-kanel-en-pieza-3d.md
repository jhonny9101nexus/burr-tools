# 002 — Känel grabado en la pieza 3D

Estado: borrador. No aprobada, no implementar.

## Objetivo

Mostrar el número Känel grabado en la cara del extremo de cada barra, en la vista 3D de la
solución, como en los STL hechos con OpenSCAD. Una casilla «Mostrar Känel» lo oculta.

## Situación actual

- El número solo se ve en listas y en la ventana de Estado, no sobre la pieza.
- La vista 3D usa OpenGL clásico (`voxelframe.cpp`) y ya sabe exportar a imagen y a
  formatos vectoriales (gl2ps).
- El número se calcula con `kanelClassify()`.

## Comportamiento propuesto

- En la solución que se está viendo, cada barra clasificable muestra su número Känel en la
  cara del extremo.
- La casilla «Mostrar Känel» activa o desactiva el dibujo.
- Las barras que no se clasifican no llevan número.

## Preguntas abiertas

1. **¿En un extremo o en los dos?** Si es en uno, ¿cuál? (el de coordenada menor, el
   que más se ve desde la cámara, o el que usan tus STL.)
2. ¿La casilla va en la pestaña Resolución o en el menú de vista? ¿Viene marcada o
   desmarcada al abrir? ¿Se recuerda entre sesiones?
3. ¿Grabado de verdad (hundido) o solo dibujado encima de la cara?
4. ¿Qué color y qué tamaño? ¿Siempre el mismo o adaptado al color de la pieza?
5. ¿Se incluye en la exportación a imagen y a vectorial, o solo en pantalla?
6. ¿Debe seguir a la pieza durante la animación de desensamblaje?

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
