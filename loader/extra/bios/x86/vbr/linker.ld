ENTRY(start)
OUTPUT_FORMAT("elf32-i386")
phys = 0x7C00;                  /* Loader puts us at 0x7C00 */

SECTIONS
{
    . = phys;

    .entry                      : { __entry_start = .;      *(.entry*)          }
    .text                       : { __text_start = .;       *(.text*)           }
    .data                       : { __data_start = .;       *(.data*)           }
    .rodata                     : { __rodata_start = .;     *(.rodata*)
                                    __bss_start    = .;     *(.bss*) *(COMMON)
                                    __bss_end      = .;                         }

    ASSERT(. <= 0x7DFE, "Boot code exceeds 510 bytes")

    .bios_footer 0x7DFE         : { SHORT(0xAA55)           }
}
