# 003 — burrTxt2 en Windows: arreglar checkInput

Estado: borrador. No aprobada, no implementar.

## Objetivo

Que `burrTxt2` resuelva puzzles en Windows cuando se lanza sin terminal interactiva, para
que `burrtxt2_cli_smoke` y la parte de `burrTxt2` de `just test-regression` dejen de
fallar ahí.

## Situación actual

- `checkInput()` (`src/burrTxt2.cpp`) llama a `select()` sobre `STDIN_FILENO` para saber
  si el usuario pulsó algo y así detener la búsqueda.
- En Windows se usa `select()` de Winsock, que solo acepta sockets. Con un pipe o la
  consola devuelve -1, y como la función devuelve un booleano, -1 cuenta como «hay
  entrada». `burrTxt2` imprime «abborting» y se detiene sin resolver.
- Efecto medido (2026-12-19): `just test-regression` falla en los 20 puzzles de ejemplo,
  siempre en la parte de `burrTxt2` (cuenta 0 ensamblajes); `burrTxt` pasa. Falla igual en
  el commit anterior a la rama `feature/kanel-resolucion`, así que es previo.
- El script de regresión ya llama bien: usa `-R` y un pipe abierto como entrada
  (`test/test_examples_regression.py`). No hace falta cambiarlo.

## Comportamiento propuesto

- En Windows, `checkInput()` solo debe devolver verdadero si hay entrada de verdad.
- En Linux y macOS no cambia nada.
- Un error de `select()` o una entrada cerrada no deben detener la búsqueda.

## Preguntas abiertas

1. **¿Cómo se detecta la entrada en Windows?** Opciones: `WaitForSingleObject` y
   `PeekNamedPipe` sobre el manejador de entrada; `_kbhit()` solo para consola; o tratar
   -1 como «sin entrada» en todas las plataformas. Cada una cubre casos distintos (pipe,
   consola, redirección desde archivo).
2. ¿Se mantiene que, con entrada legible (incluido el fin de archivo), el programa se
   detiene, como dice la nota del script de regresión? ¿O solo con una tecla?
3. ¿El arreglo va en esta rama de trabajo o en una aparte?

## Riesgos

- Es código del solver de línea de comandos que usan también las pruebas en Linux y macOS:
  hay que confirmar que ahí el comportamiento es idéntico.
- Si se trata -1 como «sin entrada», se puede ocultar un error real de `select()` en otras
  plataformas.
- No se puede comprobar en Linux ni macOS desde este equipo; dependería de la integración
  continua.

## Cómo se prueba

- `just test-all`: `burrtxt2_cli_smoke` debería pasar en Windows.
- `just test-regression`: la parte de `burrTxt2` debería coincidir con los valores de la
  versión 0.7.1.
- A mano: lanzar `burrTxt2 -R` con un pipe abierto y con la consola, y comprobar que
  resuelve y que una tecla lo detiene.
