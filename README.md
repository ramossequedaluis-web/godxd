# PapersPleaseDS

Proyecto homebrew original para Nintendo DSi XL, escrito en C con devkitPro/libnds.

## Flujo de pruebas
1. Compilar el archivo NDS.
2. Probar primero en melonDS.
3. Corregir errores de pantalla, controles y estabilidad.
4. Solo después probar en Nintendo DSi XL con TWiLight Menu++.

## Estado actual
Fase 3: interfaz de inspección reorganizada con jerarquía de color, tarjeta de identidad de demostración y botones táctiles separados para aprobar/denegar. Los datos del solicitante son ficticios. El guardado persistente, los gráficos de sprites, el audio y las reglas completas siguen pendientes.

## Controles
- A: aprobar.
- B: denegar.
- Tocar la mitad izquierda de la zona inferior: aprobar.
- Tocar la mitad derecha de la zona inferior: denegar.
- START: volver al menú.

## Compilar
Desde un entorno con devkitPro instalado: `make`.

No se incluyen recursos originales protegidos de Papers, Please. Se usarán recursos propios o autorizados.
