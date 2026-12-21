# 004 — Känel grabado de verdad

Estado: **aprobada** (2026-12-21), con las decisiones de abajo. Rama: `feature/kanel-grabado`, creada desde
`feature/kanel-en-pieza-3d`. La prueba de viabilidad del bisel ya se hizo (ver abajo). Plan
de commits al final.

## Objetivo

Que el número Känel quede **hundido** en la cara del extremo de cada barra, con paredes y
fondo, como en los STL hechos con OpenSCAD. Hoy (spec 002) el número es un dibujo plano
puesto encima de la cara con desplazamiento de polígono; no cambia la forma de la pieza.

## Requisito ya decidido

El grabado se muestra y se oculta con la **misma casilla «Mostrar Känel»** de la pestaña
Resolución, para poder quitarlo al grabar videos o cuando se quiera.

## Decisiones tomadas (2026-12-20 y 2026-12-21)

1. **STL:** el grabado sale también en el STL exportado, con una **opción propia** en el
   diálogo de exportación, **desmarcada** por defecto. La casilla de pantalla no decide el
   STL.
2. **Profundidad:** 0,1 de celda, que con la celda impresa de **9 mm** son 0,9 mm. Con 4
   o 5 cifras: primero se muestra cómo se ve en **una sola línea**, y solo después se
   decide si se parte en dos.
3. **El «1»:** en un commit aparte, con tres candidatos vistos en pantalla antes de elegir.
4. **Velocidad:** se mide al marcar la casilla; las dos mallas se guardan solo si se nota.
5. **Estilos:** hundido real en **STL y Moderno**; el dibujo plano de la spec 002 se queda
   en **Voxel y Aristas**; todos con la misma casilla «Mostrar Känel».
6. **Fondo del hueco:** un poco más oscuro que la cara, como **último paso aparte**.

## Tamaño del trazo con la celda de 9 mm

Con el tamaño actual de la cifra (70 % de la cara de 2×2), el trazo más fino mide:

| Número | Trazo más fino | Con celda de 9 mm |
|---|---|---|
| 1 cifra (8) | 0,196 celdas | 1,76 mm |
| 2 cifras (24) | 0,140 | 1,26 mm |
| 3 cifras (824) | 0,089 | 0,80 mm |
| 4 cifras (6824) | 0,065 | 0,59 mm |
| 5 cifras (12345) | 0,059 | 0,53 mm |

Con boquilla de 0,4 mm, de 3 cifras hacia abajo el trazo sale bien (dos pasadas o más); con
4 y 5 cifras queda en el límite y puede salir irregular. Por eso, para 4 y 5 cifras
**primero se muestra en una línea** y después se decide si se parte en dos.

- **Grosor mínimo de trazo:** parámetro de la exportación, con aviso cuando el número no
  alcance. Valor inicial a decidir viendo el 4 y 5 cifras en pantalla.
- **Costo:** si no cabe, partirlo en dos líneas cambia la lectura (y la spec 002).

### Estilos de dibujo y dónde se hunde (decidido)

Hay **cuatro estilos de dibujo** (`renderStyle`, en `voxelframe.h`):

| Estilo | Qué es | Malla que usa |
|---|---|---|
| **Voxel** (`styleVoxel`, valor 0) | Cada voxel con sus líneas de bisel | `getDrawingMesh` (bisel redondeado) |
| **Aristas** (`styleEdges`, valor 1) | Caras planas con líneas negras en los bordes reales | `getFlatMesh` (sin bisel) |
| **STL** (`styleSTL`, valor 2) | La malla que produce la exportación: biseles y huecos entre piezas | `getSTLMesh` |
| **Moderno** (`styleModern`, valor 3) | La malla STL con luz suave, variables translúcidas y fondo en degradado | `getSTLMesh` |

**Por defecto viene «Voxel»** (`renderstyle`, valor 0, en `configuration.cpp`). Tu archivo
de configuración tiene guardado el 3 («Moderno»), que es el que usas.

- **Hecho clave:** STL y Moderno dibujan la **misma malla** que el exportador a STL (para
  cubos, `cubePolyhedron`). Hacer el hundido ahí da pantalla en esos dos estilos **y** el
  STL, con un solo código.
- **Decidido:** hundido real en **STL y Moderno**; en **Voxel y Aristas** se queda el
  dibujo plano de la spec 002, con la misma casilla. Es lo que cabe sin tocar el bisel
  redondeado de Voxel ni las líneas de Aristas.
