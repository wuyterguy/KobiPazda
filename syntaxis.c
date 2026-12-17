<x >x #x // v dereve sozdaetsa x no na etape sozdaniya dereva zapolnaetsa tablica peremennih
^
× / //fixme krestik
+ -
-> <-
< >
ㄇ ㄩ

|\/ |x < y| []
 \/\/ㄐ|ㄥㄠ |x < y| []

IN
OUT

ㄚ ˇ ㄣ ㄥ ㄙ ㄏ ㄈ ㄑ

sdelat for kotoriy ispolnayt instrukciyu posle vipolneniya
sdelat while vipolnayushiy instukciyu esli ne srabotalo\

optimizaciya svertka constant na etape compilacii

commentarii

osobie registri:
RX - vozvrashaemoe znacheniye

PX - dla razinimovivaniya tekushego adresa  >>x svoditsa k:
PUSH [25] /*x*/
SET PX
PUSH [PX]
SET [PX]
PUSH [PX]
kajdiy > dobavlaet blok SET PX  PUSH [PX]


zanato
BX // frame begin
EX // frame end
RX // return value
VX // was value returned
AX // mem addres for get variable value
MX // vremennaya pamat


# fun⟨a|b⟩ [
    #x ← a + bˇ
    #zˇ

    ㄗㄠㄒ z +xˇ
]

\/\/ㄐ|ㄥㄠ ⟨5 < 4⟩[
    #x ← 4 < «34ˇ
    ˇˇ
    ˇ
    #y ← <><>2>>⟨#f ← 23⟩ˇ
    #z ← fun⟨y|2+5⟩ˇ
]
