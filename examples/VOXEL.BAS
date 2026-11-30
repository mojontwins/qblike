' VOXEL.BAS - a small block world drawn with QBLike's software GL
'
' Procedural textures, terrain with trees and water, one display list per chunk,
' fog, and a camera that flies over the world until you take it with the arrow keys
' (PgUp/PgDn: up/down). Esc quits. With a number after the program name (qblike /X VOXEL.BAS 300)
' it draws that many frames and writes the speed to VOXEL.LOG.
'$INCLUDE: 'GL.BI'
DEFINT A-Z
DECLARE SUB MakeAtlas ()
DECLARE SUB MakeWorld ()
DECLARE SUB BuildChunk (cx%, cz%)
DECLARE SUB Face (x%, y%, z%, f%, t%)
DECLARE FUNCTION Tile% (b%, f%)
DECLARE FUNCTION Blk% (x%, y%, z%)

CONST WX = 64, WZ = 64, WY = 32, CS = 16
CONST AIR = 0, GRASS = 1, DIRT = 2, STONE = 3, SAND = 4, WOOD = 5, LEAVES = 6, WATER = 7
DIM SHARED w(WX - 1, WY - 1, WZ - 1) AS INTEGER
DIM SHARED atlas&(64 * 64 - 1)
DIM SHARED lst(WX \ CS - 1, WZ \ CS - 1), wlst(WX \ CS - 1, WZ \ CS - 1)
DIM SHARED shade!(5)
shade!(0) = .6: shade!(1) = .6: shade!(2) = 1: shade!(3) = .45: shade!(4) = .8: shade!(5) = .8

SCREEN 13
glPalette332
LOCATE 12, 12: PRINT "Building world..."
t0! = TIMER
MakeAtlas
MakeWorld
FOR cz = 0 TO WZ \ CS - 1: FOR cx = 0 TO WX \ CS - 1: BuildChunk cx, cz: NEXT cx, cz
tb! = TIMER - t0!

' set-up
glGenTextures 1, tex&
glBindTexture GL.TEXTURE.2D, tex&
glTexParameteri GL.TEXTURE.2D, GL.TEXTURE.MIN.FILTER, GL.NEAREST
glTexParameteri GL.TEXTURE.2D, GL.TEXTURE.MAG.FILTER, GL.NEAREST
glTexImage2D GL.TEXTURE.2D, 0, GL.RGBA, 64, 64, 0, GL.RGBA, GL.UNSIGNED.BYTE, atlas&(0)
glEnable GL.TEXTURE.2D
glEnable GL.DEPTH.TEST
glEnable GL.CULL.FACE
glAlphaFunc GL.GREATER, .5
glEnable GL.FOG
glFogi GL.FOG.MODE, GL.LINEAR: glFogf GL.FOG.START, 20: glFogf GL.FOG.END, 44
DIM sky!(3): sky!(0) = .55: sky!(1) = .72: sky!(2) = 1: sky!(3) = 1
glFogfv GL.FOG.COLOR, sky!(0)
glClearColor sky!(0), sky!(1), sky!(2), 1
glBlendFunc GL.SRC.ALPHA, GL.ONE.MINUS.SRC.ALPHA
glMatrixMode GL.PROJECTION: glLoadIdentity: gluPerspective 70, 320 / 200, .1, 100
glMatrixMode GL.MODELVIEW

