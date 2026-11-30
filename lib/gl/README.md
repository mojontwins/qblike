# Software OpenGL for QBLike

[Español](README_es.md)

QBLike draws a subset of **OpenGL 1.2** by itself, in software, on the active page of `SCREEN 13`. This
folder has `GL.BI`, the constants (with the real OpenGL values) and the `glPalette332` SUB. How to use it
is explained in [EXTENSIONES_en.md](../../EXTENSIONES_en.md#3d-graphics-opengl); this file lists every
function and how it differs from OpenGL. Examples: `examples/GLCUBE.BAS` (a lit, textured cube) and
`examples/VOXEL.BAS` (a block world).

## Conventions

- Constants: `GL_TRIANGLES` is written `GL.TRIANGLES`, `GL_TEXTURE_2D` is `GL.TEXTURE.2D` (QBasic names
  can't contain `_`).
- Statements take their arguments without parentheses (`glVertex3f x, y, z`) or, as in C, all in
  parentheses (`glVertex3f(x, y, z)`). Functions: `glGetError`, `glIsEnabled(cap)`, `glGenLists(range)`,
  `glIsList(list)`, `glIsTexture(tex)`.
- *array* below is a pointer argument: an array element (`a(i)`), a field of a `TYPE` array (`v(i).x`), a
  whole array (`a()`) or a variable. `GL.UNSIGNED.BYTE` and `GL.BYTE` data is read (or written) as the
  bytes of the array in memory, as in C, so a `LONG` holds one RGBA color: `&HAABBGGRR`. Any other data
  is read as values, consecutive elements (or consecutive fields of `TYPE` records), whatever the
  numeric type. A stride in bytes skips that many bytes of BASIC elements; for `TYPE` arrays use
  `LEN(record)`. A number instead of an array is a NULL pointer (only `glTexImage2D` accepts it).
- The `...v` forms (`glVertex3fv`, `glColor4fv`, `glLightfv`...) read consecutive values of the array,
  whatever the letter before the `v` (`glColor3ubv` reads values 0-255).

## Functions

| Group | Functions |
|---|---|
| State | `glEnable`, `glDisable`, `glIsEnabled`, `glGetError`, `glFlush`, `glFinish`, `glHint` |
| Buffers | `glClear`, `glClearColor`, `glClearDepth`, `glColorMask`, `glDepthMask` |
| Viewport | `glViewport`, `glScissor`, `glDepthRange` |
| Fragments | `glDepthFunc`, `glAlphaFunc`, `glBlendFunc`, `glBlendColor`, `glPolygonOffset` |
| Polygons | `glCullFace`, `glFrontFace`, `glShadeModel`, `glPolygonMode`, `glLineWidth`, `glPointSize` |
| Fog | `glFogf`, `glFogi`, `glFogfv`, `glFogiv` |
| Queries | `glGetFloatv`, `glGetDoublev`, `glGetIntegerv`, `glGetBooleanv` (*pname*, *array*) |
| Matrices | `glMatrixMode`, `glLoadIdentity`, `glPushMatrix`, `glPopMatrix`, `glLoadMatrixf`/`d`, `glMultMatrixf`/`d`, `glTranslatef`/`d`, `glRotatef`/`d`, `glScalef`/`d`, `glFrustum`, `glOrtho`, `gluPerspective`, `gluLookAt`, `gluOrtho2D` |
| Immediate mode | `glBegin`, `glEnd`, `glVertex2`/`3`/`4` + `f d i s` (and `...v`), `glColor3f`/`d`, `glColor4f`/`d`, `glColor3ub`, `glColor4ub` (and `...v`), `glTexCoord1f`/`d`, `glTexCoord2f`/`d`/`i`/`s`, `glTexCoord2fv`/`dv`, `glNormal3f`/`d`/`i`/`s`/`b`, `glNormal3fv`/`dv`, `glRectf`/`d`/`i` |
| Vertex arrays | `glVertexPointer`, `glColorPointer`, `glTexCoordPointer` (*size, type, stride, array*), `glNormalPointer` (*type, stride, array*), `glEnableClientState`, `glDisableClientState`, `glDrawArrays`, `glDrawElements`, `glDrawRangeElements`, `glArrayElement` |
| Display lists | `glGenLists`, `glNewList`, `glEndList`, `glCallList`, `glCallLists`, `glDeleteLists`, `glIsList`, `glListBase` |
| Textures | `glGenTextures`, `glDeleteTextures`, `glBindTexture`, `glIsTexture`, `glTexImage2D`, `glTexSubImage2D`, `glCopyTexImage2D`, `glCopyTexSubImage2D`, `glTexParameteri`/`f`, `glTexEnvi`/`f`/`fv`, `glPixelStorei`, `glPixelMapfv`, `gluBuild2DMipmaps`, `glReadPixels` |
| Lighting | `glLightf`/`i`/`fv`/`iv`, `glMaterialf`/`i`/`fv`/`iv`, `glLightModelf`/`i`/`fv`, `glColorMaterial` |

Capabilities for `glEnable`: `GL.TEXTURE.2D`, `GL.DEPTH.TEST`, `GL.CULL.FACE`, `GL.BLEND`, `GL.ALPHA.TEST`,
`GL.FOG`, `GL.SCISSOR.TEST`, `GL.LIGHTING`, `GL.LIGHT0`-`GL.LIGHT7`, `GL.COLOR.MATERIAL`, `GL.DITHER`,
`GL.POLYGON.OFFSET.FILL`, `GL.NORMALIZE`, `GL.RESCALE.NORMAL`. Smoothing, stipples, stencil, logic ops,
clip planes and texture generation are accepted and have no effect.

Primitives: all ten (`GL.POINTS` to `GL.POLYGON`). Texture formats: `GL.RGBA`, `GL.RGB`, `GL.BGRA`, `GL.BGR`,
`GL.LUMINANCE`, `GL.LUMINANCE.ALPHA`, `GL.ALPHA`, `GL.RED`/`GREEN`/`BLUE` and `GL.COLOR.INDEX`; types
`GL.UNSIGNED.BYTE`, `GL.BYTE`, `GL.SHORT`, `GL.UNSIGNED.SHORT`, `GL.INT`, `GL.UNSIGNED.INT`, `GL.FLOAT`,
`GL.DOUBLE`. Texture environments: `GL.MODULATE`, `GL.REPLACE`, `GL.DECAL`, `GL.BLEND`, `GL.ADD`. Blend
factors: all of OpenGL 1.1, plus the constant color ones of 1.2 (`glBlendColor`).

## Differences from OpenGL

- **The screen.** GL draws on the active page of `SCREEN 13`; in another mode, drawing gives *Illegal
  function call* (state calls work in any mode). Each pixel is the palette color nearest to the RGB
  color, dithered while `GL.DITHER` is enabled. The screen has no alpha: `GL.DST.ALPHA` is 1, and
  blending reads the screen colors through the palette.
- **Textures.** Any size up to 4096×4096 (not only powers of 2). Only the first level is used: other
  levels are accepted and ignored, and the mipmap filters act as `GL.NEAREST` or `GL.LINEAR` (a texture
  never becomes "incomplete"). Minification or magnification is decided per triangle.
- **Color indices.** `GL.COLOR.INDEX` pixels (in `glTexImage2D`) and the pixels copied from the screen
  (`glCopyTexImage2D`) take the colors of the current palette, and alpha 1; a map set with
  `glPixelMapfv GL.PIXEL.MAP.I.TO.R` (`G`, `B`, `A`) replaces that component. A transparent color key:
  `glPixelMapfv GL.PIXEL.MAP.I.TO.A, 256, alpha!(0)` with `alpha!(0) = 0` and the rest 1. As in OpenGL,
  `glCopyTexImage2D` and `glReadPixels` count rows from the bottom of the screen.
- **Display lists.** Texture images, `glGenTextures`, `glDeleteTextures`, pointers, client state and
  pixel storage are executed when called, even inside `glNewList` (they are not stored in the list).
  Vertex arrays drawn inside a list are copied into it, as in OpenGL. Lists are stored packed: each
  vertex keeps its color, texture coordinates and normal together, about 30 bytes (a textured, colored
  quad takes about 120 bytes). Colors are kept with 8 bits per component, like the screen they go to.
- **Lighting.** One material for front and back faces; two-sided lighting is accepted and has no
  effect. Normals are always normalized.
- **Lines and points.** Wide lines have square ends; points are squares.
- **Limits.** 8 lights, matrix stacks 32 deep (the three of them), lists nested up to 64 levels.
  `glPolygonOffset` units are 2⁻²⁰ of the depth range.
- **Errors.** Invalid arguments set the error returned by `glGetError`, as in OpenGL. A missing array
  gives *Illegal function call*, and reading past the end of an array *Subscript out of range*.
- **Queries.** `glGet...` knows the matrices, viewport, scissor box, current color, normal and texture
  coordinates, clear values, fog, depth state, blend and alpha functions, stack depths, limits and the
  capabilities.
