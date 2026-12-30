ENTRY(entry)
OUTPUT_FORMAT("elf32-i386")
phys = 0x00008000;

SECTIONS
{
    . = phys;

    __start = .;

    .entry                      : { __entry_start = .;      *(.entry)           }
    .realmode                   : { __realmode_start = .;   *(.realmode)
                                                            *(.realmode.stack)
                                                            *(.realmode.buffer) }

    __realmode_end = .;

    .text                       : { __text_start = .;       *(.text*)           }
    .data                       : { __data_start = .;       *(.data*)           }
    .rodata                     : { __rodata_start = .;     *(.rodata*)
                                    __bss_start    = .;     *(.bss*) *(COMMON)
                                    __bss_end      = .;                         }

    __end = .;

    ASSERT(__realmode_end <= 0x10000, "realmode section exceeds 64 KiB memory")
}
