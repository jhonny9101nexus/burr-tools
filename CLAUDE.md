# CLAUDE.md — BurrTools JB

Versión modificada de [BurrTools](https://github.com/burr-tools/burr-tools).
Antes de empezar, lee [constitucion.md](constitucion.md) y [memory.md](memory.md).

## Idioma

Español colombiano, tuteando.

## Permisos

- Pregunta antes de hacer commit, push o borrar algo.
- No toques `master` ni las etiquetas sin permiso.

## Antes de dar algo por terminado

- Corre `just test-all`.
- En Windows, `burrtxt2_cli_smoke` es la única falla esperada. Cualquier otra es nueva.
- En Windows, `just test-all` siempre termina con código de error por
  `burrtxt2_cli_smoke`. Se da por bueno si esa es la única falla.
- En Windows, `just test-regression` falla en los 20 puzzles por la parte de `burrTxt2`:
  `checkInput` usa `select()` sobre la entrada estándar, que en Windows solo sirve para
  sockets, y `burrTxt2` aborta. Es la misma causa de `burrtxt2_cli_smoke`. Solo cuenta la
  parte de `burrTxt`; si esa pasa, se da por buena. Arreglo pendiente en
  [specs/003-burrtxt2-windows.md](specs/003-burrtxt2-windows.md).
- Separa lo que está probado de lo que solo compila.
- Antes de cada push, corre además `just test-regression`, `just build-release` y
  `just test-release`.
- `just check` es opcional mientras no esté verificado `cppcheck` en este equipo.
- En Windows, corre `just` desde Git Bash con las herramientas de MSYS2 UCRT64 en el
  `PATH`: `export PATH="/c/msys64/ucrt64/bin:$PATH"`.

## No tocar

- `src/lua/` ni `subprojects/`.
- `COPYING`, `AUTHORS` ni `COPYRIGHT`.

## Publicación

El repositorio es público y se distribuye bajo GPL v3. No publiques correos, rutas de
equipos ni otros datos personales en archivos ni mensajes de commit.

## Forma de trabajo

- Cada función nueva empieza con una spec en [specs/](specs/). Las decisiones de diseño
  las toma el usuario.
- Al cerrar una sesión, actualiza `memory.md`.

## Referencia técnica

@AGENTS.md
