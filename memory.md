# Memoria del proyecto

Actualizada: 2026-12-19.

## Estado

- Känel en Resolución está hecho en `feature/kanel-resolucion` (3 commits, sin subir);
  falta confirmar el caso sin barras y correr las verificaciones previas al push.
- `feature/colores-piezas` está subida al fork. La Parte A de colores está
  hecha; lo que falta probar está en [specs/hechas.md](specs/hechas.md).
- `chore/arnes` contiene el arnés de trabajo.
- `master` no tiene todavía el estilo «Moderno», el tema oscuro, Känel ni los colores.

## Pendientes, en orden

1. Tapete 3D.
2. Video.
3. Antialiasing.
4. Parte B de colores: colorear el resultado a partir de una solución; dos piezas de la
   misma madera solo necesitan caer en zonas de esa madera.

## Decisiones

- El contorno va solo en las maderas oscuras, gris `#8E9AA8`, y solo en tema oscuro.
- Si un tono de madera queda por debajo de 3:1 de contraste, se informa; no se aclara sin
  avisar.

## Notas

- La spec 002 (Känel grabado en la pieza 3D) sigue en borrador, sin aprobar.
- La tabla Känel hace crecer la ventana la primera vez que aparece, y no la encoge.
- `burrtxt2_cli_smoke` falla siempre en Windows: con `meson test` desde la raíz no
  encuentra el ejecutable, y a mano termina con «did not finish».
