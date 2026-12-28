ENTRY(entry)
OUTPUT_FORMAT("elf32-i386")
phys = 0x0600;                  /* Relocation */

SECTIONS
{
    . = phys;

    .entry                      : { __entry_start = .;      *(.entry*)          }
    ASSERT(. <= 0x0608, ".entry exceeds 8 bytes")

    .el_torito_data 0x0608      : { KEEP(*(.el_torito_data)) }
    ASSERT(SIZEOF(.el_torito_data) == 56, "Boot info table must be exactly 56 bytes")

    .image                      : { __text_start   = .;     *(.text*)
                                    __data_start   = .;     *(.data*)
                                    __rodata_start = .;     *(.rodata*)
                                    /* BSS is part of the image on purpose */
                                    __bss_start    = .;     *(.bss*) *(COMMON)
                                    __bss_end      = .;

                                    ASSERT(. <= phys + 0x800, "Boot code exceeds 2048 bytes")
                                    FILL(0x00)
                                    . = phys + 0x800;                           }
}
