#dialect cmdos
REM SKY ARC - TWO TEAMS SERVICE A WEATHER BEACON
DIM T%,U%,V%,K%,X%,D%,Y%,J%,R%,G%,F%,P%(2)
T%=1
GOSUB draw_field

new_turn:
U%=4
V%=6

show_settings:
LOCATE 3,1
PRINT "TEAM ";T%;"  HORIZONTAL ";U%;"  LIFT ";V%;"   ";

read_key:
K%=KEY() MOD 128
IF K%=65 THEN slower
IF K%=68 THEN faster
IF K%=83 THEN less_lift
IF K%=87 THEN more_lift
IF K%=32 THEN launch
SLEEP 0.02
GOTO read_key

slower:
IF U%<=1 THEN read_key
U%=U%-1
GOTO show_settings

faster:
IF U%>=9 THEN read_key
U%=U%+1
GOTO show_settings

less_lift:
IF V%<=2 THEN read_key
V%=V%-1
GOTO show_settings

more_lift:
IF V%>=10 THEN read_key
V%=V%+1
GOTO show_settings

launch:
X%=7
D%=1
IF T%=1 THEN start_flight
X%=70
D%=-1

start_flight:
Y%=80
J%=V%

advance:
X%=X%+D%*U%
Y%=Y%-J%
J%=J%-2
R%=Y%/4
IF X%<2 THEN next_team
IF X%>78 THEN next_team
IF R%>20 THEN next_team
IF R%<5 THEN advance
IF R%<G%-1 THEN draw_shot
IF R%>G%+1 THEN draw_shot
IF X%<F%-2 THEN draw_shot
IF X%>F%+2 THEN draw_shot
P%(T%)=P%(T%)+1
LOCATE 23,1
GOTO score

draw_shot:
LOCATE R%,X%
PRINT "*";
SLEEP 0.1
LOCATE R%,X%
IF R%<>G% THEN erase_shot
IF X%=F% THEN restore_beacon

erase_shot:
PRINT " ";
GOTO advance

restore_beacon:
PRINT "+";
GOTO advance

score:
PRINT "BEACON SERVICED!";
SLEEP 1
IF P%(T%)=3 THEN winner
GOSUB draw_field

next_team:
LOCATE 23,1
PRINT "NEXT TEAM       ";
SLEEP 0.5
T%=3-T%
GOTO new_turn

winner:
LOCATE 24,1
PRINT "TEAM ";T%;" WINS";
SLEEP 2
END

draw_field:
CLS
PRINT "SKY ARC  |  A/D HORIZONTAL  W/S LIFT  SPACE THROW  ESC EXIT"
PRINT "TEAM 1: ";P%(1);"    TEAM 2: ";P%(2)
F%=27+RND(24)
G%=12+RND(7)
LOCATE G%,F%
PRINT "+";
LOCATE 21,7
PRINT "1";
LOCATE 21,70
PRINT "2";
RETURN
