// Copyright Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the license.txt file included.

// ELF TLS for drivers on Android 9.
//
// The Android 9 linker has no ELF TLS (it came with Android 10): it maps a library with a
// PT_TLS segment but leaves its R_AARCH64_TLSDESC slots empty, so the first access to a
// thread_local jumps to address 0. Turnip builds use TLS descriptors for their thread_local
// variables. libtc9.so is a dependency of the driver, so its constructor runs after the driver
// is relocated and before any of the driver's code: it fills the empty descriptors with a
// resolver that gives every thread its own copy of the module's TLS block (kept under a
// pthread key), the way dynamic TLS works elsewhere.
//
// Only TLS descriptors are handled; a library with initial-exec TLS (R_AARCH64_TLS_TPREL64)
// is left alone and reported.

#if defined(__aarch64__)

#include <android/api-level.h>
#include <android/log.h>
#include <elf.h>
#include <link.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "tc9", __VA_ARGS__)

#ifndef R_AARCH64_TLSDESC
#define R_AARCH64_TLSDESC 1031
#endif
#ifndef R_AARCH64_TLS_TPREL64
#define R_AARCH64_TLS_TPREL64 1030
#endif

struct tls_module {
    pthread_key_t key;
    size_t size;
    size_t align;
    const void* init_image;
    size_t init_size;
};

struct tlsdesc_arg {
    struct tls_module* module;
    size_t offset;
};

// Called by the resolver below: the address of this thread's copy of the variable.
__attribute__((visibility("hidden"))) void* tc9_tls_get(const struct tlsdesc_arg* arg) {
    struct tls_module* m = arg->module;
    char* block = pthread_getspecific(m->key);
    if (!block) {
        void* p = NULL;
        if (posix_memalign(&p, m->align < sizeof(void*) ? sizeof(void*) : m->align,
                           m->size ? m->size : 1) != 0) {
            abort();
        }
        block = p;
        memset(block, 0, m->size);
        if (m->init_size) {
            memcpy(block, m->init_image, m->init_size);
        }
        pthread_setspecific(m->key, block);
    }
    return block + arg->offset;
}

// TLS descriptor resolver: x0 points at the descriptor {resolver, arg}; returns in x0 the
// variable's offset from the thread pointer. Everything but x0 is preserved, SIMD included.
__asm__(".text\n"
        ".p2align 4\n"
        ".globl tc9_tlsdesc_resolver\n"
        ".hidden tc9_tlsdesc_resolver\n"
        ".type tc9_tlsdesc_resolver, %function\n"
        "tc9_tlsdesc_resolver:\n"
        "    stp x29, x30, [sp, #-16]!\n"
        "    mov x29, sp\n"
        "    sub sp, sp, #672\n"
        "    stp x1, x2, [sp, #0]\n"
        "    stp x3, x4, [sp, #16]\n"
        "    stp x5, x6, [sp, #32]\n"
        "    stp x7, x8, [sp, #48]\n"
        "    stp x9, x10, [sp, #64]\n"
        "    stp x11, x12, [sp, #80]\n"
        "    stp x13, x14, [sp, #96]\n"
        "    stp x15, x16, [sp, #112]\n"
        "    stp x17, x18, [sp, #128]\n"
        "    mrs x1, nzcv\n"
        "    str x1, [sp, #144]\n"
        "    add x1, sp, #160\n"
        "    stp q0, q1, [x1, #0]\n"
        "    stp q2, q3, [x1, #32]\n"
        "    stp q4, q5, [x1, #64]\n"
        "    stp q6, q7, [x1, #96]\n"
        "    stp q8, q9, [x1, #128]\n"
        "    stp q10, q11, [x1, #160]\n"
        "    stp q12, q13, [x1, #192]\n"
        "    stp q14, q15, [x1, #224]\n"
        "    stp q16, q17, [x1, #256]\n"
        "    stp q18, q19, [x1, #288]\n"
        "    stp q20, q21, [x1, #320]\n"
        "    stp q22, q23, [x1, #352]\n"
        "    stp q24, q25, [x1, #384]\n"
        "    stp q26, q27, [x1, #416]\n"
        "    stp q28, q29, [x1, #448]\n"
        "    stp q30, q31, [x1, #480]\n"
        "    ldr x0, [x0, #8]\n"
        "    bl tc9_tls_get\n"
        "    mrs x1, tpidr_el0\n"
        "    sub x0, x0, x1\n"
        "    add x1, sp, #160\n"
        "    ldp q0, q1, [x1, #0]\n"
        "    ldp q2, q3, [x1, #32]\n"
        "    ldp q4, q5, [x1, #64]\n"
        "    ldp q6, q7, [x1, #96]\n"
        "    ldp q8, q9, [x1, #128]\n"
        "    ldp q10, q11, [x1, #160]\n"
        "    ldp q12, q13, [x1, #192]\n"
        "    ldp q14, q15, [x1, #224]\n"
        "    ldp q16, q17, [x1, #256]\n"
        "    ldp q18, q19, [x1, #288]\n"
        "    ldp q20, q21, [x1, #320]\n"
        "    ldp q22, q23, [x1, #352]\n"
        "    ldp q24, q25, [x1, #384]\n"
        "    ldp q26, q27, [x1, #416]\n"
        "    ldp q28, q29, [x1, #448]\n"
        "    ldp q30, q31, [x1, #480]\n"
        "    ldr x1, [sp, #144]\n"
        "    msr nzcv, x1\n"
        "    ldp x1, x2, [sp, #0]\n"
        "    ldp x3, x4, [sp, #16]\n"
        "    ldp x5, x6, [sp, #32]\n"
        "    ldp x7, x8, [sp, #48]\n"
        "    ldp x9, x10, [sp, #64]\n"
        "    ldp x11, x12, [sp, #80]\n"
        "    ldp x13, x14, [sp, #96]\n"
        "    ldp x15, x16, [sp, #112]\n"
        "    ldp x17, x18, [sp, #128]\n"
        "    mov sp, x29\n"
        "    ldp x29, x30, [sp], #16\n"
        "    ret\n"
        ".size tc9_tlsdesc_resolver, . - tc9_tlsdesc_resolver\n");

