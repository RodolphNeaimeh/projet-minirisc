    .section .text
    .globl _start

_start:
    li   t0, 12
    li   t1, 7
    mul  t2, t0, t1
    li   t3, 84
    bne  t2, t3, echec

    li   t1, 80              # P : résultat correct
    j    afficher

echec:
    li   t1, 70              # F : résultat incorrect

afficher:
    li   t0, 0x10000000
    sb   t1, 0(t0)
    li   t1, 10
    sb   t1, 0(t0)
    ebreak
