ENTRY(start)
OUTPUT_FORMAT("elf32-i386")
phys = 0x7C00;                  /* BIOS puts us at 0x7C00 */

SECTIONS
{
    . = phys;

    .entry          : { __entry_start = .;      *(.entry)           }
    .text           : { __text_start = .;       *(.text)            }
    .data           : { __data_start = .;       *(.data)            }
    .rodata         : { __rodata_start = .;     *(.rodata)          }
    .bss            : { __bss_start = .;        *(.bss*) *(COMMON)  }

    ASSERT(. <= 0x7DA8, "Boot code exceeds 424 bytes")

    .start_lba    0x7DA8        : { KEEP(*(.start_lba)) }
    .sector_count 0x7DB0        : { KEEP(*(.sector_count)) }

    .mbr_disk_signature 0x7DB8  : { LONG(0x00000000) }
    .mbr_reserved 0x7DBC        : { SHORT(0x0000) }
    .mbr_partition_table 0x7DBE : { KEEP(*(.mbr_partition_table)) }
    .bios_footer 0x7DFE         : { SHORT(0xAA55)           }
}
