# 006 — Botón de un clic para el tema oscuro y claro

Estado: aprobada con las decisiones de abajo. Sin implementar.

## Objetivo

Cambiar entre tema oscuro y claro con un solo clic, ver el cambio al instante y que
BurrTools recuerde el último elegido.

## Situación actual

- El tema es la opción `theme` (0 claro, 1 oscuro) de la configuración, en la ventana de
  Configuración (`configuration.cpp`, lista «Tema»). El texto de la opción de acento dice
  que se aplica **al reiniciar**.
- `main.cpp` llama una vez a `theme::apply(config.darkTheme(), config.accentColour())`
  antes de crear las ventanas. `theme::apply`:
  - guarda `isDark`;
  - en oscuro, cambia los colores base de FLTK (`Fl::background`, `background2`,
    `foreground`, `FL_SELECTION_COLOR`), instala las cajas propias y la función de
    contraste, y los colores de los tooltips;
  - en Windows registra `darkenNewWindows`, que pone la barra de título oscura a cada
    ventana nueva (`theme::titleBar`);
  - en claro no hace nada (los colores de FLTK por defecto).
- Los widgets leen `theme::...()` **cuando se construyen** (`color(theme::list(color()))`,
  `selection_color(theme::buttonSelection(...))` en `BlockList.h`, `Layouter.h`,
  `WindowWidgets.h`, `buttongroup.cpp`, etc.), así que cambiar el tema con la ventana
  abierta no repinta lo que ya existe. Otros dibujan al vuelo con `theme::...()`
  (`kanelpanel.cpp`, `BlockList.cpp`, vista 3D, contorno de maderas oscuras) y esos sí
  seguirían el cambio al redibujar.
- Las imágenes de los iconos (`Images.cpp`) ya cambian con `theme::dark()` al crearse.

## Cómo hacerlo

1. **Botón.** Un botón de un clic que alterna `config` `theme` y guarda la configuración.
2. **Al instante.** Dos caminos:
   - **A. Recorrer los widgets** y reaplicar colores: un `theme::reapply()` que repite lo
     de `apply` y luego recorre todas las ventanas y widgets reasignando `color`,
     `selection_color`, `labelcolor` y cajas, con `redraw()`. Es lo más fiel, pero cada
     widget que hoy lee `theme::` solo al construirse hay que enseñarle a releerlo; son
     unos veinte sitios.
   - **B. Reconstruir la ventana principal** con el tema nuevo: se guarda el estado (puzzle
     abierto, pestaña, selección, vista 3D), se destruyen y crean las ventanas. Cambia más
     código a la vez y es más frágil con el puzzle abierto, pero reutiliza lo que ya existe
     sin tocar los widgets uno a uno.
   - Sugerencia: **A**. Menos riesgo para el puzzle abierto, y deja listo que lo
     que se dibuje a mano siga el tema.
3. **Recuerda el último.** Ya existe la opción `theme` en la configuración; el botón la
   actualiza y la escribe al cambiar, sin esperar al cierre.
4. **Ventanas abiertas.** Las ventanas ya abiertas (Configuración, paleta, etc.) se
   repintan con el resto; en Windows se repone la barra de título (clara u oscura).

## Dónde ponerlo

Candidatos:
- **Barra de estado** (`statusline.cpp`), junto a los botones de estilo 3D: ya tiene
  botones de un clic con icono y es donde está lo que cambia la vista. Sugerencia.
- **Barra de menú**, a la derecha (un botón sol/luna): visible siempre.
- **Menú** (Ver o Edición) con una entrada «Cambiar tema»: lo más discreto, pero no es de
  un clic.

Icono: sol/luna. Tooltip: «Cambiar entre tema oscuro y claro».

## Decisiones (2026-12-22)

1. **Dónde va el botón:** en la barra de estado, junto a los botones de estilo 3D.
2. **Cómo se aplica al instante:** recorrer los widgets y reaplicar colores (`theme::reapply()`); no se reconstruye la ventana.
3. **Lista «Tema» en Configuración:** se queda, sincronizada con el botón.
4. **Color de acento:** también cambia al instante, sin reiniciar.
5. **Primer arranque:** no sigue al tema de Windows; claro hasta que se cambie.
6. **Atajo de teclado:** ninguno por ahora.

## Pruebas

- Lógica sin ventana: el botón alterna el valor, se guarda y se vuelve a leer;
  `theme::dark()` cambia y `reapply()` es idempotente. Se prueba en `test/`.
- A ojo (el usuario): alternar con el puzzle abierto en cada pestaña, con la paleta abierta
  y la Configuración abierta; cerrar y abrir BurrTools y ver que recuerda el último.

## Fuera de esta spec

Un tema nuevo, nuevos colores de acento, seguir el tema de Windows.