- **Costo:** quedan dos formas de dibujar el número (plano y hundido), y el código de la
  spec 002 sigue vivo. En Voxel y Aristas el número no se ve hundido, y puede parecer raro
  que cambie al cambiar de estilo; lo mismo vale para el video si se usa Voxel.
- **Alternativa:** hundido en los cuatro estilos. Sería mucho más trabajo (el bisel de
  Voxel se arma celda por celda) y no está probado.

## Lo que se aprovecha de la spec 002

- Qué número, en qué extremo y con qué orientación: `kanelLabelPlacement` y
  `kanelClassify`, con sus pruebas.
- La forma de los dígitos: rectángulos en `kanelglyphs` (siete barras por dígito), sin
  dependencia de OpenGL. Todos van alineados con los ejes, así que la cara menos los
  dígitos es una región recta y no hace falta una resta booleana general.

## Prueba de viabilidad del bisel (hecha, sin tocar el proyecto)

**Pregunta:** ¿el bisel de la malla permite hundir el número sin romperla?

**Hallazgos**
- La malla de los cubos sale de `cubeMesh::generate` (tablas por vértice), **sin
  booleanas**. La cara plana del extremo de una barra de 2×2 celdas es un **único
  rectángulo de 2 triángulos y 4 vértices**, inset 0,07 celdas (hueco 0,02 + bisel 0,05)
  de cada borde. No hay vértices intermedios en el borde, así que no hay uniones en T que
  cuidar si se sustituye solo esa cara.
- La misma función (`cubePolyhedron`) arma la malla de pantalla (estilos STL y Moderno)
  y la del exportador (`stl_0`). Un parche ahí vale para ambos.

**Experimento** (programa suelto en el directorio temporal de la sesión, fuera del repo):
quito los 2 triángulos de la cara, armo una rejilla irregular con los bordes de los
rectángulos de los dígitos, pongo fondo, paredes y un marco de transición hacia el borde
del rectángulo, usando los rectángulos reales de `kanelLabelQuads`.

| Número | Triángulos antes → después | Aristas sin pareja | Volumen quitado vs. área × profundidad |
|---|---|---|---|
| 824 | 100 → 416 | 0 | −0,040990 = −0,040990 |
| 911 | 100 → 320 | 0 | −0,026476 = −0,026476 |
| 6 | 100 → 240 | 0 | −0,058356 = −0,058356 |
| 12345 | 100 → 554 | 0 | −0,024671 = −0,024671 |

Resultado: la malla queda **cerrada y orientada (cada arista aparece una vez en cada
sentido)** y el volumen quitado coincide con la teoría. **Es viable.**

**Lo que la prueba no cubre:** solo cubos (`GT_BRICKS`; los otros tipos de rejilla usan
otro generador y no llevan Känel); solo una barra de 2×2 con el extremo libre; no la
exportación completa ni la pantalla; la barra de longitud 8 y las piezas espejadas no se
probaron (la geometría del extremo es la misma, lo que cambia es el extremo elegido).
Tampoco probé una cara de extremo con una celda quitada: **comprobar** si la máscara
Känel permite esa situación.

## Cómo lo haría por dentro

1. **Geometría (`src/lib`):** una función nueva recibe la malla de `cubeMesh::generate`,
   el plano del extremo, el número y la profundidad. Hace lo del experimento: quita los 2
   triángulos de la cara, arma la rejilla con los bordes de los dígitos, y agrega fondo,
   paredes y un marco de 4 trapecios hasta el borde, sin vértices nuevos en el contorno.
2. **Dónde se llama:** en `cubePolyhedron` (`cubepoly.cpp`), antes de pasar la malla a
   `Polyhedron`. Los dos usuarios son `voxel_0_c::getSTLMesh` (pantalla) y `stl_0`
   (exportación). La pieza tiene que decir qué extremo y qué número graba.
3. **Fondo más oscuro (decisión 6):** la malla es de un color por pieza, así que el fondo
   se separa en un lote propio de triángulos y se dibuja con el color oscurecido. Es el
   cambio menos sencillo de la parte de pantalla.
4. **Exportación:** los parámetros nuevos (grabar o no, profundidad, grosor mínimo de
   trazo) entran como parámetros del exportador, igual que los de hoy.
5. **Pantalla:** `voxelframe` pide la malla con o sin grabado según la casilla y la
   invalida al cambiarla. Medir ese cambio (decisión 4).
6. **Pruebas:** la rejilla y las paredes se prueban sin pantalla, con los mismos
   chequeos del experimento: malla cerrada, volumen quitado igual a área por profundidad,
   cero aristas sin pareja. El aspecto se revisa en pantalla y con una pieza impresa.

