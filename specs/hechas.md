# Funciones ya hechas

| Función | Qué hace | Falta probar |
|---|---|---|
| Traducción al español | Menú principal e interfaz | — |
| Desbordamientos de texto | Corrección en usos de `snprintf` | — |
| `ui-refresh` | Estilo 3D «Moderno» | — |
| `tema-oscuro` | Tema oscuro con color de acento | — |
| `kanel-panel` | Columnas Känel en las listas de formas | — |
| `kanel-resolucion` ([spec 001](001-kanel-en-resolucion.md)) | Tabla Känel de la solución en la pestaña Resolución, con divisor arrastrable | Ver abajo |
| `colores-piezas`, Parte A | Color propio por pieza, selector, paletas «Maderas» y «Clásica», contorno en maderas oscuras | Ver abajo |

«—» significa que no hay pendientes anotados, no que se haya probado todo.

## Falta probar en Känel en Resolución

- Que la tabla desaparezca sin dejar divisor al abrir un puzzle sin barras
  (`FourPieceTetrahedron.xmpuzzle`).
- Tabla con la ventana en una pantalla pequeña o con varios monitores.
- Que la ventana no se encoge sola al desaparecer la tabla (es así a propósito).
- Sin pruebas automáticas de la interfaz; solo está probado a mano.

## Falta probar en la Parte A

- Formatos vectoriales distintos de SVG.
- Modos anaglifo.
- Animación de desmontaje con el gris actual del contorno (`#8E9AA8`).
- Estilo «Aristas» con wengué: ahí el contorno está desactivado y no se ha decidido cómo
  debe leerse el wengué.
- Abrir en el BurrTools original un archivo guardado con color propio (`viewcolor`).