void tc9_tlsdesc_resolver(void);

static void set_writable(uintptr_t addr, size_t len, int writable) {
    const uintptr_t page = (uintptr_t)getpagesize();
    const uintptr_t start = addr & ~(page - 1);
    const uintptr_t end = (addr + len + page - 1) & ~(page - 1);
    mprotect((void*)start, end - start, writable ? PROT_READ | PROT_WRITE : PROT_READ);
}

// Fills the empty TLS descriptors of one relocation table; returns how many it filled.
static int fix_relocs(ElfW(Addr) base, const ElfW(Rela) * rela, size_t count,
                      const ElfW(Sym) * symtab, struct tls_module** module,
                      const ElfW(Phdr) * tls_phdr, int* unsupported) {
    int fixed = 0;
    for (size_t i = 0; i < count; i++) {
        const uint32_t type = ELF64_R_TYPE(rela[i].r_info);
        if (type == R_AARCH64_TLS_TPREL64) {
            (*unsupported)++;
            continue;
        }
        if (type != R_AARCH64_TLSDESC) {
            continue;
        }
        uintptr_t* slot = (uintptr_t*)(base + rela[i].r_offset);
        if (slot[0] != 0) {
            continue; // the linker took care of it
        }
        const uint32_t sym = ELF64_R_SYM(rela[i].r_info);
        size_t offset = rela[i].r_addend;
        if (sym) {
            if (!symtab || symtab[sym].st_shndx == SHN_UNDEF) {
                (*unsupported)++;
                continue; // a variable of another module
            }
            offset += symtab[sym].st_value;
        }
        if (!*module) {
            struct tls_module* m = calloc(1, sizeof(*m));
            m->size = tls_phdr->p_memsz;
            m->align = tls_phdr->p_align;
            m->init_image = (const void*)(base + tls_phdr->p_vaddr);
            m->init_size = tls_phdr->p_filesz;
            pthread_key_create(&m->key, free);
            *module = m;
        }
        struct tlsdesc_arg* arg = malloc(sizeof(*arg));
        arg->module = *module;
        arg->offset = offset;
        set_writable((uintptr_t)slot, 2 * sizeof(uintptr_t), 1);
        slot[1] = (uintptr_t)arg;
        slot[0] = (uintptr_t)&tc9_tlsdesc_resolver;
        fixed++;
    }
    return fixed;
}

static int fix_module(struct dl_phdr_info* info, size_t size, void* data) {
    (void)size;
    (void)data;
    const ElfW(Phdr)* tls_phdr = NULL;
    const ElfW(Dyn)* dynamic = NULL;
    const ElfW(Phdr)* relro = NULL;
    for (int i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr)* ph = &info->dlpi_phdr[i];
        if (ph->p_type == PT_TLS && ph->p_memsz) {
            tls_phdr = ph;
        } else if (ph->p_type == PT_DYNAMIC) {
            dynamic = (const ElfW(Dyn)*)(info->dlpi_addr + ph->p_vaddr);
        } else if (ph->p_type == PT_GNU_RELRO) {
            relro = ph;
        }
    }
    if (!tls_phdr || !dynamic) {
        return 0;
    }

    const ElfW(Addr) base = info->dlpi_addr;
    const ElfW(Rela)* rela = NULL;
    size_t rela_size = 0;
    const ElfW(Rela)* jmprel = NULL;
    size_t jmprel_size = 0;
    const ElfW(Sym)* symtab = NULL;
    for (const ElfW(Dyn)* d = dynamic; d->d_tag != DT_NULL; d++) {
        switch (d->d_tag) {
        case DT_RELA:
            rela = (const ElfW(Rela)*)(base + d->d_un.d_ptr);
            break;
        case DT_RELASZ:
            rela_size = d->d_un.d_val;
            break;
        case DT_JMPREL:
            jmprel = (const ElfW(Rela)*)(base + d->d_un.d_ptr);
            break;
        case DT_PLTRELSZ:
            jmprel_size = d->d_un.d_val;
            break;
        case DT_SYMTAB:
            symtab = (const ElfW(Sym)*)(base + d->d_un.d_ptr);
            break;
        }
    }

    struct tls_module* module = NULL;
    int unsupported = 0;
    int fixed = 0;
    if (rela) {
        fixed += fix_relocs(base, rela, rela_size / sizeof(ElfW(Rela)), symtab, &module, tls_phdr,
                            &unsupported);
    }
    if (jmprel) {
        fixed += fix_relocs(base, jmprel, jmprel_size / sizeof(ElfW(Rela)), symtab, &module,
                            tls_phdr, &unsupported);
    }
    if (fixed && relro) {
        set_writable(base + relro->p_vaddr, relro->p_memsz, 0);
    }
    if (fixed || unsupported) {
        LOG("%s: %d TLS descriptors emulated (TLS block %zu bytes), %d TLS relocations not "
            "supported",
            info->dlpi_name ? info->dlpi_name : "?", fixed, (size_t)tls_phdr->p_memsz,
            unsupported);
    }
    return 0;
}

__attribute__((constructor)) static void tc9_emulate_tls(void) {
    if (android_get_device_api_level() >= 29) {
        return; // the linker has ELF TLS
    }
    dl_iterate_phdr(fix_module, NULL);
}

#endif