## Qué partes del código toca

- Núcleo: `src/lib/cubepoly.cpp` (donde se inserta), un archivo nuevo en `src/lib` para la
  geometría del grabado, `stl.h` y `stl_0.*` (parámetros). `stl_2` y las rejillas que no
  son cubos quedan fuera, salvo que decidas lo contrario.
- Dígitos: `src/gui/kanelglyphs.*`, que habría que **mover a `src/lib`** para que el
  núcleo y el exportador los usen sin depender de la interfaz.
- Interfaz: `voxelframe.cpp` (malla, casilla y lote del fondo), `mainwindow.cpp`,
  `stlexport.cpp` (la opción nueva).
- Pruebas: `test/` (geometría del grabado, mallas cerradas).
- No toca `src/lua/` ni `subprojects/`.

## Velocidad (decisión 4)

- Girar y animar no cambian: el grabado vive dentro de la malla de cada pieza, que ya
  está en una lista de dibujo.
- Al marcar o desmarcar la casilla hay que rehacer la malla y la lista de las piezas con
  número. La geometría extra es de unos cientos de triángulos por pieza (de 100 a 554 en
  la prueba), poco frente a una pieza con muchas celdas. **No está medido en pantalla**:
  se mide al implementar y las dos mallas se guardan solo si se nota.

## Riesgos

- Mallas no cerradas: sin STL válido no hay impresión. La prueba de viabilidad salió
  limpia, pero con una sola barra.
- Trazos demasiado finos para imprimir (ver «Tamaño del trazo»).
- Dos caminos de dibujo del número (ver «Estilos»).
- El fondo oscuro necesita un lote de triángulos aparte (punto 3).
- Espejos: el número de una pieza espejada se calcula antes de transformar, como en la
  spec 002; hay que repetir esa regla en la exportación.

## Aceptación

- Mallas cerradas y sin huecos, con prueba automática.
- Revisión en pantalla (STL y Moderno): hundido visible, casilla que lo muestra y lo
  oculta, fondo más oscuro.
- STL abierto en un visor externo: el hueco aparece y el número se lee.
- Una pieza impresa con el número grabado, leído en el sentido correcto (el mismo criterio
  de aceptación final de la spec 002).

## Plan de commits

Cada commit se muestra con su diff y `just test-all` antes de hacerlo; nada se sube sin
orden. Las pruebas van primero y se ven fallar en rojo.

1. **Mover los dígitos a `src/lib`.** `kanelglyphs.*` pasa de `src/gui` a `src/lib` (con
   `meson.build` y los `#include`) sin cambiar el comportamiento. Las pruebas `[glyphs]`
   siguen igual.
2. **Geometría del grabado, sin pantalla ni exportación.** Archivo nuevo en `src/lib` con
   la rejilla, el fondo, las paredes y el marco, más sus pruebas: malla cerrada, cero
   aristas sin pareja, volumen quitado igual a área por profundidad, para varios números y
   para 1 a 5 cifras (en una línea).
3. **Engancharlo a la malla de cubos.** Llamada desde `cubepoly.cpp` con extremo, número y
   profundidad; pruebas sobre una barra real (longitud 6 y 8, pieza espejada, orientación
   del extremo) y que sin grabado la malla sea idéntica a la de hoy.
4. **Pantalla: estilos STL y Moderno.** Casilla «Mostrar Känel» pide la malla con o sin
   grabado y la invalida al cambiarla; Voxel y Aristas siguen con el dibujo plano. Se mide
   el cambio de casilla (decisión 4) y se anota el resultado. Revisión en pantalla tuya.
5. **Exportación STL.** Opción propia desmarcada, profundidad y grosor mínimo de trazo con
   su aviso; prueba del STL escrito (abierto y releído, cerrado) y revisión en un visor
   externo.
6. **El «1»** (decisión 3), en commit aparte: tres candidatos en pantalla, eliges tú y se
   ajustan el ancho, el centrado y las pruebas `[glyphs]`.
7. **Fondo del hueco más oscuro** (decisión 6), como último paso: lote propio de triángulos
   del fondo, dibujado con el color oscurecido.
8. **Documentos:** `specs/hechas.md`, `memory.md` y el estado de esta spec.

Los pasos 4 y 5 son los que necesitan tu revisión en pantalla. El 6 y el 7 se pueden
intercambiar sin problema; el 6 no depende del grabado.
