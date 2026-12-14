#include <stdlib.h>
#include <stdio.h>
#include "minirisc.h"


minirisc_t* minirisc_new(uint32_t initial_PC, platform_t *platform)
{
    minirisc_t *mr = calloc(1, sizeof *mr);
    if (mr == NULL) {
        return NULL;
    }

    mr->PC = initial_PC;
    mr->next_PC = initial_PC;
    mr->platform = platform;

    return mr;
}

void minirisc_free(minirisc_t *mr)
{
    free(mr);
}


void minirisc_fetch(minirisc_t *mr)
{
    // Lit le mot à l'adresse PC et place l'instruction dans IR.
    if (platform_read(mr->platform, PLATFORM_ACCESS_WORD,
                      mr->PC, &mr->IR) != 0) {
        mr->error = 1;
        mr->halt = 1;
    }
}


enum {
    MR_OPCODE_LUI    = 0x01,
    MR_OPCODE_AUIPC  = 0x02,
    MR_OPCODE_JAL    = 0x03,
    MR_OPCODE_JALR   = 0x04,

    MR_OPCODE_BEQ    = 0x05,
    MR_OPCODE_BNE    = 0x06,
    MR_OPCODE_BLT    = 0x07,
    MR_OPCODE_BGE    = 0x08,
    MR_OPCODE_BLTU   = 0x09,
    MR_OPCODE_BGEU   = 0x0A,

    MR_OPCODE_LB     = 0x0B,
    MR_OPCODE_LH     = 0x0C,
    MR_OPCODE_LW     = 0x0D,
    MR_OPCODE_LBU    = 0x0E,
    MR_OPCODE_LHU    = 0x0F,
    MR_OPCODE_SB     = 0x10,
    MR_OPCODE_SH     = 0x11,
    MR_OPCODE_SW     = 0x12,

    MR_OPCODE_ADDI   = 0x13,
    MR_OPCODE_SLTI   = 0x14,
    MR_OPCODE_SLTIU  = 0x15,
    MR_OPCODE_XORI   = 0x16,
    MR_OPCODE_ORI    = 0x17,
    MR_OPCODE_ANDI   = 0x18,
    MR_OPCODE_SLLI   = 0x19,
    MR_OPCODE_SRLI   = 0x1A,
    MR_OPCODE_SRAI   = 0x1B,

    MR_OPCODE_ADD    = 0x1C,
    MR_OPCODE_SUB    = 0x1D,
    MR_OPCODE_SLL    = 0x1E,
    MR_OPCODE_SRL    = 0x1F,
    MR_OPCODE_SRA    = 0x20,
    MR_OPCODE_SLT    = 0x21,
    MR_OPCODE_SLTU   = 0x22,
    MR_OPCODE_XOR    = 0x23,
    MR_OPCODE_OR     = 0x24,
    MR_OPCODE_AND    = 0x25,

    MR_OPCODE_ECALL  = 0x26,
    MR_OPCODE_EBREAK = 0x27,

    MR_OPCODE_MUL    = 0x38,
    MR_OPCODE_MULH   = 0x39,
    MR_OPCODE_MULHSU = 0x3A,
    MR_OPCODE_MULHU  = 0x3B,
    MR_OPCODE_DIV    = 0x3C,
    MR_OPCODE_DIVU   = 0x3D,
    MR_OPCODE_REM    = 0x3E,
    MR_OPCODE_REMU   = 0x3F,
};

static inline unsigned int mr_get_rs1num(const minirisc_t *mr)
{
    return (mr->IR >> 12) & 0x1fu;
}

static inline unsigned int mr_get_rs2num(const minirisc_t *mr)
{
    return (mr->IR >> 17) & 0x1fu;
}

static inline uint32_t mr_read_reg_u(const minirisc_t *mr,
                                     unsigned int regnum)
{
    return regnum == 0 ? 0u : mr->regs[regnum];
}

static inline unsigned int mr_get_rs2num_SB(const minirisc_t *mr)
{
    return (mr->IR >> 7) & 0x1fu;
}

static inline int32_t mr_get_imm_IS(const minirisc_t *mr)
{
    int32_t imm = (int32_t)(mr->IR >> 20);

    if (imm >= 2048) {
        imm -= 4096;
    }

    return imm;
}

