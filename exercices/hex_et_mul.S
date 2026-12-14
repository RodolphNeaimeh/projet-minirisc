    .section .text
    .globl _start

_start:
    # Exercice 1 : afficher un nombre en hexadécimal
    li   a0, 0x1234ABCD
    jal  ra, afficher_hex

    # Exercice 2 : multiplier 12 par 7 et afficher le résultat
    # Calcule 12 × 7 par additions successives.
    li   t0, 12             # Valeur à ajouter
    li   t1, 7              # Nombre d'additions restantes
    li   a0, 0              # Résultat

boucle_mul:
    beq  t1, zero, fin_mul
    add  a0, a0, t0
    addi t1, t1, -1
    j    boucle_mul

fin_mul:
    jal  ra, afficher_hex

    ebreak

# a0 contient le nombre à afficher.
afficher_hex:
    li   t0, 0x10000000      # Adresse de CharOut
    li   t1, 48              # ASCII de '0'
    sb   t1, 0(t0)
    li   t1, 120             # ASCII de 'x'
    sb   t1, 0(t0)

    li   t2, 28              # Commencer par les 4 bits de gauche
    li   t4, 10

boucle_hex:
    srl  t3, a0, t2
    andi t3, t3, 0xF         # Garder les 4 bits à afficher
    bltu t3, t4, chiffre

    addi t3, t3, 55          # 10 à 15 deviennent 'A' à 'F'
    j    ecrire

chiffre:
    addi t3, t3, 48          # 0 à 9 deviennent '0' à '9'

ecrire:
    sb   t3, 0(t0)
    addi t2, t2, -4
    bge  t2, zero, boucle_hex

    li   t1, 10              # Retour à la ligne
    sb   t1, 0(t0)
    ret
