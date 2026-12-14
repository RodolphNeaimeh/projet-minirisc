# Projet Mini-RISC

Rodolph Neaimeh — Architecture des ordinateurs

## Objectif et fonctionnement

L’objectif du projet est de réaliser en C un émulateur Mini-RISC capable
d’exécuter un programme compilé à partir du C.

L’émulateur charge le binaire dans une RAM de 32 Mio à partir de
`0x80000000`. À chaque tour, le processeur lit l’instruction à l’adresse
`PC`, la décode, l’exécute puis met à jour `PC`. L’instruction `EBREAK`
permet de terminer le programme.

Le périphérique `CharOut` affiche un caractère à `0x10000000`, un entier
signé en décimal à `0x10000004` et un entier en hexadécimal à
`0x10000008`. La lecture de ces registres sur 32 bits renvoie zéro.

## Compilation et exécution

Depuis la racine du projet, avec GCC, Make et la chaîne d’outils
`riscv32-MINIRISC-elf` installés :

```bash
make
./minirisc/build/minirisc asm_test_1/build/esw.bin
./minirisc/build/minirisc c_test_1/build/esw.bin
```

Pour compiler et exécuter mes deux programmes assembleur :

```bash
test_dir=$(mktemp -d)

for test_name in hex_et_mul test_opcode_mul; do
    riscv32-MINIRISC-elf-gcc -march=rv32im -mabi=ilp32 -nostdlib \
        -Wl,-Ttext=0x80000000 -Wl,-e,_start \
        "exercices/$test_name.S" -o "$test_dir/$test_name.elf" &&
    riscv32-MINIRISC-elf-objcopy -O binary -j .text \
        "$test_dir/$test_name.elf" "$test_dir/$test_name.bin" &&
    ./minirisc/build/minirisc "$test_dir/$test_name.bin" || break
done
```

## Résultats et limites

| Programme | Résultat |
|---|---|
| `asm_test_1` | Affiche `Hello, World!` et `What's up?`. Code de sortie `0`. |
| `c_test_1` | Affiche les messages du programme C, dont `PI: 3.14159`. Code de sortie `0`. |
| `hex_et_mul.S` | Affiche `0x1234ABCD`, puis `0x00000054`. Le produit `12 × 7` est calculé par additions successives en assembleur. |
| `test_opcode_mul.S` | Exécute l’instruction `MUL` et vérifie que le résultat vaut `84`. |

J’ai également vérifié que `LB` et `LBU` lisent respectivement `-1`
et `255` pour le même octet `0xFF`. Les tests couvrent les comportements
ci-dessus. Chaque opcode n’a pas fait l’objet d’un test individuel.

## Utilisation de l’IA

J’ai utilisé l’IA pour obtenir des explications sur le décodage des
instructions, l’extension de signe et la multiplication par additions,
ainsi que pour obtenir des propositions de code et de tests. J’ai compilé
et exécuté les programmes dans ma VM pour vérifier les résultats.
