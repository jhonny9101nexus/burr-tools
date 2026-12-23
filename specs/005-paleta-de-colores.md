# 005 — Paleta de colores que se queda abierta

Estado: aprobada con las decisiones de abajo. Sin implementar.

## Objetivo

Pintar las piezas como en Paint: abrir la paleta una vez, elegir un color, tocar una pieza
(en la lista o en la vista 3D), elegir otro color, tocar otra, y cerrar la paleta cuando yo
quiera. Hoy cada color exige abrir la ventana, elegir y verla cerrarse.

## Situación actual

- El botón «Color» (`BtnColShape`, pestaña Piezas, `mainwindow.cpp`) llama a
  `cb_ShapeColor`, que abre `pieceColorPicker_c::pick(...)`. Esa ventana es modal: el
  programa espera en un bucle `Fl::wait()` hasta que se cierra, y un clic en un color la
  cierra (`choose()` → `hide()`).
- La ventana tiene: lista desplegable de paletas (Maderas, Clásica y las guardadas), la
  cuadrícula de la paleta con nombres, los colores estándar (8 columnas), los recientes,
  «Más colores…» (selector completo de FLTK) y «Automático».
- Los recientes y las paletas se guardan en archivos junto a la configuración
  (`recentColorsFileName()`, `paletteFileName()`).
- «Colores de las piezas…» (menú Edición, `piececolorwindow_c`) también es modal. Sirve
  para cosas de conjunto: aplicar una paleta a todas, un solo color a todas, colores
  automáticos, guardar la paleta actual.
- El color de una pieza se cambia con `voxel_c::setViewColor` y se registra en
  `puzzleHistory` como un cambio estructural (`AK_ENTITIES_STRUCTURAL`).

## Comportamiento propuesto

1. **Sigue abierta.** El botón «Color» abre la paleta sin modal. El color elegido queda
   como «pincel» (se ve en la paleta). Las demás ventanas siguen funcionando.
2. **Pintar.** Con un pincel activo, un clic en una pieza de la lista de piezas, o en una
   pieza de la vista 3D, le pone ese color. El clic en la lista ya cambia la selección;
   con el pincel activo, además pinta. Para dejar de pintar: botón «Soltar pincel» o
   Esc; así la selección y la vista 3D vuelven a su uso normal.
3. **La cierro yo.** Se cierra con su botón de cerrar o con el botón «Color» otra vez. Un
   clic en un color no la cierra.
4. **Fija o flotante.** Dos modos: flotante (ventana propia, que se mueve) y fija (franja
   dentro de la ventana principal, a un lado de la vista 3D, como el panel Colores de
   Paint). Un botón de chincheta en la paleta alterna entre los dos.
5. **Recuerda cómo la dejé.** Se guardan en la configuración: modo, posición y tamaño de
   la ventana flotante, lado de la franja fija, y si estaba abierta al cerrar BurrTools.
6. **Cuentagotas.** Botón de cuentagotas en la paleta: el siguiente clic en una pieza (en
   la lista o en la vista 3D) toma su color como pincel. Toma el color guardado de la
   pieza, no el que se ve con la luz (ver preguntas).
7. **Deshacer.** Cada pieza pintada es un paso de «Deshacer» (el historial ya existe). Un
   arrastre que pinta varias piezas, si se aprueba, es un solo paso.
8. **«Automático»** sigue en la paleta, separado de los colores, y funciona como pincel.

## Qué permite FLTK para acoplarla

- FLTK 1.4 no trae un sistema de paneles acoplables (no hay `dock`). Lo que sí da:
  - Ventana no modal (`Fl_Window` normal, sin bucle propio) y `set_non_modal()`, que la
    mantiene encima de su ventana principal sin bloquearla.
  - `Fl_Group`/`Fl_Tile`/`Fl_Flex` para repartir la ventana principal. Una franja fija es
    un grupo más del diseño existente (`Layouter`).
  - Mover los mismos widgets entre un grupo y una ventana con `remove()`/`add()`, así que
    el mismo contenido puede vivir en los dos modos sin duplicar código.
- Lo que hay que hacer a mano: la chincheta que cambia de modo, soltar la franja a un lado
  u otro (no hay arrastrar-y-soltar de acoplamiento; se elige con un botón), y guardar la
  geometría. «Acoplar» arrastrando la barra hasta el borde no es realista con FLTK;
  propongo el botón de chincheta.
- Windows: la ventana flotante no puede tener modo de tema oscuro propio salvo que pase por
  `theme::titleBar`, que ya se usa para las demás.

## Qué hacer con «Colores de las piezas…»

Propuesta: se queda en el menú Edición, pero pasa a no modal y con el mismo contenido
(paleta completa, un color para todas, automáticos, guardar paleta). Lo que es de una
pieza (elegir un color y aplicar) vive en la paleta nueva. Así no se pierde nada y no hay
dos formas de elegir un color. Alternativa: quitarla y mover sus acciones de conjunto a un
menú dentro de la paleta nueva; es más limpio, pero mueve funciones que alguien ya usa.

## Decisiones (2026-12-22)

1. **Pincel al abrir:** ninguno; se activa al elegir un color.
2. **Clic en la vista 3D con pincel:** pinta siempre mientras haya pincel; Esc o «Soltar pincel» vuelve a lo normal.
3. **Pestañas que pintan:** Piezas, Problemas y Resolución, con la vista refrescada.
4. **Cuentagotas:** toma el color guardado de la pieza, no el que se ve en pantalla.
5. **Pieza con color automático:** el cuentagotas toma el color que muestra hoy; la pieza solo pasa a personalizada cuando se pinta con él.
6. **Fijar o flotar:** una sola chincheta que alterna.
7. **Lado de la franja fija:** **arriba por defecto**, como en Paint. Un segundo clic en la chincheta permite elegir otro lado (izquierda, derecha, abajo).
8. **«Colores de las piezas…»:** se queda en el menú Edición, no modal y con el mismo contenido.
9. **Arrastre sobre varias piezas de la lista:** pinta todas con un solo «Deshacer», en la segunda etapa.
10. **Etapas:** (a) paleta flotante con pintar y deshacer; (b) franja fija y recordar posición; (c) cuentagotas.

## Pruebas

- Lógica sin ventana: elegir color, pintar una pieza, deshacer, cuentagotas; la
  configuración que guarda y lee modo y geometría. Se prueba en `test/`.
- A ojo (el usuario): que la paleta quede abierta, pintar piezas desde lista y vista 3D,
  fijar/soltar, cerrar y reabrir BurrTools y ver que recuerda.

## Fuera de esta spec

Temas, y los colores de las piezas en el STL exportado.
