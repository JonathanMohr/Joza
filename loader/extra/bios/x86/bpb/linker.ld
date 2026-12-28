ENTRY(start)
OUTPUT_FORMAT("elf32-i386")
phys = 0x7C00;                  /* BIOS puts us at 0x7C00 */

SECTIONS
{
    . = phys;

    .entry          : { __entry_start = .;      KEEP(*(.entry))     }
    ASSERT(. <= 0x7C03, ".entry exceeds 3 bytes")

    .bpb 0x7C03     : { __bpb_start = .;        KEEP(*(.bpb))       }
    ASSERT(SIZEOF(.bpb) == 87, "BIOS Parameter Block must be exactly 87 bytes")

    .text           : { __text_start = .;       *(.text)            }
    .data           : { __data_start = .;       *(.data)            }
    .rodata         : { __rodata_start = .;     *(.rodata)          }
    .bss            : { __bss_start = .;        *(.bss*) *(COMMON)  }

    ASSERT(. <= 0x7DEE, "Boot code exceeds 404 bytes (overlaps .start_lba at 0x7DEE)")

    .start_lba    0x7DEE        : { KEEP(*(.start_lba)) }
    .sector_count 0x7DF6        : { KEEP(*(.sector_count)) }

    .bios_footer 0x7DFE         : { SHORT(0xAA55)           }
}
