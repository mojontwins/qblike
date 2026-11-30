' GLCUBE.BAS - a spinning, lit, textured cube with QBLike's software GL. Any key quits.
'$INCLUDE: 'GL.BI'
DEFINT A-Z

SCREEN 13, , 1, 0          ' draw on page 1, show page 0
glPalette332

' 32x32 brick texture, one LONG per pixel: &HAABBGGRR
DIM tx&(32 * 32 - 1)
FOR y = 0 TO 31
    FOR x = 0 TO 31
        mortar = (y MOD 8 = 0) OR ((x + (y \ 8) * 8) MOD 16 = 0)
        IF mortar THEN c& = &HFFC8C8C8 ELSE c& = &HFF2840A8 + INT(RND * 24) * &H10101
        tx&(y * 32 + x) = c&
    NEXT x
NEXT y
glGenTextures 1, tex&
glBindTexture GL.TEXTURE.2D, tex&
glTexParameteri GL.TEXTURE.2D, GL.TEXTURE.MIN.FILTER, GL.NEAREST
glTexParameteri GL.TEXTURE.2D, GL.TEXTURE.MAG.FILTER, GL.NEAREST
glTexImage2D GL.TEXTURE.2D, 0, GL.RGBA, 32, 32, 0, GL.RGBA, GL.UNSIGNED.BYTE, tx&(0)
glEnable GL.TEXTURE.2D

' the cube, kept in a display list: 6 faces with their normals
cube = glGenLists(1)
glNewList cube, GL.COMPILE
glBegin GL.QUADS
FOR f = 0 TO 5
    READ nx!, ny!, nz!
    glNormal3f nx!, ny!, nz!
    FOR k = 0 TO 3
        READ x!, y!, z!, u!, v!
        glTexCoord2f u!, v!: glVertex3f x!, y!, z!
    NEXT k
NEXT f
glEnd
glEndList

' light from the top left, material colour from glColor
glEnable GL.LIGHTING: glEnable GL.LIGHT0: glEnable GL.COLOR.MATERIAL
DIM lp!(3): lp!(0) = -1: lp!(1) = 1: lp!(2) = 1: lp!(3) = 0
glLightfv GL.LIGHT0, GL.POSITION, lp!(0)
glEnable GL.DEPTH.TEST
glEnable GL.CULL.FACE
glClearColor .1, .1, .2, 1
glMatrixMode GL.PROJECTION: glLoadIdentity: gluPerspective 60, 320 / 200, .5, 20
glMatrixMode GL.MODELVIEW

DO
    a! = TIMER * 60
    glClear GL.COLOR.BUFFER.BIT OR GL.DEPTH.BUFFER.BIT
    glLoadIdentity
    glTranslatef 0, 0, -4
    glRotatef a!, 1, 0, 0: glRotatef a! * .7, 0, 1, 0
    glColor3f 1, 1, 1
    glCallList cube
    LOCATE 1, 1: PRINT "QBLike software GL"
    PCOPY 1, 0
LOOP WHILE INKEY$ = ""

' faces: normal, then 4 corners (x, y, z, u, v) counter-clockwise from outside
DATA 0,0,1,  -1,-1,1,0,1,  1,-1,1,1,1,  1,1,1,1,0,  -1,1,1,0,0
DATA 0,0,-1, 1,-1,-1,0,1,  -1,-1,-1,1,1,  -1,1,-1,1,0,  1,1,-1,0,0
DATA 1,0,0,  1,-1,1,0,1,  1,-1,-1,1,1,  1,1,-1,1,0,  1,1,1,0,0
DATA -1,0,0, -1,-1,-1,0,1,  -1,-1,1,1,1,  -1,1,1,1,0,  -1,1,-1,0,0
DATA 0,1,0,  -1,1,1,0,1,  1,1,1,1,1,  1,1,-1,1,0,  -1,1,-1,0,0
DATA 0,-1,0, -1,-1,-1,0,1,  1,-1,-1,1,1,  1,-1,1,1,0,  -1,-1,1,0,0
