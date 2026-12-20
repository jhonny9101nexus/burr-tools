# Memoria del proyecto

Actualizada: 2026-12-20.

## Estado

- Känel en Resolución (spec 001) está hecho y cerrado (caso sin barras revisado) en
  `feature/kanel-resolucion`, que está **3 commits adelante de origin, sin subir** (solo
  commits de la spec 002; se sube con un push normal, sin forzar).
- Spec 002 (número Känel en la pieza 3D), aprobada, en `feature/kanel-en-pieza-3d`
  (sin subir). Hechos: commit 1 (orientación de la etiqueta), 2 (dígitos en OpenGL),
  3 (número en la vista 3D) y el de la rayita bajo el 6 y el 9.
  Commit 4 hecho (6f073f2): casilla «Mostrar Känel» en la línea del título
  «Känel» de la pestaña Resolución, con la clave `showkanel` en la configuración (quita la
  variable temporal `BURRTOOLS_SHOW_KANEL`). Commit 5 de documentos en curso.
- Revisado en pantalla por el usuario: tabla con tres filas, casilla recordada al reabrir y
  `FourPieceTetrahedron` sin tabla, casilla ni divisor. Spec 001 cerrada, spec 002 hecha en
  su versión plana.
- La spec 002 no se da por terminada hasta contrastar con una pieza impresa asimétrica
  (por ejemplo Känel 2): extremo de la muesca y sentido de lectura.
- Pendiente, sin tocar todavía: el 1 visto al revés se lee como L o S por su base (911
  volteado se lee «SL6»). Se resolvería con un 1 que tenga rasgos distintos (por ejemplo
  un pie o un gancho); decisión de diseño del usuario.
- La spec 004 (grabado de verdad, número hundido) está solo anotada en «Después» de la
  spec 002; su casilla debe ser la misma «Mostrar Känel».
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

- El correo de los commits nuevos es el noreply de GitHub, configurado solo en este
  repo; los commits ya subidos conservan el anterior.
- La tabla Känel hace crecer la ventana la primera vez que aparece, y no la encoge.
- `burrtxt2_cli_smoke` falla siempre en Windows: con `meson test` desde la raíz no
  encuentra el ejecutable, y a mano termina con «did not finish».
