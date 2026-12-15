# Memoria del proyecto

Actualizada: 2026-12-14.

## Estado

- El trabajo está en `feature/colores-piezas`, subida al fork. La Parte A de colores está
  hecha; lo que falta probar está en [specs/hechas.md](specs/hechas.md).
- `chore/arnes` contiene el arnés de trabajo.
- `master` no tiene todavía el estilo «Moderno», el tema oscuro, Känel ni los colores.

## Pendientes, en orden

1. Känel en la pestaña Resolución ([spec 001](specs/001-kanel-en-resolucion.md)).
2. Tapete 3D.
3. Video.
4. Antialiasing.
5. Parte B de colores: colorear el resultado a partir de una solución; dos piezas de la
   misma madera solo necesitan caer en zonas de esa madera.

## Decisiones

- El contorno va solo en las maderas oscuras, gris `#8E9AA8`, y solo en tema oscuro.
- Si un tono de madera queda por debajo de 3:1 de contraste, se informa; no se aclara sin
  avisar.

## Notas

- `burrtxt2_cli_smoke` falla siempre en Windows: con `meson test` desde la raíz no
  encuentra el ejecutable, y a mano termina con «did not finish».