static inline int32_t mr_get_imm_B(const minirisc_t *mr)
{
    return mr_get_imm_IS(mr) * 2; /* Le déplacement est encodé par unités de 2 octets. On le convertit en octets avant de l'ajouter au PC. */
}

static inline void mr_write_rd(minirisc_t *mr, uint32_t value)
{
    unsigned int rd = (mr->IR >> 7) & 0x1fu;

    if (rd != 0) {  /* Le registre x0 reste toujours 0. On ignore les écritures vers x0. */
        mr->regs[rd] = value;
    }
}

static inline uint32_t mr_get_imm_U(const minirisc_t *mr)
{
    return mr->IR & UINT32_C(0xfffff000);
}

static inline int32_t mr_get_imm_J(const minirisc_t *mr)
{
    int32_t imm = (int32_t)(mr->IR >> 12);

    // Interprète le champ de 20 bits comme un entier signé.
    if (imm >= (1 << 19)) {
        imm -= (1 << 20);
    }

    return imm * 2; // Décalage en octets.
}

void minirisc_decode_and_execute(minirisc_t *mr)
{
    const unsigned int opcode = mr->IR & 0x7fu;  /* Les 7 bits de poids faible de IR definit l'instruction. */
    switch (opcode) {

    case MR_OPCODE_LUI:
        mr_write_rd(mr, mr_get_imm_U(mr));
        return;

    case MR_OPCODE_AUIPC:
        mr_write_rd(mr, mr->PC + mr_get_imm_U(mr));
        return;

    case MR_OPCODE_JAL:
        mr_write_rd(mr, mr->next_PC);
        mr->next_PC = mr->PC + (uint32_t)mr_get_imm_J(mr);
        return;

    case MR_OPCODE_JALR: {
        uint32_t base = mr->regs[mr_get_rs1num(mr)];
        uint32_t target = (base + (uint32_t)mr_get_imm_IS(mr)) & ~UINT32_C(1);

        mr_write_rd(mr, mr->next_PC);
        mr->next_PC = target;
        return;
    }

    case MR_OPCODE_BEQ: {
        unsigned int rs1 = mr_get_rs1num(mr);
        unsigned int rs2 = mr_get_rs2num_SB(mr);

        if (mr->regs[rs1] == mr->regs[rs2]) {
            mr->next_PC = mr->PC + (uint32_t)mr_get_imm_B(mr);
        }
        return;
    }

    case MR_OPCODE_BNE: {
        unsigned int rs1 = mr_get_rs1num(mr);
        unsigned int rs2 = mr_get_rs2num_SB(mr);

        if (mr->regs[rs1] != mr->regs[rs2]) {
            mr->next_PC = mr->PC + (uint32_t)mr_get_imm_B(mr);
        }
        return;
    }

    case MR_OPCODE_BLT: {
        int32_t lhs = (int32_t)mr->regs[mr_get_rs1num(mr)];
        int32_t rhs = (int32_t)mr->regs[mr_get_rs2num_SB(mr)];

        if (lhs < rhs) {
            mr->next_PC = mr->PC + (uint32_t)mr_get_imm_B(mr);
        }
        return;
    }

    case MR_OPCODE_BGE: {
        int32_t lhs = (int32_t)mr->regs[mr_get_rs1num(mr)];
        int32_t rhs = (int32_t)mr->regs[mr_get_rs2num_SB(mr)];

        if (lhs >= rhs) {
            mr->next_PC = mr->PC + (uint32_t)mr_get_imm_B(mr);
        }
        return;
    }

    case MR_OPCODE_BLTU: {
        uint32_t lhs = mr->regs[mr_get_rs1num(mr)];
        uint32_t rhs = mr->regs[mr_get_rs2num_SB(mr)];

        if (lhs < rhs) {
            mr->next_PC = mr->PC + (uint32_t)mr_get_imm_B(mr);
        }
        return;
    }

    case MR_OPCODE_BGEU: {
        uint32_t lhs = mr->regs[mr_get_rs1num(mr)];
        uint32_t rhs = mr->regs[mr_get_rs2num_SB(mr)];

        if (lhs >= rhs) {
            mr->next_PC = mr->PC + (uint32_t)mr_get_imm_B(mr);
        }
        return;
    }

    case MR_OPCODE_ADDI: {
        uint32_t source = mr->regs[mr_get_rs1num(mr)];
        mr_write_rd(mr, source + (uint32_t)mr_get_imm_IS(mr));
        return;
    }

    case MR_OPCODE_EBREAK:
        if (mr->IR == UINT32_C(0x00000027)) {
            mr->halt = 1;
            return;
        }
        break;


    /* Lectures mémoire */
    case MR_OPCODE_LB:
    case MR_OPCODE_LBU:
    case MR_OPCODE_LH:
    case MR_OPCODE_LHU:
    case MR_OPCODE_LW: {
        const uint32_t base = mr_read_reg_u(mr, mr_get_rs1num(mr));
        const uint32_t address = base + (uint32_t)mr_get_imm_IS(mr);
        platform_access_type_t access = PLATFORM_ACCESS_WORD;
        uint32_t value;

        if (opcode == MR_OPCODE_LB || opcode == MR_OPCODE_LBU) {
            access = PLATFORM_ACCESS_BYTE;
        } else if (opcode == MR_OPCODE_LH || opcode == MR_OPCODE_LHU) {
            access = PLATFORM_ACCESS_HALF;
        }

        if (platform_read(mr->platform, access, address, &value) != 0) {
            mr->error = 1;
            mr->halt = 1;
            break;
        }

        if (access == PLATFORM_ACCESS_BYTE) {  /* La plateforme donne les octets lus. Le processeur diffuse le bit de signe pour LB et LH, et complète avec des 0s pour LBU et LHU. */
            value &= 0xffu;
            if (opcode == MR_OPCODE_LB && (value & 0x80u)) {
                value |= 0xffffff00u;
            }
        } else if (access == PLATFORM_ACCESS_HALF) {
            value &= 0xffffu;
            if (opcode == MR_OPCODE_LH && (value & 0x8000u)) {
                value |= 0xffff0000u;
            }
        }

        mr_write_rd(mr, value);
        break;
    }

    /* Écritures mémoire */
    case MR_OPCODE_SB:
    case MR_OPCODE_SH:
    case MR_OPCODE_SW: {
        const uint32_t base = mr_read_reg_u(mr, mr_get_rs1num(mr));
        const uint32_t address = base + (uint32_t)mr_get_imm_IS(mr);
        platform_access_type_t access = PLATFORM_ACCESS_WORD;
        uint32_t value = mr_read_reg_u(mr, mr_get_rs2num_SB(mr));

        if (opcode == MR_OPCODE_SB) {
            access = PLATFORM_ACCESS_BYTE;
            value &= 0xffu;
        } else if (opcode == MR_OPCODE_SH) {
            access = PLATFORM_ACCESS_HALF;
            value &= 0xffffu;
        }

        if (platform_write(mr->platform, access, address, value) != 0) {
            mr->error = 1;
            mr->halt = 1;
        }
        break;
    }

    /* Opérations avec immédiat */
    case MR_OPCODE_SLTI:
    case MR_OPCODE_SLTIU:
    case MR_OPCODE_XORI:
    case MR_OPCODE_ORI:
    case MR_OPCODE_ANDI:
    case MR_OPCODE_SLLI:
    case MR_OPCODE_SRLI:
    case MR_OPCODE_SRAI: {
        const uint32_t src = mr_read_reg_u(mr, mr_get_rs1num(mr));
        const int32_t imm = mr_get_imm_IS(mr);
        const uint32_t imm_bits = (uint32_t)imm;
        const unsigned int shift = imm_bits & 31u; 
        uint32_t result;

        switch (opcode) {
            case MR_OPCODE_SLTI:  result = (int32_t)src < imm; break;
            case MR_OPCODE_SLTIU: result = src < imm_bits; break;
            case MR_OPCODE_XORI:  result = src ^ imm_bits; break;
            case MR_OPCODE_ORI:   result = src | imm_bits; break;
            case MR_OPCODE_ANDI:  result = src & imm_bits; break;
            case MR_OPCODE_SLLI:  result = src << shift; break;
            case MR_OPCODE_SRLI:  result = src >> shift; break;
            case MR_OPCODE_SRAI:  result = (uint32_t)((int32_t)src >> shift); break;
            default: return;
        }

        mr_write_rd(mr, result);
        break;
    }

    /* Opérations entre registres */
    case MR_OPCODE_ADD:
    case MR_OPCODE_SUB:
    case MR_OPCODE_SLL:
    case MR_OPCODE_SRL:
    case MR_OPCODE_SRA:
    case MR_OPCODE_SLT:
    case MR_OPCODE_SLTU:
    case MR_OPCODE_XOR:
    case MR_OPCODE_OR:
    case MR_OPCODE_AND: {
        const uint32_t src1 = mr_read_reg_u(mr, mr_get_rs1num(mr));
        const uint32_t src2 = mr_read_reg_u(mr, mr_get_rs2num(mr));
        const unsigned int shift = src2 & 31u; /* Les 5 bits de poids faible donnent un décalage de 0 a 31 bits. */
        uint32_t result;

        switch (opcode) {
            case MR_OPCODE_ADD:  result = src1 + src2; break;
            case MR_OPCODE_SUB:  result = src1 - src2; break;
            case MR_OPCODE_SLL:  result = src1 << shift; break;
            case MR_OPCODE_SRL:  result = src1 >> shift; break;
            case MR_OPCODE_SRA:  result = (uint32_t)((int32_t)src1 >> shift); break;
            case MR_OPCODE_SLT:  result = (int32_t)src1 < (int32_t)src2; break;
            case MR_OPCODE_SLTU: result = src1 < src2; break;
            case MR_OPCODE_XOR:  result = src1 ^ src2; break;
            case MR_OPCODE_OR:   result = src1 | src2; break;
            case MR_OPCODE_AND:  result = src1 & src2; break;
            default: return;
        }

        mr_write_rd(mr, result);
        break;
    }

    case MR_OPCODE_ECALL:
        mr->error = 1;
        mr->halt = 1;
        break;

    /* Multiplication, division et reste */
    case MR_OPCODE_MUL:
    case MR_OPCODE_MULH:
    case MR_OPCODE_MULHSU:
    case MR_OPCODE_MULHU:
    case MR_OPCODE_DIV:
    case MR_OPCODE_DIVU:
    case MR_OPCODE_REM:
    case MR_OPCODE_REMU: {
        const uint32_t src1 = mr_read_reg_u(mr, mr_get_rs1num(mr));
        const uint32_t src2 = mr_read_reg_u(mr, mr_get_rs2num(mr));
        const int64_t signed1 = (int32_t)src1;
        const int64_t signed2 = (int32_t)src2;
        uint32_t result;

        switch (opcode) {
            case MR_OPCODE_MUL:
                result = src1 * src2;
                break;

	    /* MULH, MULHSU et MULHU laissent les 32 bits de poids fort du produit sur 64 bits. Seul le signe des opérandes change. */
            case MR_OPCODE_MULH:
                result = (uint32_t)((uint64_t)(signed1 * signed2) >> 32);
                break;

            case MR_OPCODE_MULHSU:
                result = (uint32_t)((uint64_t)(signed1 * (int64_t)src2) >> 32);
                break;

            case MR_OPCODE_MULHU:
                result = (uint32_t)(((uint64_t)src1 * src2) >> 32);
                break;

	/* Si c'est le cas d'une division nul, le quotient vaut 0xFFFFFFFF et le reste est le dividende. Le calcul signé en 64 bits évite le débordement en C dans le cas INT32_MIN / -1. */
            case MR_OPCODE_DIV:
                result = src2 == 0 ? UINT32_MAX : (uint32_t)(signed1 / signed2);
                break;

            case MR_OPCODE_DIVU:
                result = src2 == 0 ? UINT32_MAX : src1 / src2;
                break;

            case MR_OPCODE_REM:
                result = src2 == 0 ? src1 : (uint32_t)(signed1 % signed2);
                break;

            case MR_OPCODE_REMU:
                result = src2 == 0 ? src1 : src1 % src2;
                break;

            default: return;
        }

        mr_write_rd(mr, result);
        break;
    }


    default:
        fprintf(stderr, "Instruction non prise en charge : 0x%08" PRIx32 "\n",
                mr->IR);
        mr->error = 1;
        mr->halt = 1;
        break;
    }
}

int minirisc_run(minirisc_t *mr)
{
    while (!mr->halt) {
        minirisc_fetch(mr);
        if (mr->halt) {
            break;
        }
	
	/* Ici on avance 4 octets par defaut. Un saut pris peut remplacer next_PC pendant l'exécution. */
        mr->next_PC = mr->PC + 4u;
        minirisc_decode_and_execute(mr);

        if (!mr->halt) {
            mr->PC = mr->next_PC;
        }
    }

    return mr->error ? -1 : 0;
}

