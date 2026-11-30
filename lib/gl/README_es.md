# OpenGL por software para QBLike

[English](README.md)

QBLike dibuja un subconjunto de **OpenGL 1.2** por sí mismo, por software, sobre la página activa de
`SCREEN 13`. Esta carpeta tiene `GL.BI`, con las constantes (con los valores reales de OpenGL) y el SUB
`glPalette332`. Cómo usarlo se explica en [EXTENSIONES_es.md](../../EXTENSIONES_es.md#gráficos-3d-opengl);
este archivo enumera todas las funciones y en qué se diferencian de OpenGL. Ejemplos:
`examples/GLCUBE.BAS` (un cubo iluminado y con textura) y `examples/VOXEL.BAS` (un mundo de bloques).

## Convenciones

- Constantes: `GL_TRIANGLES` se escribe `GL.TRIANGLES`, `GL_TEXTURE_2D` es `GL.TEXTURE.2D` (los nombres de
  QBasic no admiten `_`).
- Las instrucciones llevan los argumentos sin paréntesis (`glVertex3f x, y, z`) o, como en C, todos entre
  paréntesis (`glVertex3f(x, y, z)`). Funciones: `glGetError`, `glIsEnabled(cap)`, `glGenLists(n)`,
  `glIsList(lista)`, `glIsTexture(tex)`.
- *array* es un argumento puntero: un elemento de un array (`a(i)`), un campo de un array de `TYPE`
  (`v(i).x`), un array entero (`a()`) o una variable. Los datos `GL.UNSIGNED.BYTE` y `GL.BYTE` se leen (o
  escriben) como los bytes del array en memoria, igual que en C, así que un `LONG` contiene un color RGBA:
  `&HAABBGGRR`. El resto de datos se leen como valores, elementos consecutivos (o campos consecutivos de
  los registros `TYPE`), sea cual sea el tipo numérico. Una separación (*stride*) en bytes salta esos
  bytes de elementos BASIC; con arrays de `TYPE`, usa `LEN(registro)`. Un número en lugar de un array es
  un puntero NULL (solo lo admite `glTexImage2D`).
- Las formas `...v` (`glVertex3fv`, `glColor4fv`, `glLightfv`...) leen valores consecutivos del array,
  sea cual sea la letra antes de la `v` (`glColor3ubv` lee valores de 0 a 255).

## Funciones

| Grupo | Funciones |
|---|---|
| Estado | `glEnable`, `glDisable`, `glIsEnabled`, `glGetError`, `glFlush`, `glFinish`, `glHint` |
| Buffers | `glClear`, `glClearColor`, `glClearDepth`, `glColorMask`, `glDepthMask` |
| Viewport | `glViewport`, `glScissor`, `glDepthRange` |
| Fragmentos | `glDepthFunc`, `glAlphaFunc`, `glBlendFunc`, `glBlendColor`, `glPolygonOffset` |
| Polígonos | `glCullFace`, `glFrontFace`, `glShadeModel`, `glPolygonMode`, `glLineWidth`, `glPointSize` |
| Niebla | `glFogf`, `glFogi`, `glFogfv`, `glFogiv` |
| Consultas | `glGetFloatv`, `glGetDoublev`, `glGetIntegerv`, `glGetBooleanv` (*pname*, *array*) |
| Matrices | `glMatrixMode`, `glLoadIdentity`, `glPushMatrix`, `glPopMatrix`, `glLoadMatrixf`/`d`, `glMultMatrixf`/`d`, `glTranslatef`/`d`, `glRotatef`/`d`, `glScalef`/`d`, `glFrustum`, `glOrtho`, `gluPerspective`, `gluLookAt`, `gluOrtho2D` |
| Modo inmediato | `glBegin`, `glEnd`, `glVertex2`/`3`/`4` + `f d i s` (y `...v`), `glColor3f`/`d`, `glColor4f`/`d`, `glColor3ub`, `glColor4ub` (y `...v`), `glTexCoord1f`/`d`, `glTexCoord2f`/`d`/`i`/`s`, `glTexCoord2fv`/`dv`, `glNormal3f`/`d`/`i`/`s`/`b`, `glNormal3fv`/`dv`, `glRectf`/`d`/`i` |
| Arrays de vértices | `glVertexPointer`, `glColorPointer`, `glTexCoordPointer` (*tamaño, tipo, separación, array*), `glNormalPointer` (*tipo, separación, array*), `glEnableClientState`, `glDisableClientState`, `glDrawArrays`, `glDrawElements`, `glDrawRangeElements`, `glArrayElement` |
| Listas | `glGenLists`, `glNewList`, `glEndList`, `glCallList`, `glCallLists`, `glDeleteLists`, `glIsList`, `glListBase` |
| Texturas | `glGenTextures`, `glDeleteTextures`, `glBindTexture`, `glIsTexture`, `glTexImage2D`, `glTexSubImage2D`, `glCopyTexImage2D`, `glCopyTexSubImage2D`, `glTexParameteri`/`f`, `glTexEnvi`/`f`/`fv`, `glPixelStorei`, `glPixelMapfv`, `gluBuild2DMipmaps`, `glReadPixels` |
| Iluminación | `glLightf`/`i`/`fv`/`iv`, `glMaterialf`/`i`/`fv`/`iv`, `glLightModelf`/`i`/`fv`, `glColorMaterial` |

Capacidades para `glEnable`: `GL.TEXTURE.2D`, `GL.DEPTH.TEST`, `GL.CULL.FACE`, `GL.BLEND`, `GL.ALPHA.TEST`,
`GL.FOG`, `GL.SCISSOR.TEST`, `GL.LIGHTING`, `GL.LIGHT0`-`GL.LIGHT7`, `GL.COLOR.MATERIAL`, `GL.DITHER`,
`GL.POLYGON.OFFSET.FILL`, `GL.NORMALIZE`, `GL.RESCALE.NORMAL`. El suavizado, los punteados, el *stencil*, las
operaciones lógicas, los planos de recorte y la generación de coordenadas de textura se aceptan y no
tienen efecto.

Primitivas: las diez (`GL.POINTS` a `GL.POLYGON`). Formatos de textura: `GL.RGBA`, `GL.RGB`, `GL.BGRA`,
`GL.BGR`, `GL.LUMINANCE`, `GL.LUMINANCE.ALPHA`, `GL.ALPHA`, `GL.RED`/`GREEN`/`BLUE` y `GL.COLOR.INDEX`; tipos
`GL.UNSIGNED.BYTE`, `GL.BYTE`, `GL.SHORT`, `GL.UNSIGNED.SHORT`, `GL.INT`, `GL.UNSIGNED.INT`, `GL.FLOAT`,
`GL.DOUBLE`. Entornos de textura: `GL.MODULATE`, `GL.REPLACE`, `GL.DECAL`, `GL.BLEND`, `GL.ADD`. Factores de
mezcla: todos los de OpenGL 1.1, más los de color constante de 1.2 (`glBlendColor`).

## Diferencias con OpenGL

- **La pantalla.** GL dibuja en la página activa de `SCREEN 13`; en otro modo, dibujar da *Illegal
  function call* (las llamadas de estado funcionan en cualquier modo). Cada píxel es el color de la
  paleta más cercano al color RGB, con tramado mientras `GL.DITHER` está activado. La pantalla no tiene
  alfa: `GL.DST.ALPHA` vale 1, y la mezcla lee los colores de la pantalla a través de la paleta.
- **Texturas.** Cualquier tamaño hasta 4096×4096 (no solo potencias de 2). Solo se usa el primer nivel:
  los demás se aceptan y se ignoran, y los filtros con *mipmap* actúan como `GL.NEAREST` o `GL.LINEAR`
  (una textura nunca queda "incompleta"). La reducción o ampliación se decide por triángulo.
- **Índices de color.** Los píxeles `GL.COLOR.INDEX` (en `glTexImage2D`) y los copiados de la pantalla
  (`glCopyTexImage2D`) toman los colores de la paleta actual, y alfa 1; un mapa puesto con
  `glPixelMapfv GL.PIXEL.MAP.I.TO.R` (`G`, `B`, `A`) sustituye esa componente. Un color transparente:
  `glPixelMapfv GL.PIXEL.MAP.I.TO.A, 256, alfa!(0)` con `alfa!(0) = 0` y el resto a 1. Como en OpenGL,
  `glCopyTexImage2D` y `glReadPixels` cuentan las filas desde abajo de la pantalla.
- **Listas.** Las imágenes de textura, `glGenTextures`, `glDeleteTextures`, los punteros, el estado del
  cliente y el almacenamiento de píxeles se ejecutan al llamarlos, también dentro de `glNewList` (no se
  guardan en la lista). Los arrays de vértices dibujados dentro de una lista se copian en ella, como en
  OpenGL. Las listas se guardan empaquetadas: cada vértice lleva juntos su color, sus coordenadas de
  textura y su normal, unos 30 bytes (un cuadrilátero con textura y color ocupa unos 120 bytes). Los
  colores se guardan con 8 bits por componente, como la pantalla a la que van.
- **Iluminación.** Un solo material para las caras delanteras y traseras; la iluminación a dos caras se
  acepta y no tiene efecto. Las normales se normalizan siempre.
- **Líneas y puntos.** Las líneas gruesas tienen extremos cuadrados; los puntos son cuadrados.
- **Límites.** 8 luces, pilas de matrices de 32 niveles (las tres), listas anidadas hasta 64 niveles. Las
  unidades de `glPolygonOffset` son 2⁻²⁰ del rango de profundidad.
- **Errores.** Los argumentos no válidos ponen el error que devuelve `glGetError`, como en OpenGL. Un
  array que falta da *Illegal function call*, y leer más allá del final de un array *Subscript out of
  range*.
- **Consultas.** `glGet...` conoce las matrices, el viewport, la caja de *scissor*, el color, la normal y
  las coordenadas de textura actuales, los valores de borrado, la niebla, el estado de profundidad, las
  funciones de mezcla y de alfa, la profundidad de las pilas, los límites y las capacidades.