SCREEN 13, , 1, 0
' camera: position, heading (radians) and pitch; it flies by itself until a key is pressed
px! = WX / 2 + 22: py! = 24: pz! = WZ / 2: hd! = 0: pt! = -.35: auto = -1
frames = 0: t0! = TIMER: tl! = TIMER
DO
    dt! = TIMER - tl!: tl! = TIMER
    IF dt! < 0 OR dt! > .2 THEN dt! = .02
    IF MULTIKEY(72) OR MULTIKEY(80) OR MULTIKEY(75) OR MULTIKEY(77) OR MULTIKEY(73) OR MULTIKEY(81) THEN auto = 0
    IF auto THEN
        a! = frames * .01
        px! = WX / 2 + COS(a!) * 22: pz! = WZ / 2 + SIN(a!) * 22: hd! = a! + 1.5708 + .3
    ELSE
        IF MULTIKEY(75) THEN hd! = hd! - 2 * dt!
        IF MULTIKEY(77) THEN hd! = hd! + 2 * dt!
        sp! = 0: IF MULTIKEY(72) THEN sp! = 8 * dt! ELSE IF MULTIKEY(80) THEN sp! = -8 * dt!
        px! = px! + COS(hd!) * sp!: pz! = pz! + SIN(hd!) * sp!
        IF MULTIKEY(73) THEN py! = py! + 6 * dt!
        IF MULTIKEY(81) THEN py! = py! - 6 * dt!
    END IF
    glClear GL.COLOR.BUFFER.BIT OR GL.DEPTH.BUFFER.BIT
    glLoadIdentity
    gluLookAt px!, py!, pz!, px! + COS(hd!) * COS(pt!), py! + SIN(pt!), pz! + SIN(hd!) * COS(pt!), 0, 1, 0
    ' opaque blocks and leaves (alpha test), then the water (blended, without writing depth)
    glEnable GL.ALPHA.TEST
    FOR cz = 0 TO WZ \ CS - 1: FOR cx = 0 TO WX \ CS - 1: glCallList lst(cx, cz): NEXT cx, cz
    glDisable GL.ALPHA.TEST
    glEnable GL.BLEND: glDepthMask GL.FALSE
    FOR cz = 0 TO WZ \ CS - 1: FOR cx = 0 TO WX \ CS - 1: glCallList wlst(cx, cz): NEXT cx, cz
    glDisable GL.BLEND: glDepthMask GL.TRUE
    frames = frames + 1
    el! = TIMER - t0!
    LOCATE 1, 1: PRINT USING "###.# fps"; frames / el!
    IF auto THEN LOCATE 25, 1: PRINT "Arrows, PgUp/PgDn: move  Esc: quit";
    PCOPY 1, 0
    IF INKEY$ = CHR$(27) THEN EXIT DO
LOOP UNTIL COMMAND$ <> "" AND frames >= VAL(COMMAND$)
SCREEN 13, , 0, 0
IF COMMAND$ <> "" THEN
    OPEN "VOXEL.LOG" FOR OUTPUT AS #1
    PRINT #1, USING "build ##.## s, ### frames in ##.## s: ##.# fps"; tb!; frames; el!; frames / el!
    CLOSE #1
END IF

' world block (air outside)
FUNCTION Blk% (x, y, z)
    IF x < 0 OR y < 0 OR z < 0 OR x >= WX OR y >= WY OR z >= WZ THEN Blk = AIR ELSE Blk = w(x, y, z)
END FUNCTION

' one chunk: opaque blocks (and leaves, drawn with alpha test) in lst(), water in wlst()
SUB BuildChunk (cx, cz)
    lst(cx, cz) = glGenLists(2): wlst(cx, cz) = lst(cx, cz) + 1
    FOR pass = 0 TO 1
        glNewList lst(cx, cz) + pass, GL.COMPILE
        glBegin GL.QUADS
        FOR x = cx * CS TO cx * CS + CS - 1
            FOR z = cz * CS TO cz * CS + CS - 1
                FOR y = 0 TO WY - 1
                    b = w(x, y, z)
                    IF b <> AIR AND (b = WATER) = (pass = 1) THEN
                        FOR f = 0 TO 5
                            SELECT CASE f
                                CASE 0: n = Blk(x, y, z - 1)
                                CASE 1: n = Blk(x, y, z + 1)
                                CASE 2: n = Blk(x, y + 1, z)
                                CASE 3: n = Blk(x, y - 1, z)
                                CASE 4: n = Blk(x + 1, y, z)
                                CASE 5: n = Blk(x - 1, y, z)
                            END SELECT
                            ' a face is drawn when its neighbour is air, or see-through
                            IF n = AIR OR (n = LEAVES AND b <> LEAVES) OR (n = WATER AND b <> WATER) OR (b = LEAVES AND n = LEAVES) THEN
                                IF NOT (b = WATER AND f <> 2) THEN Face x, y, z, f, Tile(b, f)
                            END IF
                        NEXT f
                    END IF
                NEXT y
            NEXT z
        NEXT x
        glEnd
        glEndList
    NEXT pass
