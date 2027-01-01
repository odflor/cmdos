#dialect cmdos
REM CIRCUIT - COLLECT THE RELAYS
DIM X%,Y%,U%,V%,H%,T%,K%,I%,F%,G%,S%,X%(127),Y%(127)
CLS
PRINT "CIRCUIT  W A S D  |  ESC"
X%=30
Y%=12
U%=1
V%=0
H%=0
T%=0
X%(0)=X%
Y%(0)=Y%
GOSUB place_relay

draw_head:
LOCATE Y%,X%
PRINT "@";
SLEEP 0.1
K%=KEY() MOD 128
IF K%=87 THEN turn_up
IF K%=65 THEN turn_left
IF K%=83 THEN turn_down
IF K%=68 THEN turn_right

move_head:
X%=X%+U%
Y%=Y%+V%
IF X%<2 THEN collision
IF X%>60 THEN collision
IF Y%<3 THEN collision
IF Y%>21 THEN collision
I%=T%

check_body:
IF X%<>X%(I%) THEN next_segment
IF Y%=Y%(I%) THEN collision

next_segment:
IF I%=H% THEN check_relay
I%=(I%+1) MOD 128
GOTO check_body

check_relay:
IF X%<>F% THEN erase_tail
IF Y%<>G% THEN erase_tail
S%=S%+1
IF S%=40 THEN complete
GOSUB place_relay
GOTO add_segment

erase_tail:
LOCATE Y%(T%),X%(T%)
PRINT " ";
T%=(T%+1) MOD 128

add_segment:
H%=(H%+1) MOD 128
X%(H%)=X%
Y%(H%)=Y%
GOTO draw_head

turn_up:
U%=0
V%=-1
GOTO move_head

turn_left:
U%=-1
V%=0
GOTO move_head

turn_down:
U%=0
V%=1
GOTO move_head

turn_right:
U%=1
V%=0
GOTO move_head

collision:
LOCATE 23,1
PRINT "CIRCUIT OPEN  |  RELAYS: ";S%
GOTO finish

complete:
LOCATE 23,1
PRINT "CIRCUIT COMPLETE  |  RELAYS: ";S%

finish:
SLEEP 2
END

place_relay:
F%=2+RND(59)
G%=3+RND(19)
IF F%<>X% THEN scan_body
IF G%=Y% THEN place_relay

scan_body:
I%=T%

check_cell:
IF F%<>X%(I%) THEN next_cell
IF G%=Y%(I%) THEN place_relay

next_cell:
IF I%=H% THEN draw_relay
I%=(I%+1) MOD 128
GOTO check_cell

draw_relay:
LOCATE G%,F%
PRINT "+";
LOCATE 1,36
PRINT "RELAYS: ";S%;"  ";
RETURN
