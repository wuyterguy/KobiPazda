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



__________________________________________________________________
#one -|⟦←⟧|- 1 -|[→]|- #step ˇ

#fact⟨a⟩ [
    #ms⟨⟩ [
        ㄗㄠㄒ a-step ˇ
    ]

    |\/ ⟨a > one⟩ [
        ㄗㄠㄒ fact⟨ms⟨⟩⟩×aˇ
    ]

    ㄗㄠㄒ 1ˇ
]

#by_ptr⟨ptr|n⟩ [
    >ptr -||- fact⟨n⟩ˇ
]

by_ptr⟨<⟨#result ← 0⟩|4⟩ˇ
«result ˇ


__________________________________________________________________
#fib⟨n⟩ [
    #f1 ← 1ˇ
    #f2 ← 1ˇ

    #calc⟨⟩ [
        #mem ← f1ˇ
        f1 ← f2ˇ
        f2 ← mem + f1ˇ
    ]

    \/\/ㄐ|ㄥㄠ ⟨n > 0⟩ [
        calc⟨⟩ˇ
        n ← n - 1ˇ
    ]

    ㄗㄠㄒ f2ˇ
]

«fib⟨»#x⟩ˇ

__________________________________________________________________
#calc⟨p_f1|p_f2⟩ [
    #mem ← >p_f1ˇ
    >p_f1 ← >p_f2ˇ
    >p_f2 ← mem + >p_f1ˇ
]

#fib⟨n⟩ [
    #f1 ← 1ˇ
    #f2 ← 1ˇ

    \/\/ㄐ|ㄥㄠ ⟨n > 0⟩ [
        calc⟨<f1|<f2⟩ˇ
        n ← n - 1ˇ
    ]

    ㄗㄠㄒ f2ˇ
]

«fib⟨»#x⟩ˇ


__________________________________________________________________
#calc⟨p_f1|p_f2⟩ [
    #mem ← >p_f1ˇ
    >p_f1 ← >p_f2ˇ
    >p_f2 ← mem + >p_f1ˇ
]

#fib⟨n⟩ [
    #f1 ← 1ˇ
    #f2 ← 1ˇ

    \/\/ㄐ|ㄥㄠ ⟨n > ⟨#one ← 1⟩ - 1⟩ [
        calc⟨<f1|<f2⟩ˇ
        n ← n - one ˇ
    ]

    ㄗㄠㄒ f2ˇ
]

«fib⟨»#x⟩ˇ


__________________________________________________________________
#fibonacci⟨n⟩ [
    -| |\/ ⟨n ⟦<=⟧ ⟦0⟧⟩ [ㄗㄠㄒ ⟦0⟧ˇ] |-
    -|[=][1][1]|-

    ㄗㄠㄒ fibonacci⟨n - 1⟩ + fibonacci⟨n - 2⟩ˇ
]

«fibonacci⟨7⟩ˇ