END SUB

' a block face as a quad, counter-clockwise seen from outside.
' f: 0 north (-z), 1 south (+z), 2 top, 3 bottom, 4 east (+x), 5 west (-x)
SUB Face (x, y, z, f, t)
    u0! = (t MOD 4) * .25: v0! = (t \ 4) * .25: u1! = u0! + .25: v1! = v0! + .25
    s! = shade!(f)
    IF t = 15 THEN glColor4f s!, s!, s!, .6 ELSE glColor3f s!, s!, s!
    h! = 1: IF t = 15 THEN h! = .875
    SELECT CASE f
        CASE 0
            glTexCoord2f u0!, v1!: glVertex3f x + 1, y, z
            glTexCoord2f u1!, v1!: glVertex3f x, y, z
            glTexCoord2f u1!, v0!: glVertex3f x, y + 1, z
            glTexCoord2f u0!, v0!: glVertex3f x + 1, y + 1, z
        CASE 1
            glTexCoord2f u0!, v1!: glVertex3f x, y, z + 1
            glTexCoord2f u1!, v1!: glVertex3f x + 1, y, z + 1
            glTexCoord2f u1!, v0!: glVertex3f x + 1, y + 1, z + 1
            glTexCoord2f u0!, v0!: glVertex3f x, y + 1, z + 1
        CASE 2
            glTexCoord2f u0!, v0!: glVertex3f x, y + h!, z
            glTexCoord2f u0!, v1!: glVertex3f x, y + h!, z + 1
            glTexCoord2f u1!, v1!: glVertex3f x + 1, y + h!, z + 1
            glTexCoord2f u1!, v0!: glVertex3f x + 1, y + h!, z
        CASE 3
            glTexCoord2f u0!, v0!: glVertex3f x, y, z
            glTexCoord2f u1!, v0!: glVertex3f x + 1, y, z
            glTexCoord2f u1!, v1!: glVertex3f x + 1, y, z + 1
            glTexCoord2f u0!, v1!: glVertex3f x, y, z + 1
        CASE 4
            glTexCoord2f u0!, v1!: glVertex3f x + 1, y, z + 1
            glTexCoord2f u1!, v1!: glVertex3f x + 1, y, z
            glTexCoord2f u1!, v0!: glVertex3f x + 1, y + 1, z
            glTexCoord2f u0!, v0!: glVertex3f x + 1, y + 1, z + 1
        CASE 5
            glTexCoord2f u0!, v1!: glVertex3f x, y, z
            glTexCoord2f u1!, v1!: glVertex3f x, y, z + 1
            glTexCoord2f u1!, v0!: glVertex3f x, y + 1, z + 1
            glTexCoord2f u0!, v0!: glVertex3f x, y + 1, z
    END SELECT
END SUB

' atlas tile of a block face
FUNCTION Tile% (b, f)
    SELECT CASE b
        CASE GRASS
            Tile = 1
            IF f = 2 THEN Tile = 0
            IF f = 3 THEN Tile = 2
        CASE DIRT: Tile = 2
        CASE STONE: Tile = 3
        CASE SAND: Tile = 4
        CASE WOOD: IF f = 2 OR f = 3 THEN Tile = 6 ELSE Tile = 5
        CASE LEAVES: Tile = 7
        CASE WATER: Tile = 15
    END SELECT
