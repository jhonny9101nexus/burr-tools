# 001 — Känel en la pestaña Resolución

Estado: borrador. Faltan las decisiones de diseño.

## Objetivo

Ver el número Känel de las piezas de un problema sin salir de la pestaña Resolución.

## Situación actual

- El número Känel, el del espejo y la longitud ya se ven en la ventana de estado y en
  las listas de formas de las pestañas de formas y de problemas.
- En Resolución, las piezas aparecen en la lista de visibilidad (`PieceVisibility`) como
  bloques de color con la etiqueta `S1`, `S1.2`, etc. Un clic cambia cada pieza entre
  normal, rejilla e invisible. Ahí no se ve el número Känel.
- El cálculo ya existe: `kanelClassify()` en `src/lib/kanel.h`.

## Alcance

- Solo interfaz. No cambia el solucionador, el formato de archivo ni `kanel.cpp`.
- Sirve para las barras que `kanelClassify()` reconoce (cuadrícula de cubos, sección 2×2,
  longitud par de 6 o más).

## Criterios de aceptación

1. En un burr de 6 piezas se puede leer el número Känel de cada pieza en Resolución.
2. El número coincide con el de la ventana de estado.
3. La longitud acompaña siempre al número, porque Känel no la describe.
4. En un puzzle sin barras clasificables, la pestaña se ve igual que hoy.
5. El cambio de visibilidad de las piezas sigue funcionando.
6. Se lee bien en tema claro y en tema oscuro.

## Pruebas

- `just test-all`.
- Revisión en pantalla con un burr de 6, un puzzle sin barras y uno con varias copias de
  una misma forma, en ambos temas y con la ventana angosta.

## Decisiones de diseño (preguntas)

1. **Dónde se muestra:** ¿dentro de cada bloque de la lista de visibilidad, en una tabla
   aparte debajo de ella o en el texto de ayuda al pasar el ratón?
2. **Qué datos:** ¿solo Känel y longitud, o también el número del espejo?
3. **Orden:** ¿las piezas en el orden actual (`S1`, `S2`…) u ordenadas por número Känel?
4. **Copias:** si una forma se usa varias veces, ¿se repite el número en cada copia o se
   muestra una sola vez con la cantidad?
5. **Qué piezas:** ¿todas las del problema o solo las que usa la solución seleccionada?
6. **Activación:** ¿siempre visible cuando aplica, o con una casilla para ocultarlo?
