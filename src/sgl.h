/*
 * QBLike - sgl.h: software OpenGL 1.x subset (QBLike extension)
 *
 * The gl* names are not reserved words: a program with its own SUB, FUNCTION, variable or array of
 * the same name keeps using it. Arguments: 'n' number, 'p' array (or variable) read by the call,
 * 'w' array (or variable) written by the call. Result: 'v' statement, 'n' function returning a
 * number.
 */
#ifndef SGL_H
#define SGL_H

#include "qb.h"

#define SGL_FUNCS(X) \
 /* state */ \
 X(glEnable, "n", 'v') X(glDisable, "n", 'v') X(glIsEnabled, "n", 'n') X(glGetError, "", 'n') \
 X(glFlush, "", 'v') X(glFinish, "", 'v') X(glHint, "nn", 'v') \
 X(glClear, "n", 'v') X(glClearColor, "nnnn", 'v') X(glClearDepth, "n", 'v') \
 X(glViewport, "nnnn", 'v') X(glScissor, "nnnn", 'v') X(glDepthRange, "nn", 'v') \
 X(glDepthFunc, "n", 'v') X(glDepthMask, "n", 'v') X(glColorMask, "nnnn", 'v') \
 X(glAlphaFunc, "nn", 'v') X(glBlendFunc, "nn", 'v') X(glBlendColor, "nnnn", 'v') \
 X(glCullFace, "n", 'v') X(glFrontFace, "n", 'v') X(glShadeModel, "n", 'v') \
 X(glPolygonOffset, "nn", 'v') X(glPolygonMode, "nn", 'v') X(glLineWidth, "n", 'v') X(glPointSize, "n", 'v') \
 X(glFogf, "nn", 'v') X(glFogi, "nn", 'v') X(glFogfv, "np", 'v') X(glFogiv, "np", 'v') \
 X(glGetFloatv, "nw", 'v') X(glGetDoublev, "nw", 'v') X(glGetIntegerv, "nw", 'v') X(glGetBooleanv, "nw", 'v') \
 /* matrices */ \
 X(glMatrixMode, "n", 'v') X(glLoadIdentity, "", 'v') X(glPushMatrix, "", 'v') X(glPopMatrix, "", 'v') \
 X(glLoadMatrixf, "p", 'v') X(glLoadMatrixd, "p", 'v') X(glMultMatrixf, "p", 'v') X(glMultMatrixd, "p", 'v') \
 X(glTranslatef, "nnn", 'v') X(glTranslated, "nnn", 'v') X(glRotatef, "nnnn", 'v') X(glRotated, "nnnn", 'v') \
 X(glScalef, "nnn", 'v') X(glScaled, "nnn", 'v') X(glFrustum, "nnnnnn", 'v') X(glOrtho, "nnnnnn", 'v') \
 X(gluPerspective, "nnnn", 'v') X(gluLookAt, "nnnnnnnnn", 'v') X(gluOrtho2D, "nnnn", 'v') \
 /* immediate mode */ \
 X(glBegin, "n", 'v') X(glEnd, "", 'v') \
 X(glVertex2f, "nn", 'v') X(glVertex2d, "nn", 'v') X(glVertex2i, "nn", 'v') X(glVertex2s, "nn", 'v') \
 X(glVertex3f, "nnn", 'v') X(glVertex3d, "nnn", 'v') X(glVertex3i, "nnn", 'v') X(glVertex3s, "nnn", 'v') \
 X(glVertex4f, "nnnn", 'v') X(glVertex4d, "nnnn", 'v') X(glVertex4i, "nnnn", 'v') X(glVertex4s, "nnnn", 'v') \
 X(glVertex2fv, "p", 'v') X(glVertex2dv, "p", 'v') X(glVertex2iv, "p", 'v') X(glVertex2sv, "p", 'v') \
 X(glVertex3fv, "p", 'v') X(glVertex3dv, "p", 'v') X(glVertex3iv, "p", 'v') X(glVertex3sv, "p", 'v') \
 X(glVertex4fv, "p", 'v') X(glVertex4dv, "p", 'v') X(glVertex4iv, "p", 'v') X(glVertex4sv, "p", 'v') \
 X(glColor3f, "nnn", 'v') X(glColor3d, "nnn", 'v') X(glColor4f, "nnnn", 'v') X(glColor4d, "nnnn", 'v') \
 X(glColor3ub, "nnn", 'v') X(glColor4ub, "nnnn", 'v') \
 X(glColor3fv, "p", 'v') X(glColor3dv, "p", 'v') X(glColor4fv, "p", 'v') X(glColor4dv, "p", 'v') \
 X(glColor3ubv, "p", 'v') X(glColor4ubv, "p", 'v') \
 X(glTexCoord1f, "n", 'v') X(glTexCoord1d, "n", 'v') \
 X(glTexCoord2f, "nn", 'v') X(glTexCoord2d, "nn", 'v') X(glTexCoord2i, "nn", 'v') X(glTexCoord2s, "nn", 'v') \
 X(glTexCoord2fv, "p", 'v') X(glTexCoord2dv, "p", 'v') \
 X(glNormal3f, "nnn", 'v') X(glNormal3d, "nnn", 'v') X(glNormal3i, "nnn", 'v') X(glNormal3s, "nnn", 'v') \
 X(glNormal3b, "nnn", 'v') X(glNormal3fv, "p", 'v') X(glNormal3dv, "p", 'v') \
 X(glRectf, "nnnn", 'v') X(glRectd, "nnnn", 'v') X(glRecti, "nnnn", 'v') \
 /* vertex arrays */ \
 X(glVertexPointer, "nnnp", 'v') X(glColorPointer, "nnnp", 'v') X(glTexCoordPointer, "nnnp", 'v') \
 X(glNormalPointer, "nnp", 'v') X(glEnableClientState, "n", 'v') X(glDisableClientState, "n", 'v') \
 X(glDrawArrays, "nnn", 'v') X(glDrawElements, "nnnp", 'v') X(glDrawRangeElements, "nnnnnp", 'v') \
 X(glArrayElement, "n", 'v') \
 /* display lists */ \
 X(glGenLists, "n", 'n') X(glNewList, "nn", 'v') X(glEndList, "", 'v') X(glCallList, "n", 'v') \
 X(glCallLists, "nnp", 'v') X(glDeleteLists, "nn", 'v') X(glIsList, "n", 'n') X(glListBase, "n", 'v') \
 /* textures */ \
 X(glGenTextures, "nw", 'v') X(glDeleteTextures, "np", 'v') X(glBindTexture, "nn", 'v') X(glIsTexture, "n", 'n') \
 X(glTexImage2D, "nnnnnnnnp", 'v') X(glTexSubImage2D, "nnnnnnnnp", 'v') \
 X(glCopyTexImage2D, "nnnnnnnn", 'v') X(glCopyTexSubImage2D, "nnnnnnnn", 'v') \
 X(glTexParameteri, "nnn", 'v') X(glTexParameterf, "nnn", 'v') \
 X(glTexEnvi, "nnn", 'v') X(glTexEnvf, "nnn", 'v') X(glTexEnvfv, "nnp", 'v') \
 X(glPixelStorei, "nn", 'v') X(glPixelMapfv, "nnp", 'v') X(gluBuild2DMipmaps, "nnnnnnp", 'v') \
 X(glReadPixels, "nnnnnnw", 'v') \
 /* lighting */ \
 X(glLightf, "nnn", 'v') X(glLighti, "nnn", 'v') X(glLightfv, "nnp", 'v') X(glLightiv, "nnp", 'v') \
 X(glMaterialf, "nnn", 'v') X(glMateriali, "nnn", 'v') X(glMaterialfv, "nnp", 'v') X(glMaterialiv, "nnp", 'v') \
 X(glLightModelf, "nn", 'v') X(glLightModeli, "nn", 'v') X(glLightModelfv, "np", 'v') \
 X(glColorMaterial, "nn", 'v')

#define SGL_ENUM(name, sig, ret) SGL_##name,
enum { SGL_NONE = 0, SGL_FUNCS(SGL_ENUM) SGL_COUNT };
#undef SGL_ENUM

/* a 'p'/'w' argument: an array element (a(i), a(i).field, a()) or a scalar variable */
typedef struct GLPtr {
    Array *a;           /* array, or NULL with v set */
    Value *v;           /* scalar variable (a == NULL) */
    long elem;          /* first element (linear index) */
    int field;          /* first field, for arrays of TYPE records (-1 = whole record / not a record) */
} GLPtr;

/* compiler: function by (uppercase) name; returns the id or 0 */
int sgl_lookup(const char *upname, const char **sig, int *isfunc);
const char *sgl_name(int id);
/* runtime */
double sgl_call(int id, const double *num, GLPtr *ptr);
void sgl_reset(void);      /* program start/end: forget textures, lists and state */

#endif
