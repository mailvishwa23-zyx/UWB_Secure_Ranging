ENTRY(Reset_Handler)

MEMORY
{
    FLASH(rx) : ORIGIN = 0x00027000, length = 356k
	SRAM(rwx) : ORIGIN = 0x20001678, length = 0x1E988
}
	
_estack = ORIGIN(SRAM) + length(SRAM);
_estack_limit = _estack - 4k;
	
SECTIONS
{
    .isr_vector :
    {
    KEEP(*(.isr_vector))
    } > FLASH
    .text :
	{
	  *(.text*)
	  *(.rodata*)
	  . =ALIGN(4);
	}> FLASH AT > FLASH
	
	.data :
	{
	_sdata = .;
	 *(.data*)
	 . = ALIGN(4);
	 _edata = .;
	}> SRAM AT > FLASH
	
	_sidata = LOADADDR(.data);
	
	.bss(NOLOAD) :
	{
	  _sbss = .;
	  *(.bss*)
	  *(COMMON)
	  . = ALIGN(4);
	  _ebss = .;
	  
	}>SRAM
}
ASSERT(_ebss <= _estack_limit, "Application RAM overlaps stack")