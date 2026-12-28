OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x80010000;
  .text : {
     _ftext = . ;
    g0_*(.init)
     eprol  =  .;
    g0_*(.text)
    PROVIDE (__runtime_reloc_start = .);
    g0_*(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    g0_*(.fini)
     etext  =  .;
     _etext  =  .;
  }
  .rdata ALIGN(4) : {
    g0_*(.rdata)
    g0_*(.rodata)
  }
   _fdata = ALIGN(16);
  .data ALIGN(4) : {
    g0_*(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 ALIGN(4) : {
    g0_*(.lit8)
  }
  .lit4 ALIGN(4) : {
    g0_*(.lit4)
  }
  .sdata ALIGN(4) : {
    g0_*(.sdata)
  }
  .text1 ALIGN(4) : {
    g1_*(.init)
    g1_*(.text)
    g1_*(.rel.sdata)
    g1_*(.fini)
  }
  .rdata1 ALIGN(4) : {
    g1_*(.rdata)
    g1_*(.rodata)
  }
  .data1 ALIGN(4) : {
    g1_*(.data)
  }
  .lit8_1 ALIGN(4) : {
    g1_*(.lit8)
  }
  .lit4_1 ALIGN(4) : {
    g1_*(.lit4)
  }
  .sdata1 ALIGN(4) : {
    g1_*(.sdata)
  }
  .text2 ALIGN(4) : {
    g2_*(.init)
    g2_*(.text)
    g2_*(.rel.sdata)
    g2_*(.fini)
  }
  .rdata2 ALIGN(4) : {
    g2_*(.rdata)
    g2_*(.rodata)
  }
  .data2 ALIGN(4) : {
    g2_*(.data)
  }
  .lit8_2 ALIGN(4) : {
    g2_*(.lit8)
  }
  .lit4_2 ALIGN(4) : {
    g2_*(.lit4)
  }
  .sdata2 ALIGN(4) : {
    g2_*(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x800a8b04;
   _fbss = .;
  .sbss . : {
    g0_*(.sbss)
    g0_*(.scommon)
  }
  .bss ALIGN(4) : {
    g0_*(.bss)
    g0_*(COMMON)
  }
  .sbss1 ALIGN(4) : {
    g1_*(.sbss)
    g1_*(.scommon)
  }
  .bss1 ALIGN(4) : {
    g1_*(.bss)
    g1_*(COMMON)
  }
  .sbss2 ALIGN(4) : {
    g2_*(.sbss)
    g2_*(.scommon)
  }
  .bss2 ALIGN(4) : {
    g2_*(.bss)
    g2_*(COMMON)
  }
   end = .;
   _end = .;
}
