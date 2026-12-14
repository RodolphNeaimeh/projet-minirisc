# Projet Mini-RISC

Rodolph Neaimeh — Architecture des ordinateurs

## Objectif

L’objectif du projet est de réaliser en C un émulateur Mini-RISC capable
d’exécuter un programme compilé à partir du C. Deux programmes de test
personnels en assembleur complètent les exemples fournis avec le projet.

## Fonctionnement de l’émulateur

L’émulateur charge un fichier binaire en RAM à partir de l’adresse
`0x80000000`. La RAM a une capacité de 32 Mio. À chaque tour, le
processeur lit l’instruction à l’adresse indiquée par `PC`, la décode,
l’exécute et met à jour `PC`. L’instruction `EBREAK` permet d’arrêter
le programme.

Le périphérique `CharOut` utilise trois adresses :

| Adresse | Effet d’une écriture |
|---|---|
| `0x10000000` | Affiche l’octet de poids faible comme caractère. |
| `0x10000004` | Affiche un entier 32 bits signé en décimal. |
| `0x10000008` | Affiche un entier 32 bits non signé en hexadécimal. |

Une lecture de 32 bits à l’une de ces adresses renvoie `0`.

## Compilation et exécution

Les commandes suivantes se lancent depuis la racine du projet. Elles
nécessitent GCC, Make et la chaîne d’outils `riscv32-MINIRISC-elf` dans
le `PATH`.

### Tests fournis

```bash
make
./minirisc/build/minirisc asm_test_1/build/esw.bin
./minirisc/build/minirisc c_test_1/build/esw.bin
```

### Tests assembleur personnels

Ce bloc compile les deux programmes, extrait leur code binaire et les
exécute sur l’émulateur. Les fichiers générés sont placés dans un dossier
temporaire.

```bash
(
    set -e
    make
    test_dir=$(mktemp -d)

    for test_name in hex_et_mul test_opcode_mul; do
        riscv32-MINIRISC-elf-gcc -march=rv32im -mabi=ilp32 -nostdlib \
            -Wl,-Ttext=0x80000000 -Wl,-e,_start \
            "exercices/$test_name.S" -o "$test_dir/$test_name.elf"

        riscv32-MINIRISC-elf-objcopy -O binary -j .text \
            "$test_dir/$test_name.elf" "$test_dir/$test_name.bin"

        printf '\n--- %s ---\n' "$test_name"
        ./minirisc/build/minirisc "$test_dir/$test_name.bin"
    done
)
```

## Résultats et limites

| Programme | Résultat observé |
|---|---|
| `asm_test_1` | Affiche `Hello, World!` et `What's up?`. Code de sortie `0`. |
| `c_test_1` | Affiche les messages du programme C, dont `PI: 3.14159`. Code de sortie `0`. |
| `exercices/hex_et_mul.S` | Affiche `0x1234ABCD`, puis `0x00000054`. Le résultat de `12 × 7` est obtenu en ajoutant `12` sept fois dans une boucle. Code de sortie `0`. |
| `exercices/test_opcode_mul.S` | Exécute `MUL` et compare le résultat de `12 × 7` à `84`. Affiche `P` et se termine avec le code `0`. Le programme affiche `F` si la comparaison échoue. |

J’ai aussi vérifié que `LB` et `LBU` lisent respectivement `-1` et `255`
à partir du même octet `0xFF`. Un autre test a vérifié l’accès au dernier
mot de la RAM, les trois sorties `CharOut` et leurs lectures à zéro.

Lors de la comparaison avec `gold_vm`, l’écriture à `0x10000004`
a produit une erreur dans l’émulateur de référence. Mon émulateur
affiche l’entier signé en décimal à cette adresse, conformément à l’énoncé.

Les instructions système exclues par l’énoncé sont hors du périmètre.
Chaque opcode n’a pas fait l’objet d’un test individuel.

## Utilisation de l’IA

J’ai utilisé l’IA pour obtenir des explications sur le décodage des
instructions, l’extension de signe et la multiplication par additions,
ainsi que des propositions de code et de tests. J’ai compilé et exécuté
les programmes dans ma VM pour vérifier les résultats.
