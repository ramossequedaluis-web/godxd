# PapersPleaseDS

Proyecto homebrew original para Nintendo DSi XL, escrito en C con devkitPro/libnds.

## Flujo de pruebas
1. Compilar el archivo NDS.
2. Probar primero en melonDS.
3. Corregir errores de pantalla, controles y estabilidad.
4. Solo después probar en Nintendo DSi XL con TWiLight Menu++.

## Fase 4
Se incorporan tres escenas navegables: menú inicial, portada de periódico ficticia y aviso de selección laboral. La mesa de inspección ahora separa visualmente ventanilla/retrato y documento/sellos entre las dos pantallas. Se usan nombres, fechas y documentos inventados, junto con gráficos de texto provisionales.

## Controles
- Menú: A, START o toque para continuar.
- Periódico y aviso: A, B, START o toque para avanzar.
- Inspección: A aprobar, B denegar.
- Inspección táctil: mitad izquierda de la pantalla inferior para aprobar; mitad derecha para denegar.
- START en la mesa: volver al menú.

## Pendiente
Sprites propios, retratos ilustrados, documentos gráficos, sellos animados, audio, reglas de inspección, progresión y guardado persistente.

## Compilar
Desde un entorno con devkitPro instalado: `make`.

No se incluyen recursos originales protegidos de Papers, Please. Se usarán recursos propios o autorizados.