END FUNCTION

' 64x64 texture atlas: 4x4 tiles of 16x16, as LONG &HAABBGGRR
SUB MakeAtlas
    RANDOMIZE 7
    FOR t = 0 TO 15
        tx = (t MOD 4) * 16: ty = (t \ 4) * 16
        FOR y = 0 TO 15
            FOR x = 0 TO 15
                n! = RND * .25 + .875: a = 255
                SELECT CASE t
                    CASE 0: r = 90: g = 160: b = 50                       ' grass top
                    CASE 1                                                ' grass side
                        IF y < 3 + (x * 7 MOD 3) THEN r = 90: g = 160: b = 50 ELSE r = 134: g = 96: b = 67
                    CASE 2: r = 134: g = 96: b = 67                       ' dirt
                    CASE 3: r = 125: g = 125: b = 125                     ' stone
                        IF RND < .12 THEN n! = .7
                    CASE 4: r = 220: g = 210: b = 160                     ' sand
                    CASE 5: r = 105: g = 80: b = 50                       ' log side
                        IF x MOD 4 = 0 THEN n! = .7
                    CASE 6: r = 160: g = 130: b = 80                      ' log top
                        d = ABS(x - 8) + ABS(y - 8): IF d MOD 3 = 0 THEN n! = .8
                    CASE 7: r = 50: g = 120: b = 40                       ' leaves (holes)
                        IF RND < .3 THEN a = 0
                    CASE 15: r = 40: g = 80: b = 200                      ' water
                    CASE ELSE: r = 255: g = 0: b = 255
                END SELECT
                r = r * n!: g = g * n!: b = b * n!
                IF r > 255 THEN r = 255
                IF g > 255 THEN g = 255
                IF b > 255 THEN b = 255
                c& = r + g * 256& + b * 65536
                IF a THEN c& = c& OR &HFF000000
                atlas&((ty + y) * 64 + tx + x) = c&
            NEXT x
        NEXT y
    NEXT t
END SUB

' terrain: rolling hills, sand and water below sea level, stone underground, trees
SUB MakeWorld
    sea = 9
    FOR x = 0 TO WX - 1
        FOR z = 0 TO WZ - 1
            h = 10 + SIN(x * .15) * 3 + COS(z * .11) * 3 + SIN((x + z) * .07) * 4
            FOR y = 0 TO WY - 1
                IF y < h - 3 THEN
                    w(x, y, z) = STONE
                ELSEIF y < h THEN
                    w(x, y, z) = DIRT
                ELSEIF y = h THEN
                    IF h <= sea THEN w(x, y, z) = SAND ELSE w(x, y, z) = GRASS
                ELSEIF y <= sea THEN
                    w(x, y, z) = WATER
                END IF
            NEXT y
        NEXT z
    NEXT x
    RANDOMIZE 3
    FOR i = 1 TO 28
        x = 3 + INT(RND * (WX - 6)): z = 3 + INT(RND * (WZ - 6))
        y = WY - 1
        DO WHILE y > 0 AND w(x, y, z) = AIR: y = y - 1: LOOP
        IF w(x, y, z) = GRASS AND y < WY - 9 THEN
            FOR k = 1 TO 4: w(x, y + k, z) = WOOD: NEXT
            FOR dy = 3 TO 6: FOR dx = -2 TO 2: FOR dz = -2 TO 2
                r = 2: IF dy >= 5 THEN r = 1
                IF ABS(dx) <= r AND ABS(dz) <= r AND w(x + dx, y + dy, z + dz) = AIR THEN
                    IF NOT (ABS(dx) = 2 AND ABS(dz) = 2) THEN w(x + dx, y + dy, z + dz) = LEAVES
                END IF
            NEXT dz, dx, dy
        END IF
    NEXT i
END SUB
