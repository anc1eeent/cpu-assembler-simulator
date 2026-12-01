	lw	0	1	ptr	reg1 = address of the pointer
	lw	@1	2		reg2 = Mem[Mem[reg1]], the pointer is past the end of memory
	halt
ptr	.fill	bad
bad	.fill	-7
