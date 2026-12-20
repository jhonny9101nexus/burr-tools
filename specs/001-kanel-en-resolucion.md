# 001 — Känel en la pestaña Resolución

Estado: hecha y cerrada (2026-12-20). Revisada en pantalla, incluido el caso sin barras
(`FourPieceTetrahedron`: sin tabla, sin casilla y sin divisor, antes y después de Iniciar).

## Objetivo

Ver el número Känel de las piezas de la solución que se está mirando sin salir de la
pestaña Resolución.

## Situación actual

- El número Känel, el del espejo y la longitud ya se ven en la ventana de Estado y en las
  listas de formas de las pestañas de formas y de problemas.
- En Resolución, las piezas aparecen en la lista de visibilidad (`PieceVisibility`) como
  bloques de color con la etiqueta `S1`, `S1.2`, etc. Un clic cambia cada pieza entre
  normal, rejilla e invisible. Ahí no se ve el número Känel.
- El cálculo ya existe: `kanelClassify()` en `src/lib/kanel.h`.

## Decisiones

1. **Dónde:** una tabla en el recuadro vacío del fondo de la pestaña Resolución.
2. **Qué muestra:** solo el número Känel. El espejo y la longitud siguen en la ventana de
   Estado.
3. **Orden:** por número Känel.
4. **Filas:** una por forma, con la cantidad (×N).
5. **Qué piezas:** solo las de la solución que se está viendo. La tabla cambia al pasar a
   otra solución.
6. **Visibilidad:** siempre visible cuando hay barras clasificables; sin casilla.

## Alcance

- Solo interfaz. No cambia el solucionador, el formato de archivo ni `kanel.cpp`.
- Sirve para las barras que `kanelClassify()` reconoce (cuadrícula de cubos, sección 2×2,
  longitud par de 6 o más).
- Las formas que no son barras clasificables no tienen fila.
- La lista de visibilidad actual se conserva.

## Criterios de aceptación

1. En un burr de 6 piezas, la tabla muestra una fila por cada forma de la solución, con su
   número Känel y su cantidad.
2. Las filas van en orden creciente de número Känel.
3. El número coincide con el de la ventana de Estado.
4. Una forma usada varias veces aparece una sola vez, con ×N igual al número de copias
   colocadas en esa solución.
5. Al cambiar de solución con el deslizador, la tabla se actualiza.
6. Sin solución seleccionada, o sin barras clasificables, no se ve la tabla y la pestaña
   queda como hoy.
7. La lista de visibilidad sigue funcionando.
8. Se lee bien en tema claro y en tema oscuro, y con la ventana angosta.

## Pruebas

- `just test-all`.
- Revisión en pantalla con un burr de 6, un puzzle sin barras y uno con varias copias de
  una misma forma, en ambos temas.

## Supuestos confirmados (2026-12-19)

- Cada fila lleva además el cuadrado de color y el nombre de la forma (`S3`, o `S3 -
  nombre`), igual que las listas de formas, para saber de qué pieza es el número.
- Como la tabla no muestra longitud, dos formas de distinta longitud y el mismo número
  Känel salen en filas separadas con el mismo número.
- La tabla comparte con la lista de visibilidad el espacio de abajo de la pestaña.
